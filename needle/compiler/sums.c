// needle/compiler/sums.c: the compiler, 3: sums
// (It belongs to needle/compiler/words.c, which says what all of it is about.)

// What can stand behind a piece:  name[number]   name++   name--
// piece_: a piece of a sum, with everything that stands behind it.
void piece_()
{
    smallest();
    while (word == '[') {
        u64 w = where; u64 v = value; u64 t = kind_of;
        if (t < T_PLACE) { wrong((u8 *)"[ only goes after a row or a place"); return; }
        if (!waits(w)) { fetch(); order((u8 *)"50"); }
        next(); expression(); if (kind_of >= T_PLACE || !kind_of) { wrong((u8 *)"inside [ ] must be a number"); return; }
        expect(']', (u8 *)"a ] is missing"); if (mistake) return;
        t = t - T_PLACE; u64 size = size_of(t);
        // known already now
        if (where == NUMBER_ITSELF && can_move(w, v, v + value * size)) {
            where = w - 2; value = v + value * size; kind_of = t; continue;
        }
        fetch(); if (size == 8) order((u8 *)"48c1e003");                                 // times 8
        if (waits(w)) fetch_into(1, w, v, t + T_PLACE); else order((u8 *)"59");
        order((u8 *)"4801c8"); where = AT_RAX; kind_of = t;
    }
    if (word == ONE_MORE || word == ONE_LESS) {
        u64 step = 1; if (kind_of >= T_PLACE) step = size_of(kind_of - T_PLACE);
        if ((where != NEAR && where != FAR) || kind_of == T_BYTE) {
            wrong((u8 *)"++ and -- only work on a whole number or a place with a name"); return;
        }
        u64 w = where; u64 v = value; fetch(); order((u8 *)"4889c1");                    // the answer is the old one
        if (word == ONE_MORE) order((u8 *)"4883c1"); else order((u8 *)"4883e9");
        order_byte(step); touch((u8 *)"4889", 1, w, v); next();
    }
}

// front: read what can stand in front:  !x  -x  *place  &name  (type)x
void front()
{
    if (word == '!') {
        next(); front(); if (!kind_of) wrong((u8 *)"this gives nothing back"); fetch(); order((u8 *)"4885c00f94c00fb6c0");
        kind_of = T_NUMBER; return;
    }
    if (word == '-') { next(); front(); fetch(); order((u8 *)"48f7d8"); kind_of = T_NUMBER; return; }
    if (word == '*') {
        next(); front(); if (kind_of < T_PLACE) { wrong((u8 *)"* only goes before a place"); return; }
        if (where == NEAR_PLACE || where == FAR_PLACE) where = where - 2; else { fetch(); where = AT_RAX; }
        kind_of = kind_of - T_PLACE; return;
    }
    if (word == '&') {
        next(); front();
        if (where == NEAR || where == FAR) where = where + 2;
        else if (where == AT_RAX) where = IN_RAX;
        else { wrong((u8 *)"& only goes before something in memory"); return; }
        kind_of = kind_of + T_PLACE; return;
    }
    if (word == '(') {                                     // a type in ( )? Then what follows is seen as that type
        u8 *s = src; u64 l = line_now; u8 *a = word_at; u64 n = word_length; next();
        if (type_here()) {
            type_word(); u64 t = type; expect(')', (u8 *)"a ) is missing"); front(); if (mistake) return;
            if (where == NUMBER_ITSELF) { if (t == T_BYTE) value = value & 255; }
            // keep only the smallest byte
            else if (t == T_BYTE) { if (kind_of != T_BYTE) { fetch(); order((u8 *)"0fb6c0"); } }
            else if (where != NEAR_PLACE && where != FAR_PLACE && size_of(t) != size_of(kind_of)) fetch();
            kind_of = t; return;
        }
        src = s; line_now = l; word = '('; word_at = a; word_length = n;       // no type: go back to the (
    }
    piece_();
}

