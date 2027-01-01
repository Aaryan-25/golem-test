// drivers/tongue/hardware.c: the hardware behind the names: ports, memory, the small chip for keys and battery
// (It belongs to drivers/tongue/things.c, which says what all of it is about.)

// ---- The hardware
// Ports, and places in memory that must be read in one go, need orders that our C has no words for. Each is 16 bytes further:
// read a port with 1, 2, 4 bytes; write one; read and write memory.
u8 o_doors[160] = {
    0x89, 0xca, 0x31, 0xc0, 0xec, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                 0x89, 0xca, 0x31, 0xc0, 0x66, 0xed, 0xc3, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    0x89, 0xca, 0x31, 0xc0, 0xed, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                 0x48, 0x89, 0xd0, 0x89, 0xca, 0xee, 0xc3, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    0x48, 0x89, 0xd0, 0x89, 0xca, 0x66, 0xef, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0,           0x48, 0x89, 0xd0, 0x89, 0xca, 0xef, 0xc3, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
    0x0f, 0xb7, 0x01, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                       0x8b, 0x01, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0,
    0x66, 0x89, 0x11, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                       0x89, 0x11, 0xc3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0
};
u64 doors;                                                 // where they are, in memory that may be run
// door: go through one of the doors to the hardware: read or write a port, with 1, 2 or 4 bytes.
u64 door(u64 which, u64 a, u64 b)
{
    firmware_function go = (firmware_function)(doors + which * 16); return go(a, b, 0, 0, 0, 0, 0, 0, 0, 0);
}
// port_in: read one of the PC's doors.
u64 port_in(u64 port, u64 size) { return door(size / 2, port, 0); }
// port_out: write to one.
void port_out(u64 port, u64 size, u64 n) { door(3 + size / 2, port, n); }
// memory_in: read memory that belongs to a chip.
u64 memory_in(u64 at, u64 size) { if (size == 1) return *(u8 *)at; if (size == 2) return door(6, at, 0); return door(7, at, 0); }
// memory_out: write to it.
void memory_out(u64 at, u64 size, u64 n)
{
    if (size == 1) { u8 *p = (u8 *)at; p[0] = (u8)n; } else if (size == 2) door(8, at, n); else door(9, at, n);
}

