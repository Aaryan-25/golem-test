// needle/compiler/orders.c: the compiler, 3: orders for the processor
// (It belongs to needle/compiler/words.c, which says what all of it is about.)

// ---- 3. Orders
u8 *orders_out; u64 orders_size;                           // the new program's orders
// order: write an order into the program: "4889c1" = the bytes 48 89 c1.
void order(u8 *t)
{
    if (orders_size > COMPILE_ROOM - 100) { wrong((u8 *)"the program is too big"); orders_size = 0; }
    while (*t) { orders_out[orders_size] = (u8)(hex_value(t[0]) * 16 + hex_value(t[1])); orders_size++; t = t + 2; }
}

// order_byte: one byte.   order_32: a number of 4 bytes.
void order_byte(u64 n) { orders_out[orders_size] = (u8)n; orders_size++; }
// order_32: put four bytes behind the orders made so far.
void order_32(u64 n) { put32((u64)orders_out + orders_size, n); orders_size = orders_size + 4; }

// Gaps to fill at the end: two numbers each, where the gap is and what goes there (kind 0: a place in the data, 1: a function).
u64 *gaps; u64 gaps_count;
enum { GAP_ROOM = 60000 };
// gap: leave 4 empty bytes, and note what belongs in them.
void gap(u64 kind, u64 what)
{
    if (gaps_count >= GAP_ROOM) { wrong((u8 *)"the program is too big"); return; }
    gaps[gaps_count * 2] = orders_size; gaps[gaps_count * 2 + 1] = what * 2 + kind; gaps_count++; order_32(0);
}

// WHERE A VALUE IS. While reading a sum, the part just read isn't fetched into rax right away. Often the next order can use
// it where it is, which makes the new program shorter and faster. So "where" says where it is now, and "value" which one:
enum {
    NUMBER_ITSELF = 1,       // a plain number: "value"
    NEAR = 2, FAR = 3,       // in memory: on the pile at "value" from the mark, or in the data at "value"
    NEAR_PLACE = 4, FAR_PLACE = 5,   // not what's in memory there, but the place itself
    IN_RAX = 6,              // already in rax
    AT_RAX = 7               // in memory, at the place that is in rax
};
u64 where, value, kind_of;   // kind_of: its type

// touch: an order that works on memory. "t" is the order's own bytes, box 0 = rax, 1 = rcx.
void touch(u8 *t, u64 box_, u64 w, u64 v)
{
    order(t);
    if (w == NEAR || w == NEAR_PLACE) {
        if (v + 128 < 256) { order_byte(0x45 + box_ * 8); order_byte(v); }      // close to the mark: one byte is enough
        else { order_byte(0x85 + box_ * 8); order_32(v); }
    } else { order_byte(0x05 + box_ * 8); gap(0, v); }
}

// number_into: a plain number into a box, with the shortest order that does it (a 0 has a very short one of its own).
void number_into(u64 box_, u64 n)
{
    if (n == 0) { if (box_) order((u8 *)"31c9"); else order((u8 *)"31c0"); }
    else if (n < 0x100000000) { order_byte(0xb8 + box_); order_32(n); }
    else { order((u8 *)"48"); order_byte(0xb8 + box_); order_32(n); order_32(n >> 32); }
}

// fetch: bring the value into a box. (AT_RAX and IN_RAX can only go to rax.)
// fetch_into: write the order that brings a value into this box of the processor.
void fetch_into(u64 box_, u64 w, u64 v, u64 t)
{
    if (w == NUMBER_ITSELF) number_into(box_, v);
    if (w == NEAR || w == FAR) { if (t == T_BYTE) touch((u8 *)"0fb6", box_, w, v); else touch((u8 *)"488b", box_, w, v); }
    if (w == NEAR_PLACE || w == FAR_PLACE) touch((u8 *)"488d", box_, w, v);
    if (w == AT_RAX) { if (t == T_BYTE) order((u8 *)"0fb600"); else order((u8 *)"488b00"); }
}

// fetch: into rax, where the next step expects it.
void fetch() { fetch_into(0, where, value, kind_of); where = IN_RAX; }
// waits: can it stay where it is while something else is worked out?
u64 waits(u64 w) { return w != IN_RAX && w != AT_RAX; }

