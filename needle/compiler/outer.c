// needle/compiler/outer.c: the compiler, 4 and 5: functions, shared variables, and the finished file
// (It belongs to needle/compiler/words.c, which says what all of it is about.)

// ---- The outermost things: enum, typedef, shared variables, functions
//
// function_: one function: its name was just read, now what it
// is given, and its inside.
void function_(u8 *t, u64 n, u64 back)
{
    // "t" is its name. Was it announced before (further up, with ; behind it)? Then that one is filled in.
    u8 *old_at = word_at; u64 old_length = word_length; word_at = t; word_length = n; u64 *f = find_name(); word_at = old_at;
    word_length = old_length;
    u64 known = f != 0; if (!f) f = new_name(t, n, N_FUNCTION, back, 0xffffffffffffffff);
    names_shared = names_count; next(); u64 count = 0; room_used = 0;
    while (word && word != ')') {
        if (!type_word()) { wrong((u8 *)"a type (u64, u8 *) is missing"); return; }
        if (word != W_NAME) { wrong((u8 *)"a name is missing"); return; }
        new_name(word_at, word_length, N_NEAR, type, count); count++; next();
        if (word == ',') next(); else if (word != ')') wrong((u8 *)"a , or ) is missing");
    }
    next(); if (mistake) return;
    if (known && (f[2] != N_FUNCTION || f[5] != count || f[3] != back)) {
        word_at = t; word_length = n; wrong((u8 *)"this name was used before for something else"); return;
    }
    f[5] = count;
    if (word == ';') { next(); names_count = names_shared; return; }           // only announced
    if (f[4] != 0xffffffffffffffff) { word_at = t; word_length = n; wrong((u8 *)"this function is there twice"); return; }
    if (word != '{') { wrong((u8 *)"a { is missing"); return; }
    // What it's given lies on the pile above the mark, the last one closest.
    for (u64 i = 0; i < count; i++) { u64 *x = names + (names_shared + i) * 6; x[4] = 16 + (count - 1 - i) * 8; }
    f[4] = orders_size; things = count; gives = back; in_loop = 0; loop_out = 0; loop_again = 0;
    order((u8 *)"554889e54881ec"); u64 hole = orders_size; order_32(0);        // set the mark, make room
    statement(); go_back();
    put32((u64)orders_out + hole, room_used); names_count = names_shared;
}

