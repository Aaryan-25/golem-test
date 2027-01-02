// golem/traffic.c: the table of the internet's traffic: how it lies in memory, and how it's read
// (It goes on in golem/online/count.c, which fills it, golem/online/told.c, and eye/pages/traffic.c.)
//
// WHAT LEAVES THIS PC, AND WHAT COMES IN. The ears (golem/ears.c) only know what each script tells them. This table knows better:
// every packet is counted at the last spot before the driver of the phone or of the Wi-Fi, where nobody gets past, whoever made
// it. A script that never says a word still stands here, and so does a call that nobody answered.
//
// ONE ROW is one place on the internet (address, port, kind) for one of us: a command of Golem's, or a room. "Port" is the door
// at that place: 443 is sealed web pages, 53 names.
//
// THREE SHELVES, so that nobody can push out somebody else's rows: Golem's own, the rooms', and what came without being asked
// for. If a shelf is full, the row that carried the least is added to "others" on that shelf. So no byte is ever lost from the
// sum, and whoever carried much always stays.
//
// NAMES come out of the answers about names that pass by here too. A number that nobody asked a name for stays a number.
//
// It's only in memory, and only since the PC was switched on. Golem makes it when the setting "traffic" is on
// (golem/keeps/wishes.c). Its place stands in the ears (EAR_TRAFFIC), so Eye finds it.
enum { T_MARK = 0, T_ON = 8, T_OUT = 16, T_IN = 24, T_OUT_MANY = 32, T_IN_MANY = 40, T_CHANGES = 48, T_SINCE = 56, T_NEXT_NAME = 64,
    T_UNSENT = 72, T_ROWS = 128, T_MARK_IS = 0x31434946465254 };
//   0 a mark   8 1 = it's counted now   16, 24 all bytes out and in   32, 40 all packets   48 counts up with each packet
//   56 when it began (ear_now)   64 where the next name goes   72 packets that the driver didn't take
enum { TR_WHO = 0, TR_NAME = 24, TR_IP = 88, TR_PORT = 96, TR_KIND = 104, TR_OUT = 112, TR_IN = 120, TR_CALLS = 128, TR_LAST = 136,
    TR_OURS = 144, TR_FLAGS = 152, TR_SIZE = 160, TR_WHO_MOST = 23, TR_NAME_MOST = 63 };
//   0 who   24 the name of the place   88 its address   96 its port   104 the kind (below 256: 6 TCP, 17 UDP, 1 ping; else what
//   isn't IP)   112, 120 bytes   128 how many connections were asked for   136 when (ticks)   144 our own port   152 see below
enum { TF_USED = 1, TF_REFUSED = 2, TF_NAMES = 4, TF_OTHERS = 8 };
//   1 the row is in use   2 the place said "go away"   4 it has more names than this one   8 the row "others" of its shelf
enum { SHELVES = 3, SHELF_GOLEM = 0, SHELF_ROOMS = 1, SHELF_UNASKED = 2, T_MOST = 512 };
enum { TN_IP = 0, TN_SHELF = 8, TN_NAME = 16, TN_SIZE = 80, TN_MOST = 128, T_NAMES = 128 + 512 * 160,
    T_ALL = 128 + 512 * 160 + 128 * 80 };