void expression();

// call: a function of ours. Everything it needs is put on the pile, first to last; it cleans up the pile itself.
void call(u64 *f)
{
    u64 count = 0; u8 *name_at = word_at; u64 name_length = word_length; next();
    while (word && word != ')') {
        expression(); if (kind_of == T_NOTHING) { wrong((u8 *)"this gives nothing back"); return; }
        fetch(); order((u8 *)"50"); count++;
        if (word == ',') { next(); if (word == ')') wrong((u8 *)"something is missing after the comma"); }
        else if (word != ')') wrong((u8 *)"a , or ) is missing");
    }
    next(); if (mistake) return;
    if (f[2] == N_FUNCTION) {
        if (count != f[5]) {
            word_at = name_at; word_length = name_length; wrong((u8 *)"it's given too many or too few things"); return;
        }
        order((u8 *)"e8"); gap(1, (f - names) / 6); kind_of = f[3];
    } else {
        // A function of the firmware: it wants the first four things in boxes (rcx, rdx, r8, r9), the others on the pile, and
        // the pile at a round place. r12 remembers where our pile was. Always ten things (see "ask" in golem/tools.c).
        if (count != 10) { wrong((u8 *)"a firmware function is always given ten things"); return; }
        fetch_into(0, NEAR, f[4], T_NUMBER);
        // the last six, last one first
        order((u8 *)"4989e44883e4f0"); for (u64 i = 0; i < 6; i++) { order((u8 *)"41ff7424"); order_byte(i * 8); }
        order((u8 *)"498b4c2448498b5424404d8b4424384d8b4c2430"); order((u8 *)"4883ec20ffd04c89e44883c450"); kind_of = T_NUMBER;
    }
    where = IN_RAX;
}

// The smallest pieces: a number, a text, a name, something in ( ).
// smallest: read the smallest piece of a sum: a number, a text, a name, or something in ( ).
void smallest()
{
    if (word == W_NUMBER) { where = NUMBER_ITSELF; value = word_number; kind_of = T_NUMBER; next(); return; }
    if (word == W_TEXT) { where = FAR_PLACE; value = word_number; kind_of = T_BYTE + T_PLACE; next(); return; }
    if (word == '(') { next(); expression(); expect(')', (u8 *)"a ) is missing"); return; }
    if (word != W_NAME) { wrong((u8 *)"something is missing before this"); return; }
    u64 *n = find_name(); if (!n) { wrong((u8 *)"nobody knows this name"); return; }
    u64 what = n[2]; kind_of = n[3]; value = n[4];
    if (what == N_FUNCTION || (what == N_NEAR && kind_of == T_FIRMWARE)) {
        u8 *a = word_at; u64 l = word_length; next();
        if (word != '(') { wrong((u8 *)"a ( is missing after the function's name"); return; }
        word_at = a; word_length = l; call(n); return;
    }
    if (what == N_TYPE) { wrong((u8 *)"a type can't be here"); return; }
    if (what == N_NUMBER) where = NUMBER_ITSELF;
    if (what == N_NEAR) where = NEAR;
    if (what == N_FAR) where = FAR;
    if (what == N_NEAR_ROW) { where = NEAR_PLACE; kind_of = kind_of + T_PLACE; }      // a row's name means where it starts
    if (what == N_FAR_ROW) { where = FAR_PLACE; kind_of = kind_of + T_PLACE; }
    next();
}

// size_of: how many bytes a thing of this type takes.
u64 size_of(u64 t) { if (t == T_BYTE) return 1; return 8; }

// can_move: a place that is known already (w, v), and it moves to v2: can that be worked out now? Not if it's too far for the
// processor's short way of writing a distance. And in the data not from the part that is in the file into the part that starts as
// 0, or back: those two lie somewhere else.
u64 can_move(u64 w, u64 v, u64 v2)
{
    if (w == NEAR_PLACE) return v2 + 0x40000000 < 0x80000000;
    return w == FAR_PLACE && (v < COMPILE_ROOM) == (v2 < COMPILE_ROOM) && v2 < 0x40000000;
}
