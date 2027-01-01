// drivers/usb/rows.c: our own USB driver: its rows of orders
// (It belongs to drivers/usb/look.c, which says what all of it is about.)

// ---- Our own driver
//
// HOW THE CONTROLLER WORKS: we never talk to a device. We write notes of 16 bytes into a round row in memory and ring a bell; the
// controller fetches them, talks to the device by itself, and writes an answer into another round row. There is one row for
// orders to the controller, one for its answers, and one for each pipe of a device.
// ROUND: the last place of a row holds a note "go back to the beginning". The lowest bit of a note's last part is its TURN: 1 in
// the first round, 0 in the second, and so on. That is how each side sees which notes are new. So this bit is written last.
// A DEVICE gets a number (its slot), and a piece of memory in which the controller keeps what it knows about it. We hand over a
// first version of it: which port, which speed, which pipes.
//
// ONE DEVICE AT A TIME, and only at the controller's own ports, not behind a hub: so one piece of memory is enough, and it stays
// short.
// THE SAFETY NOTE: while we try, golem\usb-trying lies on the pendrive. If the PC freezes, the next try sees it, and leaves it
// alone.
// GIVING IT BACK: at the end the controller is reset (then it has forgotten our memory), only then the memory is given back, and
// the firmware is asked to take over again.

// Our piece of memory, in pages of 4096: the list of devices (with the note about the row of answers behind it), orders, answers,
// what we hand over about a device, what the controller keeps about it, the three pipes (orders, in, out), what is being carried,
// the list of pages for the controller itself, and from page 10 on those pages.
enum { XM_DEVICES = 0, XM_NOTE = 2048, XM_ANSWERS = 8192, XM_HAND = 12288, XM_KEPT = 16384, XM_DATA = 32768, XM_LIST = 36864,
    XM_FREE = 40960 };
enum { ROW_ORDERS = 0, ROW_TALK = 1, ROW_IN = 2, ROW_OUT = 3, ROW_LAST = 255 };  // our four rows; the last place in each
// Kinds of notes.
enum { XN_PLAIN = 1, XN_QUESTION = 2, XN_DATA = 3, XN_END = 4, XN_BACK = 6, XN_SLOT = 9, XN_SLOT_OFF = 10, XN_ADDRESS = 11,
    XN_PIPES = 12, XN_BETTER = 13, XN_CARRIED = 32, XN_DONE = 33 };

// our memory; how many pages; could the controller use memory by itself before we came?
u64 xm, xm_pages, xh_was;
// for each row: the next free place, and its turn now
u64 xr_at0, xr_at1, xr_at2, xr_at3, xr_turn0, xr_turn1, xr_turn2, xr_turn3;
u64 xa_at, xa_turn;                                        // the same for the row of answers
u64 xa_state, xa_control;                                  // the last answer
// where the bells and the clockwork are; how big one note about a pipe is (32 or 64)
u64 xh_bells, xh_clock, xh_note_size;
// the device's number; how the last thing ended (1 = well, 13 = well but short, 0 = no answer at all)
u64 xh_slot, xh_code;
u8 *xh_why;

// xh_put: write to the USB chip.
void xh_put(u64 at, u64 n) { chip_write(xh, 0, at, n & 0xffffffff); }
// xh_put_long: put 8 bytes into the chip, the lower half first: that's the rule.
void xh_put_long(u64 at, u64 n) { xh_put(at, n); xh_put(at + 4, n >> 32); }
// xh_until: until these bits are what we want, at most so many thousandths of a second. 1 = they are.
u64 xh_until(u64 at, u64 bits, u64 want, u64 most)
{
    for (u64 i = 0; i <= most; i++) { if ((xh_get(at) & bits) == want && !chip_no) return 1; pause(1); } return 0;
}