// THE HELPER CHIP (EC): it has 256 places, and two ports. Through one goes the order (80 = read, 81 = write) and there it says
// how it is: bit 0 = "there's something for you", bit 1 = "I haven't taken yours yet". Through the other go the numbers. While we
// talk to it nothing else may run, or two talks get mixed up.
u64 ec_data, ec_order;                                     // the ports. Nearly always 62 and 66, else the table says so
// ec_ready: wait until the helper chip has taken the last byte, or has one for us. 0 = it didn't.
u64 ec_ready(u64 bit, u64 want)
{
    for (u64 i = 0; i < 20000; i++) {
        if ((port_in(ec_order, 1) >> bit & 1) == want) return 1; ask(boot, 248, 10, 0, 0, 0, 0, 0);
    }
    t_stop((u8 *)"the helper chip on the board doesn't answer", 0); return 0;
}
// ec_talk: speak with the small helper chip that knows battery and fans. Nobody may interrupt meanwhile, because the firmware
// talks to it too.
u64 ec_talk(u64 order_, u64 place_, u64 n)
{
    u64 a = 0; firmware_function raise = (firmware_function)get64(boot + 24); u64 was = raise(16, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (ec_ready(1, 0)) { port_out(ec_order, 1, order_); if (ec_ready(1, 0)) { port_out(ec_data, 1, place_); if (ec_ready(1, 0)) {
        if (order_ == 0x81) { port_out(ec_data, 1, n); ec_ready(1, 0); } else if (ec_ready(0, 1)) a = port_in(ec_data, 1); } } }
    ask(boot, 32, was, 0, 0, 0, 0, 0); return a;
}

u64 t_ask_name(u64 n);                                     // further down: what does this name stand for?
u64 number_of(u64 x);                                      // further down
// region_in, region_out: "size" bytes at a place of a region. The sorts: 0 memory, 1 ports, 2 a chip's card, 3 the helper chip.
// a chip's card through the two old ports cf8 and cfc: say which chip and place, then read. Which chip: the name _ADR near the
// region says so
// card_place: open the card of the chip this region belongs to, at this place. The answer is the port behind which it lies.
u64 card_place(u64 r, u64 at)
{
    u64 n = r; u64 adr = 0; while (n && !adr) { n = get64(n + N_ABOVE); if (n) adr = name_below(n, letters_((u8 *)"_ADR")); }
    u64 a = 0; if (adr) a = number_of(t_ask_name(adr));
    return 0x80000000 | (a >> 16 & 31) << 11 | (a & 7) << 8 | (at & 0xfc);
}
// region_in: read from a region: memory, a door, a chip's card, or the helper chip.
u64 region_in(u64 r, u64 at, u64 size)
{
    u64 sort = get64(r + N_A); at = at + get64(r + N_B);
    if (sort == 0) return memory_in(at, size);
    if (sort == 1) return port_in(at, size);
    if (sort == 2) { port_out(0xcf8, 4, card_place(r, at)); return port_in(0xcfc + (at & 3), size); }
    if (sort == 3) return ec_talk(0x80, at, 0);
    t_stop((u8 *)"a sort of hardware that Golem can't ask yet: ", get64(r)); return 0;
}
// DRY: some programs do more than we want. Then what they write to the hardware is thrown away, only what they read is real.
// (Numbers they keep for themselves in the tree still change.)
u64 t_dry;
void region_out(u64 r, u64 at, u64 size, u64 n)
{
    if (t_dry) return;
    u64 sort = get64(r + N_A); at = at + get64(r + N_B);
    if (sort == 0) memory_out(at, size, n);
    else if (sort == 1) port_out(at, size, n);
    else if (sort == 2) { port_out(0xcf8, 4, card_place(r, at)); port_out(0xcfc + (at & 3), size, n); }
    else if (sort == 3) ec_talk(0x81, at, n);
    else t_stop((u8 *)"a sort of hardware that Golem can't ask yet: ", get64(r));
}

// FIELDS: bits somewhere in a region. The hardware is read in units of 1, 2 or 4 bytes; we fetch each unit once and pick out the
// bits.
// Two special kinds, both kept in N_E as (sort, first name, second name, number):
//   1  behind another field: write the number of the unit into the first name, then the second name is that unit
//   2  a cupboard with drawers: first write the number of the drawer into the first name, then read as usual
void field_set(u64 f, u64 x);
u64 field_get(u64 f);
// field_size: in units of how many bytes this field is read.
u64 field_size(u64 f) { u64 a = get64(f + N_D) & 15; if (a == 2) return 2; if (a == 3 || a == 4) return 4; return 1; }
// unit_in: read one unit of a field. Some have to be chosen first, by writing their number somewhere else.
u64 unit_in(u64 f, u64 at, u64 size)
{
    u64 e = get64(f + N_E);
    if (e && get64(e) == 1) { field_set(get64(e + 8), number_(at)); return number_of(field_get(get64(e + 16))); }
    if (e) field_set(get64(e + 8), number_(get64(e + 24)));
    return region_in(get64(f + N_A), at, size);
}
// unit_out: the same for writing.
void unit_out(u64 f, u64 at, u64 size, u64 n)
{
    u64 e = get64(f + N_E);
    if (e && get64(e) == 1) { field_set(get64(e + 8), number_(at)); field_set(get64(e + 16), number_(n)); return; }
    if (e) field_set(get64(e + 8), number_(get64(e + 24)));
    region_out(get64(f + N_A), at, size, n);
}
// field_get: what a field holds. Up to 64 bits: a number. More: bytes.
u64 field_get(u64 f)                                       // up to 64 bits: a number. More: bytes
{
    u64 bits = get64(f + N_C); u64 first = get64(f + N_B); u64 size = field_size(f); u64 each = size * 8;
    u64 to = t_take(bits / 8 + 9); u8 *b = (u8 *)to; u64 unit = 0; u64 have = 0;
    for (u64 i = 0; i < bits && !t_wrong[0]; i++) {
        u64 p = first + i; if (!have || p % each == 0) { unit = unit_in(f, p / each * size, size); have = 1; }
        if (unit >> (p % each) & 1) b[i / 8] = b[i / 8] | (u8)(1 << (i & 7));
    }
    if (bits <= 64) return number_(get64(to));
    return thing(T_BYTES, to, (bits + 7) / 8);
}
u64 bytes_of(u64 x);                                       // further down: any thing as bytes
// field_set: write into a field of a region. Fields can be a few bits wide, so what stands beside them is read first and put
// back.
void field_set(u64 f, u64 x)
{
    if (get64(f + N_KIND) != K_FIELD) { t_stop((u8 *)"not a field: ", get64(f)); return; }
    u64 bits = get64(f + N_C); u64 first = get64(f + N_B); u64 size = field_size(f); u64 each = size * 8; x = bytes_of(x);
    u8 *b = (u8 *)get64(x + 8); u64 have = get64(x + 16) * 8; u64 i = 0;
    while (i < bits && !t_wrong[0]) {
        // the bits beside ours: 0 = leave them, 1 = write ones, 2 = write zeros
        u64 p = first + i; u64 u = p / each; u64 rule = get64(f + N_D) >> 5 & 3; u64 unit = 0;
        if (p % each || bits - i < each) { if (rule == 0) unit = unit_in(f, u * size, size); if (rule == 1) unit = 0 - (u64)1; }
        while (i < bits && (first + i) / each == u) {
            u64 bit = (first + i) % each; u64 on_ = 0; if (i < have) on_ = b[i / 8] >> (i & 7) & 1;
            if (on_) unit = unit | (u64)1 << bit; else unit = unit & flip((u64)1 << bit);
            i++;
        }
        unit_out(f, u * size, size, unit);
    }
}
// piece_get, piece_set: the same for bits in a row of bytes.
u64 piece_get(u64 n)
{
    u64 x = get64(n + N_A); u8 *from = (u8 *)get64(x + 8); u64 most = get64(x + 16) * 8; u64 bits = get64(n + N_C);
    u64 first = get64(n + N_B); u64 to = t_take(bits / 8 + 9); u8 *b = (u8 *)to;
    for (u64 i = 0; i < bits; i++) {
        u64 p = first + i; if (p < most && from[p / 8] >> (p & 7) & 1) b[i / 8] = b[i / 8] | (u8)(1 << (i & 7));
    }
    if (bits <= 64) return number_(get64(to));
    return thing(T_BYTES, to, (bits + 7) / 8);
}
// piece_set: write some bits in the middle of a row of bytes. What stands around them stays.
void piece_set(u64 n, u64 v)
{
    u64 x = get64(n + N_A); u8 *to = (u8 *)get64(x + 8); u64 most = get64(x + 16) * 8; u64 bits = get64(n + N_C);
    u64 first = get64(n + N_B); v = bytes_of(v); u8 *b = (u8 *)get64(v + 8); u64 have = get64(v + 16) * 8;
    for (u64 i = 0; i < bits; i++) {
        u64 p = first + i; if (p >= most) return;
        u64 on_ = 0; if (i < have) on_ = b[i / 8] >> (i & 7) & 1;
        u8 one = (u8)(1 << (p & 7)); if (on_) to[p / 8] = to[p / 8] | one; else to[p / 8] = to[p / 8] & (255 - one);
    }
}