// Signs between two pieces. The stronger ones are done first: * / %, then + -, then << >> ... down to ||
// strength: how strongly a sign holds together what is left and right of it. In 1 + 2 * 3 the * is stronger, so it goes first.
u64 strength()
{
    if (word == '*' || word == '/' || word == '%') return 10;
    if (word == '+' || word == '-') return 9;
    if (word == SHIFT_UP || word == SHIFT_DOWN) return 8;
    if (word == '<' || word == '>' || word == AT_MOST || word == AT_LEAST) return 7;
    if (word == IS || word == IS_NOT) return 6;
    if (word == '&') return 5;
    if (word == '^') return 4;
    if (word == '|') return 3;
    if (word == BOTH) return 2;
    if (word == EITHER) return 1;
    return 0;
}

// work_out: when both sides are plain numbers, the sum is done now, and the new program only gets the answer.
u64 work_out(u64 sign, u64 a, u64 b)                       // two plain numbers: do the sum now
{
    if (sign == '*') return a * b;
    if (sign == '/') { if (b) return a / b; wrong((u8 *)"divided by 0"); return 0; }
    if (sign == '%') { if (b) return a % b; wrong((u8 *)"divided by 0"); return 0; }
    if (sign == '+') return a + b;
    if (sign == '-') return a - b;
    if (sign == SHIFT_UP) return a << b;
    if (sign == SHIFT_DOWN) return a >> b;
    if (sign == '<') return a < b;
    if (sign == '>') return a > b;
    if (sign == AT_MOST) return a <= b;
    if (sign == AT_LEAST) return a >= b;
    if (sign == IS) return a == b;
    if (sign == IS_NOT) return a != b;
    if (sign == '&') return a & b;
    if (sign == '^') return a ^ b;
    return a | b;
}

// sum_order: the order for each sign, for numbers that are only known when the program runs.
void sum_order(u64 sign)                                   // rax = rax (sign) rcx
{
    if (sign == '+') order((u8 *)"4801c8");
    if (sign == '-') order((u8 *)"4829c8");
    if (sign == '*') order((u8 *)"480fafc1");
    if (sign == '/') order((u8 *)"31d248f7f1");
    if (sign == '%') order((u8 *)"31d248f7f14889d0");
    if (sign == '&') order((u8 *)"4821c8");
    if (sign == '|') order((u8 *)"4809c8");
    if (sign == '^') order((u8 *)"4831c8");
    if (sign == SHIFT_UP) order((u8 *)"48d3e0");
    if (sign == SHIFT_DOWN) order((u8 *)"48d3e8");
    u64 compare = 0;
    if (sign == IS) compare = 0x94;
    if (sign == IS_NOT) compare = 0x95;
    if (sign == '<') compare = 0x92;
    if (sign == AT_LEAST) compare = 0x93;
    if (sign == AT_MOST) compare = 0x96;
    if (sign == '>') compare = 0x97;
    if (compare) { order((u8 *)"4839c80f"); order_byte(compare); order((u8 *)"c00fb6c0"); }      // 1 if it's so, 0 if not
}