// shared variables that start as 0 come after the data; they take no space in the file
u64 far_size;
// outermost: what can stand outside of any function. It is called again and again until the text is finished.
void outermost()
{
    if (word_is((u8 *)"enum")) {
        next(); expect('{', (u8 *)"a { is missing");
        while (word == W_NAME) {
            u8 *t = word_at; u64 n = word_length;
            if (find_name()) wrong((u8 *)"this name is there twice");
            next(); expect('=', (u8 *)"a = is missing"); expression();
            if (where != NUMBER_ITSELF) wrong((u8 *)"this must be a plain number");
            if (mistake) return;
            new_name(t, n, N_NUMBER, T_NUMBER, value); if (word == ',') next();
        }
        expect('}', (u8 *)"a } is missing"); expect(';', (u8 *)"a ; is missing"); return;
    }
    // u64 and u8 are known already. The other kind:  typedef u64 (*NAME)(...);
    if (word_is((u8 *)"typedef")) {
        u8 *t = 0; u64 n = 0;
        while (word && word != ';') {
            u64 star = word == '*'; next(); if (star && word == W_NAME && !t) { t = word_at; n = word_length; }
        }
        if (t) new_name(t, n, N_TYPE, T_FIRMWARE, 0);
        expect(';', (u8 *)"a ; is missing"); return;
    }
    if (!type_word()) { wrong((u8 *)"this can't stand here (is there a } too many above?)"); return; }
    u64 first = type; u64 bare = first; while (bare >= T_PLACE) bare = bare - T_PLACE;
    while (!mistake) {
        if (word != W_NAME) { wrong((u8 *)"a name is missing"); return; }
        u8 *t = word_at; u64 n = word_length; u64 *twice = find_name(); next();
        if (word == '(') { function_(t, n, first); return; }
        if (twice) { word_at = t; word_length = n; wrong((u8 *)"this name is there twice"); return; }
        u64 count = 1; u64 what = N_FAR;
        if (word == '[') {
            next(); expression(); if (where != NUMBER_ITSELF || !value) wrong((u8 *)"the size must be a plain number");
            count = value; what = N_FAR_ROW; expect(']', (u8 *)"a ] is missing");
        }
        u64 size = size_of(first);
        if (word == '=') {                                 // it starts with something: that goes into the data
            next(); while (stock_size & 7) stock_size++;
            new_name(t, n, what, first, stock_size); u8 *to = stock + stock_size; stock_size = stock_size + count * size;
            u64 i = 0;
            if (stock_size > COMPILE_ROOM - 70000) { wrong((u8 *)"the program is too big"); return; }
            u64 row_ = word == '{'; if (row_) next();
            while (word && word != '}' && !mistake) {
                expression(); if (where != NUMBER_ITSELF) { wrong((u8 *)"this must be a plain number"); return; }
                if (i >= count) { wrong((u8 *)"more numbers than there is room for"); return; }
                if (size == 1 && value > 255) { wrong((u8 *)"this doesn't fit in one byte"); return; }
                if (size == 1) to[i] = (u8)value; else put64((u64)to + i * 8, value);
                i++; if (!row_) break;
                if (word == ',') next(); else if (word != '}') wrong((u8 *)"a , or } is missing");
            }
            if (row_) expect('}', (u8 *)"a } is missing");
        } else { new_name(t, n, what, first, far_size + COMPILE_ROOM); far_size = far_size + (count * size + 7) / 8 * 8; }
        if (word != ',') break;
        next(); first = bare; while (word == '*') { first = first + T_PLACE; next(); }
    }
    expect(';', (u8 *)"a ; is missing");
}

// ---- 4 and 5. Filling the gaps, and the file
//
// round_up: up to the next whole
// step. The PC wants the parts of a program to start at round places.
u64 round_up(u64 n, u64 to) { return (n + to - 1) / to * to; }
// section: one line of the list in the file that says which part of it goes where in memory, and what may be done with it there.
void section(u8 *at_, u8 *name, u64 size, u64 place_, u64 in_file, u64 file_at, u64 may)
{
    copy(at_, name, length(name)); u64 p = (u64)at_; put32(p + 8, size); put32(p + 12, place_); put32(p + 16, in_file);
    put32(p + 20, file_at); put32(p + 36, may);
}

