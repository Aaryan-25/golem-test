// needle/compiler/lines.c: the compiler, 3: whole lines: if, while, for, return
// (It belongs to needle/compiler/words.c, which says what all of it is about.)

// ---- Whole lines: if, while, for, return, { }
u64 room_used;                                             // how much of the pile this function uses for its own variables
u64 gives;                                                 // what this function gives back (a type)
// for continue and break: chains of gaps (each gap holds the one before)
u64 loop_again, loop_out;
u64 in_loop;

// jump_if_not: jump away if the sum just read is 0. Gives the gap.
u64 jump_if_not()
{
    if (!kind_of) wrong((u8 *)"this gives nothing back");
    fetch(); order((u8 *)"4885c00f84"); order_32(0); return orders_size - 4;
}

// jump: go somewhere else. Where to is not known yet, so it gives the gap.
u64 jump() { order((u8 *)"e9"); order_32(0); return orders_size - 4; }
// land: the jump that has its gap there comes here.
void land(u64 hole) { put32((u64)orders_out + hole, orders_size - hole - 4); }
// land_all: many jumps that all wait for the same place: each one holds where the one before it stands. Now the place is known,
// so all of them get it.
void land_all(u64 chain) { while (chain) { u64 before = get32((u64)orders_out + chain); land(chain); chain = before; } }
// jump_back: go to a place further up, which is known already.
void jump_back(u64 to) { order((u8 *)"e9"); order_32(to - orders_size - 4); }

// own_variables: a function's own variables, like  u64 a = 1, b;  or  u8 t[64];  Each gets its place on the pile, below the mark.
void own_variables()                                       // u64 a = 1; u8 b[20]; ...  ("type" was just read)
{
    u64 first = type; u64 bare = first; while (bare >= T_PLACE) bare = bare - T_PLACE;
    while (!mistake) {
        if (word != W_NAME) { wrong((u8 *)"a name is missing"); return; }
        u8 *t = word_at; u64 n = word_length; next();
        if (word == '[') {
            next(); expression();
            if (where != NUMBER_ITSELF || !value) { wrong((u8 *)"the size must be a plain number"); return; }
            expect(']', (u8 *)"a ] is missing"); room_used = room_used + (value * size_of(first) + 7) / 8 * 8;
            new_name(t, n, N_NEAR_ROW, first, 0 - room_used);
        } else {
            room_used = room_used + 8; u64 v = 0 - room_used;
            if (word == '=') {
                next(); expression(); if (mistake) return;
                if (!kind_of) { wrong((u8 *)"this gives nothing back"); return; }
                if (first == T_BYTE && kind_of != T_BYTE && !(where == NUMBER_ITSELF && value < 256)) {
                    wrong((u8 *)"this may not fit in one byte: write (u8) before it"); return;
                }
                if ((first >= T_PLACE) != (kind_of >= T_PLACE) && !(where == NUMBER_ITSELF && value == 0)) {
                    wrong((u8 *)"a number and a place are mixed up here"); return;
                }
                fetch(); touch((u8 *)"4889", 0, NEAR, v);
            }
            new_name(t, n, N_NEAR, first, v);              // only from here on: it can't be used in its own first value
        }
        if (word != ',') break;
        next(); first = bare; while (word == '*') { first = first + T_PLACE; next(); }
    }
    expect(';', (u8 *)"a ; is missing");
}

u64 things;                                                // how many things this function is given
// go_back: the end of a function: take the pile back to how it was, and return to whoever called.
void go_back() { order((u8 *)"c9c2"); order_byte(things * 8); order_byte(things * 8 >> 8); }

// statement: one line, or several in { }. For each kind it writes the orders that decide where to go on:
//   if      work out the sum; if it is 0, jump over the inside
//   while   the same, and at the end of the inside jump back to the sum
//   for     like while, with a step that is done after each round
void statement()
{
    if (word == '{') {
        u64 old = names_count; next(); while (word && word != '}') statement();
        expect('}', (u8 *)"a } is missing"); names_count = old; return;      // what was named in here is forgotten again
    }
    if (word == ';') { next(); return; }
    if (word_is((u8 *)"if")) {
        next(); expect('(', (u8 *)"a ( is missing"); expression(); expect(')', (u8 *)"a ) is missing"); if (mistake) return;
        u64 not = jump_if_not(); statement();
        if (word_is((u8 *)"else")) { next(); u64 over = jump(); land(not); statement(); land(over); } else land(not);
        return;
    }
    if (word_is((u8 *)"while") || word_is((u8 *)"for")) {
        u64 is_for = word_is((u8 *)"for"); u64 old = names_count; u64 out_before = loop_out; u64 again_before = loop_again;
        u64 before = in_loop;
        next(); expect('(', (u8 *)"a ( is missing");
        if (is_for) {
            if (type_word()) own_variables(); else { if (word != ';') expression(); expect(';', (u8 *)"a ; is missing"); }
        }
        if (mistake) return;
        u64 start = orders_size; u64 out_ = 0; u64 has = 1; if (is_for && word == ';') has = 0;
        if (has) { expression(); if (mistake) return; out_ = jump_if_not(); }
        u64 step = 0;
        // the step is written before the inside, and jumped over the first time
        // for: its last part (i++) stands before the block, but has to run after it. So the order jumps over it now, and comes
        // back to it.
        if (is_for) {
            expect(';', (u8 *)"a ; is missing");
            if (word != ')') { u64 over = jump(); step = orders_size; expression(); jump_back(start); land(over); }
        }
        // The block itself. "break" and "continue" in it leave jumps behind that nobody knows the end of yet.
        expect(')', (u8 *)"a ) is missing"); if (mistake) return;
        loop_out = 0; loop_again = 0; in_loop = 1; statement(); if (mistake) return;
        // Now both places are known: "continue" goes to the next round, "break" behind the loop.
        land_all(loop_again); if (step) jump_back(step); else jump_back(start);
        if (has) land(out_);
        land_all(loop_out); loop_out = out_before; loop_again = again_before; in_loop = before; names_count = old; return;
    }
    // break and continue: a jump into the unknown, hung onto the chain of those before.
    if (word_is((u8 *)"break") || word_is((u8 *)"continue")) {
        if (!in_loop) { wrong((u8 *)"this only goes inside while or for"); return; }
        u64 out_ = word_is((u8 *)"break"); next(); u64 hole = jump();
        if (out_) { put32((u64)orders_out + hole, loop_out); loop_out = hole; }
        else { put32((u64)orders_out + hole, loop_again); loop_again = hole; }
        expect(';', (u8 *)"a ; is missing"); return;
    }
    // return: what is given back has to fit the function's type.
    if (word_is((u8 *)"return")) {
        next();
        if (word != ';') {
            if (!gives) { wrong((u8 *)"this function gives nothing back"); return; }
            expression(); if (!kind_of) wrong((u8 *)"this gives nothing back");
            if (mistake) return;
            if (gives == T_BYTE && kind_of != T_BYTE && !(where == NUMBER_ITSELF && value < 256)) {
                wrong((u8 *)"this may not fit in one byte: write (u8) before it"); return;
            }
            fetch();
        } else if (gives) { wrong((u8 *)"this function must give something back"); return; }
        go_back(); expect(';', (u8 *)"a ; is missing"); return;
    }
    // A new variable, or else simply something to work out.
    if (type_word()) { own_variables(); return; }
    expression(); expect(';', (u8 *)"a ; is missing");
}