// between: this number, but not further from 0 than "most".
void between(u64 weakest)
{
    front();
    while (strength() >= weakest && strength() && !mistake) {
        u64 sign = word; u64 s = strength(); if (!kind_of) { wrong((u8 *)"this gives nothing back"); return; }
        next();
        if (sign == BOTH || sign == EITHER) {              // the second one is only looked at if the first hasn't decided it
            fetch(); order((u8 *)"4885c0"); if (sign == BOTH) order((u8 *)"0f84"); else order((u8 *)"0f85");
            u64 skip = orders_size; order_32(0); between(s + 1); if (!kind_of) { wrong((u8 *)"this gives nothing back"); return; }
            fetch(); order((u8 *)"4885c0"); put32((u64)orders_out + skip, orders_size - skip - 4);
            order((u8 *)"0f95c00fb6c0"); where = IN_RAX; kind_of = T_NUMBER; continue;
        }
        u64 w = where; u64 v = value; u64 t = kind_of; if (!waits(w)) { fetch(); order((u8 *)"50"); }
        between(s + 1); if (!kind_of) wrong((u8 *)"this gives nothing back");
        if (mistake) return;
        // A place plus a number moves by whole things: in a row of numbers, + 1 is 8 bytes further.
        u64 size = 1; u64 apart = 0; u64 result = T_NUMBER;
        if (t >= T_PLACE && s == 9) {
            size = size_of(t - T_PLACE);
            if (kind_of >= T_PLACE) {
                if (sign == '+' || kind_of != t) { wrong((u8 *)"two places can't be added"); return; } apart = size; size = 1;
            }
            else result = t;
        } else if (kind_of >= T_PLACE && s == 9) {
            if (sign == '-' || size_of(kind_of - T_PLACE) != 1) {
                wrong((u8 *)"put the place first, then the number");
                return;
            }
            result = kind_of;
        }
        else if ((t >= T_PLACE || kind_of >= T_PLACE) && s != 7 && s != 6) {
            wrong((u8 *)"this sum can't be done with a place"); return;
        }
        // Two bytes mixed with & | ^ are still a byte. So is anything & a byte.
        u64 left_small = t == T_BYTE || (w == NUMBER_ITSELF && v < 256);
        u64 right_small = kind_of == T_BYTE || (where == NUMBER_ITSELF && value < 256);
        if ((s >= 3 && s <= 5 && left_small && right_small) || (sign == '&' && (left_small || right_small))) result = T_BYTE;
        if (where == NUMBER_ITSELF) {
            value = value * size; size = 1;
            if (w == NUMBER_ITSELF) {
                // A plain number that was made a place, like (u64 *)4096, stays a place. Two places minus each other: how many
                // things lie between them (if the second one lies higher, that's a number below 0, so it's turned round before
                // and after dividing).
                value = work_out(sign, v, value); kind_of = T_NUMBER; if (result >= T_PLACE) kind_of = result;
                if (apart) { if (value >> 63) value = 0 - (0 - value) / apart; else value = value / apart; }
                continue;
            }
            if (s == 9 && !apart) {
                u64 v2 = v + value; if (sign == '-') v2 = v - value;
                if (can_move(w, v, v2)) { value = v2; where = w; kind_of = result; continue; }
            }
        }
        // Get the first into rax and the second into rcx.
        if (waits(w)) {
            if (waits(where)) fetch_into(1, where, value, kind_of); else { fetch(); order((u8 *)"4889c1"); }
            fetch_into(0, w, v, t);
        } else {
            if (waits(where)) fetch_into(1, where, value, kind_of); else { fetch(); order((u8 *)"4889c1"); }
            order((u8 *)"58");
        }
        if (size == 8) order((u8 *)"48c1e103");
        sum_order(sign); if (apart == 8) order((u8 *)"48c1f803");      // divided by 8, and below 0 it stays below 0
        where = IN_RAX; kind_of = result;
    }
}

// expression: a whole sum, or  something = a whole sum
void expression()
{
    between(1); if (word != '=' || mistake) return;
    u64 w = where; u64 v = value; u64 t = kind_of;
    if (w != NEAR && w != FAR && w != AT_RAX) { wrong((u8 *)"nothing can be put into this"); return; }
    if (w == AT_RAX) order((u8 *)"50");
    next(); expression(); if (mistake) return;
    if (!kind_of) { wrong((u8 *)"this gives nothing back"); return; }
    if ((t >= T_PLACE) != (kind_of >= T_PLACE) && !(where == NUMBER_ITSELF && value == 0)) {
        wrong((u8 *)"a number and a place are mixed up here"); return;
    }
    if (t == T_BYTE && kind_of != T_BYTE && !(where == NUMBER_ITSELF && value < 256)) {
        wrong((u8 *)"this may not fit in one byte: write (u8) before it"); return;
    }
    fetch();
    if (w == AT_RAX) { order((u8 *)"59"); if (t == T_BYTE) order((u8 *)"8801"); else order((u8 *)"488901"); }
    else if (t == T_BYTE) touch((u8 *)"88", 0, w, v); else touch((u8 *)"4889", 0, w, v);
    kind_of = t; where = IN_RAX;
}