// compile: the text in, the finished program out (its size in program_size). 0 = there's a mistake.
u64 program_size;
// from here on come extensions, which aren't part of this program (see needle.c)
// own_mark: the line at which the compiler stops: behind it come the extensions, and they aren't part of the program.
u8 *own_mark() { return (u8 *)"//#script needle/own/"; }
// compile: a whole text to a whole program. Line by line it makes orders at once, with no second reading; jumps and calls to
// places that come later are filled in at the end. Then the head that the firmware wants is put in front. 0 = there's a mistake,
// and "mistake" says which, on what line.
u8 *compile(u8 *t, u64 n)
{
    for (u64 i = 0; i + 30 < n; i++) if (t[i] == '/' && (i == 0 || t[i - 1] == '\n') && starts(t + i, own_mark())) {
        n = i; break;
    }
    mistake = 0; names_count = 0; orders_size = 0; stock_size = 0; gaps_count = 0; far_size = 0; line_now = 1; src = t;
    src_end = t + n; u8 *p = 0;
    names = (u64 *)take(NAME_ROOM * 48); gaps = (u64 *)take(GAP_ROOM * 16); orders_out = take(COMPILE_ROOM);
    stock = take(COMPILE_ROOM);
    if (names && gaps && orders_out && stock) {
        // The very first orders: the firmware starts us with two things in boxes. Put them on the pile, and call efi_main.
        order((u8 *)"41545152e8"); u64 start = orders_size; order_32(0); order((u8 *)"415cc3");
        next(); while (word && !mistake) outermost();
        // Is everything that was announced really there?
        u64 main_ = 0;
        for (u64 i = 0; i < names_count && !mistake; i++) {
            u64 *x = names + i * 6; if (x[2] != N_FUNCTION) continue;
            word_at = (u8 *)x[0]; word_length = x[1];
            if (x[4] == 0xffffffffffffffff) wrong((u8 *)"this function was announced, but it isn't there");
            word = W_NAME; if (word_is((u8 *)"efi_main") && x[5] == 2) main_ = x[4];
        }
        if (!main_ && !mistake) { word_length = 0; wrong((u8 *)"there's no efi_main, where everything starts"); }
        if (!mistake) {
            // In memory: the orders at 4096, then the data, then the shared variables that start as 0.
            u64 data_at = 4096 + round_up(orders_size, 4096); u64 zero_at = data_at + round_up(stock_size, 16);
            u64 end = round_up(zero_at + far_size, 4096);
            put32((u64)orders_out + start, main_ - start - 4);
            for (u64 i = 0; i < gaps_count; i++) {
                u64 hole = gaps[i * 2]; u64 what = gaps[i * 2 + 1] >> 1; u64 to = 0;
                if (gaps[i * 2 + 1] & 1) to = 4096 + names[what * 6 + 4];
                else if (what >= COMPILE_ROOM) to = zero_at + what - COMPILE_ROOM; else to = data_at + what;
                put32((u64)orders_out + hole, to - (4096 + hole + 4));         // how far from here
            }
            // The file: a page about it, the orders, the data, and a last small part some firmwares insist on.
            u64 a = round_up(orders_size, 512); u64 b = round_up(stock_size, 512); program_size = 1024 + a + b + 512;
            p = take(program_size + 8);
            if (p) {
                // "MZ", and where it really starts
                u64 h = (u64)p; put16(h, 0x5a4d); put32(h + 60, 64); h = h + 64;
                // "PE", for this kind of processor, 3 parts
                put32(h, 0x4550); put16(h + 4, 0x8664); put16(h + 6, 3); put16(h + 20, 240); put16(h + 22, 0x22);
                h = h + 24; put16(h, 0x20b); put32(h + 4, a); put32(h + 8, b + 512); put32(h + 16, 4096); put32(h + 20, 4096);
                // 10 = started by the firmware
                put32(h + 32, 4096); put32(h + 36, 512); put16(h + 40, 6); put16(h + 48, 6); put32(h + 56, end + 4096);
                put32(h + 60, 1024); put16(h + 68, 10);
                put64(h + 72, 1048576); put64(h + 80, 4096); put64(h + 88, 1048576); put64(h + 96, 4096); put32(h + 108, 16);
                put32(h + 152, end); put32(h + 156, 12);
                u8 *s = p + 328; section(s, (u8 *)".text", orders_size, 4096, a, 1024, 0x60000020);
                section(s + 40, (u8 *)".data", zero_at + far_size - data_at, data_at, b, 1024 + a, 0xc0000040);
                section(s + 80, (u8 *)".reloc", 12, end, 512, 1024 + a + b, 0x42000040);
                copy(p + 1024, orders_out, orders_size); copy(p + 1024 + a, stock, stock_size);
                put32((u64)p + 1024 + a + b + 4, 12);
            }
        }
    }
    if (!p && !mistake) { mistake = (u8 *)"not enough memory"; mistake_line = 0; mistake_word[0] = 0; }
    give((u8 *)names); give((u8 *)gaps); give(orders_out); give(stock);
    return p;
}