// shelf_first: the first row of a shelf: that's its row "others".   shelf_end: the one behind its last.
u64 shelf_first(u64 shelf) { if (shelf == SHELF_GOLEM) return 0; if (shelf == SHELF_ROOMS) return 128; return 448; }
// shelf_end: where the next shelf begins.
u64 shelf_end(u64 shelf) { if (shelf == SHELF_GOLEM) return 128; if (shelf == SHELF_ROOMS) return 448; return T_MOST; }
// shelf_of: on which shelf is this row?
u64 shelf_of(u64 i) { if (i < 128) return SHELF_GOLEM; if (i < 448) return SHELF_ROOMS; return SHELF_UNASKED; }
// traffic_row: where row number i is, in a table that lies here.
u64 traffic_row(u64 table, u64 i) { return table + T_ROWS + i * TR_SIZE; }
// traffic_table: where the table is. 0 = there's none, or it isn't counted now.
u64 traffic_table()
{
    if (!ears) return 0;
    u64 t = get64(ears + EAR_TRAFFIC); if (!t || get64(t + T_MARK) != T_MARK_IS || !get64(t + T_ON)) return 0;
    return t;
}
// traffic_wish: the setting was read: count, or don't. The table stays as it is while it's off, so nothing that looks at it just
// now finds it gone.
void traffic_wish(u64 on)
{
    if (!ears) return;
    u64 t = get64(ears + EAR_TRAFFIC);
    if (!t && on) {
        t = (u64)take(T_ALL); if (!t) return;
        fill((u8 *)t, 0, T_ALL); put64(t + T_MARK, T_MARK_IS); put64(t + T_SINCE, ear_now()); put64(ears + EAR_TRAFFIC, t);
    }
    if (t) put64(t + T_ON, on);
}
// traffic_take: a copy of the whole table, as it is at one moment: no packet is counted meanwhile. 0 = there's none.
u64 traffic_take(u8 *to)
{
    u64 t = traffic_table(); if (!t) return 0;
    u64 was = ears_hold(); copy(to, (u8 *)t, T_ALL); ears_free(was); return 1;
}
// traffic_fits: do all rows together have as many bytes as went past the driver? If not, something is wrong here, and whoever
// shows the table has to say so.
u64 traffic_fits(u64 t)
{
    u64 o = 0; u64 n = 0;
    for (u64 i = 0; i < T_MOST; i++) { o = o + get64(traffic_row(t, i) + TR_OUT); n = n + get64(traffic_row(t, i) + TR_IN); }
    return o == get64(t + T_OUT) && n == get64(t + T_IN);
}
// traffic_ip: an address the way people write it: four numbers with dots.
void traffic_ip(u8 *to, u64 ip)
{
    for (u64 i = 0; i < 4; i++) { add_number(to, ip >> (24 - i * 8) & 255, 0); if (i < 3) add(to, (u8 *)"."); }
}
// traffic_what: what this row is, in a word or two: what people use this port for. It's only a habit: behind 443 there can be
// anything.
u8 *traffic_what(u64 r)
{
    u64 k = get64(r + TR_KIND); u64 p = get64(r + TR_PORT); if (get64(r + TR_FLAGS) & TF_OTHERS) return (u8 *)"small ones";
    if (k == 0x0806) return (u8 *)"who is where";
    if (k == 0x888e) return (u8 *)"Wi-Fi's lock";
    if (k == 0x86dd) return (u8 *)"IPv6";
    if (k == 1) return (u8 *)"ping";
    if (k == 2) return (u8 *)"groups";
    if (k != 6 && k != 17) return (u8 *)"something else";
    if (p == 53) return (u8 *)"names";
    if (p == 853) return (u8 *)"names, sealed";
    if (k == 17 && p == 67) return (u8 *)"our address";
    if (k == 17 && p == 123) return (u8 *)"the time";
    if (k == 17 && p == 443) return (u8 *)"web, sealed";
    if (k == 6 && p == 443) return (u8 *)"web, sealed";
    if (k == 6 && p == 80) return (u8 *)"web, open";
    if (k == 17) return (u8 *)"loose";
    return (u8 *)"connection";
}
// traffic_place: the place of a row: its name, or its number. "most": at least 20 letters.
void traffic_place(u8 *to, u64 r, u64 most)
{
    u64 k = get64(r + TR_KIND); u8 t[100]; t[0] = 0; u8 *name = (u8 *)(r + TR_NAME);
    if (get64(r + TR_FLAGS) & TF_OTHERS) add(t, (u8 *)"others");
    else if (k > 255) add(t, (u8 *)"the network around");
    else if (get64(r + TR_IP) == 0xffffffff) add(t, (u8 *)"everybody around");
    else if (*name) ear_text(t, name, TR_NAME_MOST);
    else traffic_ip(t, get64(r + TR_IP));
    if (get64(r + TR_FLAGS) & TF_NAMES) add(t, (u8 *)" ...");
    // (too long: the end of a name says whose it is, so the beginning goes)
    u64 n = length(t); to[0] = 0; if (n <= most) { add(to, t); return; }
    add(to, (u8 *)".."); add(to, t + n - most + 2);
}
// traffic_who: who it was.
void traffic_who(u8 *to, u64 r, u64 i)
{
    u64 s = shelf_of(i); to[0] = 0;
    if (get64(r + TR_FLAGS) & TF_OTHERS) {
        if (s == SHELF_GOLEM) add(to, (u8 *)"Golem");
        else if (s == SHELF_ROOMS) add(to, (u8 *)"rooms"); else add(to, (u8 *)"nobody asked");
        return;
    }
    if (s == SHELF_UNASKED) { add(to, (u8 *)"nobody asked"); return; }
    ear_text(to, (u8 *)(r + TR_WHO), TR_WHO_MOST);
}
// traffic_order: the numbers of all rows in use, the biggest first. "to" has room for all. "shelf": only this one (SHELVES =
// all).
// How many.
u64 traffic_order(u64 t, u64 *to, u64 shelf)
{
    u64 many = 0; for (u64 i = 0; i < T_MOST; i++) {
        u64 r = traffic_row(t, i); if (!get64(r + TR_FLAGS) || (shelf < SHELVES && shelf_of(i) != shelf)) continue;
        u64 size = get64(r + TR_OUT) + get64(r + TR_IN); u64 k = many;
        while (k > 0 && get64(traffic_row(t, to[k - 1]) + TR_OUT) + get64(traffic_row(t, to[k - 1]) + TR_IN) < size) {
            to[k] = to[k - 1]; k--;
        }
        to[k] = i; many++;
    }
    return many;
}