// row_place: where a row lies.   row_new: empty it and begin again.
u64 row_place(u64 r) { if (r == ROW_ORDERS) return xm + 4096; return xm + 16384 + r * 4096; }
// row_keep: remember how far we are in a list, and which way round its marks count now.
void row_keep(u64 r, u64 at, u64 turn)
{
    if (r == 0) { xr_at0 = at; xr_turn0 = turn; }
    else if (r == 1) { xr_at1 = at; xr_turn1 = turn; }
    else if (r == 2) { xr_at2 = at; xr_turn2 = turn; }
    else { xr_at3 = at; xr_turn3 = turn; }
}
// row_new: begin a list from the start.
void row_new(u64 r) { fill((u8 *)row_place(r), 0, 4096); row_keep(r, 0, 1); }
// row_add: one more note at the end of a row. "what" and "size" are its first parts, "control" the last one (without the turn).
// The answer is where it lies.
u64 row_add(u64 r, u64 what, u64 size, u64 control)
{
    u64 at = xr_at3; u64 turn = xr_turn3; if (r == 0) { at = xr_at0; turn = xr_turn0; }
    if (r == 1) { at = xr_at1; turn = xr_turn1; } if (r == 2) { at = xr_at2; turn = xr_turn2; }
    u64 p = row_place(r) + at * 16; put64(p, what); put32(p + 8, size); put32(p + 12, control | turn); at++;
    // go back to the beginning (2 = and then the turn changes). If the note before belongs together with the next one (16), this
    // one does too
    if (at == ROW_LAST) {
        u64 b = row_place(r) + at * 16; put64(b, row_place(r)); put32(b + 8, 0);
        put32(b + 12, (u64)XN_BACK << 10 | 2 | (control & 16) | turn); at = 0; turn = !turn;
    }
    row_keep(r, at, turn); return p;
}

// answer_next: the next answer, at most so many thousandths of a second later. 1 = there is one.
u64 answer_next(u64 most)
{
    u64 p = xm + XM_ANSWERS + xa_at * 16;
    for (u64 i = 0; i <= most * 10; i++) {
        if ((get32(p + 12) & 1) == xa_turn) {
            // (a question in between, so that the rest is surely read after the turn)
            xh_get(xh_base + XH_STATE);
            xa_state = get32(p + 8); xa_control = get32(p + 12); xa_at++; if (xa_at == 256) { xa_at = 0; xa_turn = !xa_turn; }
            xh_put_long(xh_clock + 0x38, (xm + XM_ANSWERS + xa_at * 16) | 8); return 1;                    // "read up to here"
        }
        ask(boot, 248, 100, 0, 0, 0, 0, 0);
    }
    return 0;
}
// answer_for: wait for the answer of this kind, and step over others (a port changed, for example). Only answers about our device
// count.
u64 answer_for(u64 kind, u64 pipe, u64 most)
{
    for (u64 i = 0; i < 64; i++) {
        xh_code = 0; if (!answer_next(most)) return 0;
        if ((xa_control >> 10 & 63) != kind) continue;
        if (kind == XN_CARRIED && (xa_control >> 24 != xh_slot || (xa_control >> 16 & 31) != pipe)) continue;
        xh_code = xa_state >> 24; return xh_code == 1 || xh_code == 13;
    }
    return 0;
}
// xh_order: one order to the controller itself. 1 = done.
u64 xh_order(u64 what, u64 control)
{
    row_add(ROW_ORDERS, what, 0, control); xh_put(xh_bells, 0); return answer_for(XN_DONE, 0, 2000);
}

// xh_ask: one question or order to the device, over its pipe for orders. The first byte's top bit says that it answers. What is
// carried lies at XM_DATA. 1 = done.
u64 xh_ask(u64 kind, u64 order_, u64 value, u64 index, u64 size)
{
    u64 in_ = kind >> 7; u64 way = 0; if (size) way = 2 + in_; if (in_) fill((u8 *)(xm + XM_DATA), 0, 4096);
    // (64 = the question itself lies in the note)
    row_add(ROW_TALK, kind | order_ << 8 | value << 16 | index << 32 | size << 48, 8, (u64)XN_QUESTION << 10 | 64 | way << 16);
    if (size) row_add(ROW_TALK, xm + XM_DATA, size, (u64)XN_DATA << 10 | in_ << 16);
    // the thanks go the other way round; 32 = and tell us
    row_add(ROW_TALK, 0, 0, (u64)XN_END << 10 | 32 | (u64)(!(size && in_)) << 16);
    xh_put(xh_bells + xh_slot * 4, 1); return answer_for(XN_CARRIED, 1, 2000);
}

// xh_carry: a bulk pipe: "size" bytes (at most 4096) at XM_DATA, in or out. "pipe" is its number as the device says it. The
// answer: how many bytes were carried.
u64 xh_carry(u64 pipe, u64 size, u64 most)
{
    u64 in_ = pipe >> 7; u64 where = (pipe & 15) * 2 + in_; u64 r = ROW_OUT; if (in_) r = ROW_IN;
    // 4 = tell us too if less came
    row_add(r, xm + XM_DATA, size, (u64)XN_PLAIN << 10 | 32 | 4); xh_put(xh_bells + xh_slot * 4, where);
    if (!answer_for(XN_CARRIED, where, most)) return 0;
    u64 left = xa_state & 0xffffff; if (left > size) return 0; return size - left;
}
