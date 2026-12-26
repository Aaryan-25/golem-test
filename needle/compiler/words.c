// needle/compiler/words.c: the compiler, 1 and 2: words, and what they mean
// (It goes on in needle/compiler/orders.c, needle/compiler/sums.c, needle/compiler/lines.c, needle/compiler/outer.c, needle/compiler/build.c.)
//
// Build: turn the scripts into a new Golem
//
// Type "build", and this turns the scripts into a new Golem that the PC can start. No other computer is needed.
//
// HOW IT WORKS, in one walk through the text, from top to bottom:
//   1. WORDS     the text is cut into words: names, numbers, texts in quotes, and signs like + or (
//   2. MEANING   what each name stands for is looked up: a number, a place in memory, a function
//   3. ORDERS    for each piece of a line, the processor's own orders are written down straight away, as bytes
//   4. FILLING   jumps to places further down aren't known yet: a gap is left, and filled in when the place is reached
//   5. THE FILE  the orders and the data are packed the way the PC's firmware wants a program (called PE)
//
// HOW THE NEW PROGRAM WORKS INSIDE
//   The processor has a few very fast boxes. Every little sum ends up in the box called rax; rcx is the helper. Things
//   waiting for later are put on a pile (the stack): "push" puts one on top, "pop" takes it off. A function's own
//   variables also live on the pile, at a fixed distance from a mark (rbp).
//   The orders are written here the way the processor's handbook gives them: pairs of letters, each pair one byte.
//
// If something is wrong, it says which line and what, and nothing on the pendrive is changed.

// ---- What went wrong --------------------------------------------------------------------------------------------------------
u8 *mistake; u64 mistake_line; u8 mistake_word[64];        // 0 = all is well so far

// ---- 1. Words -----------------------------------------------------------------------------------------------------------------
u8 *src, *src_end; u64 line_now;                           // where we are in the text
enum { W_END = 0, W_NAME = 1, W_NUMBER = 2, W_TEXT = 3 };  // a sign is its own letters: '+' or, for two, '&' + '&' * 256
u64 word; u8 *word_at; u64 word_length; u64 word_number;   // the word we are looking at
u64 word_line;
u8 *stock; u64 stock_size;                                   // everything the new program starts with: tables and texts
enum { COMPILE_ROOM = 2097152 };

// is_letter: can this be in a name?   is_digit: is it 0 to 9?
u64 is_letter(u64 c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
// is_digit: is this letter a digit?
u64 is_digit(u64 c) { return c >= '0' && c <= '9'; }
// wrong: remember what is wrong, on which line, and at which word.
void wrong(u8 *what)                                       // only the first mistake counts; after it, every word is "the end"
{
    if (!mistake) {
        mistake = what; mistake_line = word_line; u64 n = word_length; if (n > 60) n = 60; copy(mistake_word, word_at, n);
        mistake_word[n] = 0;
    }
    word = W_END; src = src_end;
}

// letter_in_quotes: one letter of a text, where \n and the like are one letter
u64 letter_in_quotes()
{
    u64 c = src[0]; src++; if (c != '\\') return c;
    c = src[0]; src++;
    if (c == 'n') return 10;
    if (c == 'r') return 13;
    if (c == 't') return 9;
    if (c == 'b') return 8;
    if (c == '0') return 0;
    if (c == 'x') { c = 0; for (u64 i = 0; i < 2; i++) { c = c * 16 + hex_value(lower(src[0])); src++; } return c; }
    return c;
}
// next: go to the next word
void next()
{
    while (src < src_end) {                                // skip empty space and notes
        if (*src == '\n') { line_now++; src++; }
        else if (*src == ' ' || *src == 13 || *src == 9) src++;
        else if (src[0] == '/' && src[1] == '/') { while (src < src_end && *src != '\n') src++; }
        else break;
    }
    word_at = src; word_line = line_now; word = W_END; word_length = 0; if (src >= src_end) return;
    u64 c = *src;
    if (is_letter(c)) { while (is_letter(*src) || is_digit(*src)) src++; word = W_NAME; }
    else if (is_digit(c)) {
        word_number = 0; word = W_NUMBER;
        if (c == '0' && src[1] == 'x') {
            src = src + 2;
            while (is_digit(*src) || (lower(*src) >= 'a' && lower(*src) <= 'f')) {
                word_number = word_number * 16 + hex_value(lower(*src)); src++;
            }
        }
        // (In ordinary C a number that begins with 0 counts to 8 only: 010 is 8 there. Here it would be 10. So it isn't taken at
        // all.)
        else if (c == '0' && is_digit(src[1])) { word_length = 2; wrong((u8 *)"a number can't begin with 0"); return; }
        else while (is_digit(*src)) { word_number = word_number * 10 + *src - '0'; src++; }
        if (is_letter(*src)) { word_length = src - word_at + 1; wrong((u8 *)"this number has a letter in it"); return; }
    }
    else if (c == '\'') {
        src++; word_number = letter_in_quotes(); word = W_NUMBER;
        if (*src != '\'') { word_length = 2; wrong((u8 *)"the closing ' is missing"); return; } src++;
    }
    else if (c == '"') {                                   // the text goes into the data; word_number says where
        src++; word = W_TEXT; word_number = stock_size;
        while (src < src_end && *src != '"' && *src != '\n') { stock[stock_size] = (u8)letter_in_quotes(); stock_size++; }
        if (*src != '"') { word_length = 1; wrong((u8 *)"the closing \" is missing"); return; }
        src++; stock[stock_size] = 0; stock_size++;
    }
    else {
        word = c; src++; u64 d = *src;
        // Signs of two letters: == != <= >= && || << >> ++ --
        if ((d == '=' && (c == '=' || c == '!' || c == '<' || c == '>'))
            || (d == c && (c == '&' || c == '|' || c == '<' || c == '>' || c == '+' || c == '-'))) {
            word = c + d * 256; src++;
        }
    }
    word_length = src - word_at;
}
enum { IS = 15677, IS_NOT = 15649, AT_MOST = 15676, AT_LEAST = 15678, BOTH = 9766, EITHER = 31868, SHIFT_UP = 15420,
    SHIFT_DOWN = 15934, ONE_MORE = 11051, ONE_LESS = 11565 };

// word_is: is the word we are looking at this one?   expect: it must be this sign; go past it, or say what is wrong.
u64 word_is(u8 *t) { u64 n = length(t); return word == W_NAME && word_length == n && same_bytes(word_at, t, n); }
// expect: this sign has to stand here: step over it, or say what's wrong.
void expect(u64 sign, u8 *what) { if (word == sign) next(); else wrong(what); }

// ---- 2. Meaning
// Everything with a name: six numbers each, behind each other.
//   0 where its name is in the text   1 how long the name is   2 what it is   3 its type
//   4 its number: the value, or its place (in the data, on the pile, or in the orders)   5 function: how many things it takes
u64 *names; u64 names_count, names_shared;                 // names_shared: how many of them everybody can see
enum { NAME_ROOM = 6000 };
// far = shared, near = a function's own; row = many behind each other
enum { N_NUMBER = 1, N_FAR = 2, N_FAR_ROW = 3, N_NEAR = 4, N_NEAR_ROW = 5, N_FUNCTION = 6, N_TYPE = 7 };
// Types: 0 nothing, 1 one byte (u8), 2 a number (u64), 3 a firmware function. "A place where there is ..." adds 16.
enum { T_NOTHING = 0, T_BYTE = 1, T_NUMBER = 2, T_FIRMWARE = 3, T_PLACE = 16 };

// find_name: look up the word just read. The newest first, so a function's own names win. 0 = nobody knows it.
u64 *find_name()
{
    for (u64 i = names_count; i > 0;) {
        i--; u64 *n = names + i * 6; if (n[1] == word_length && same_bytes((u8 *)n[0], word_at, word_length)) return n;
    }
    return 0;
}

// new_name: put a name on the list, with everything about it.
u64 *new_name(u8 *t, u64 n, u64 what, u64 type, u64 number)
{
    if (names_count >= NAME_ROOM) { wrong((u8 *)"too many names"); return names; }
    u64 *x = names + names_count * 6; names_count++;
    x[0] = (u64)t; x[1] = n; x[2] = what; x[3] = type; x[4] = number; x[5] = 0; return x;
}

// type_word: if the word is a type (u64, u8, void ...), go past it and past any * after it. "type" gets it.
u64 type;
// type_here: is the word a type?   type_word: if so, go past it and past any * behind it, and leave in "type" which one.
u64 type_here()
{
    if (word_is((u8 *)"u64") || word_is((u8 *)"u8") || word_is((u8 *)"void")) return 1;
    if (word != W_NAME) return 0;
    u64 *n = find_name(); return n && n[2] == N_TYPE;
}
// type_word: read a type at the start of something: u64, u8, void or firmware_function, and a * for every "place of". 0 = no type
// stands here.
u64 type_word()
{
    if (!type_here()) return 0;
    if (word_is((u8 *)"u64")) type = T_NUMBER;
    else if (word_is((u8 *)"u8")) type = T_BYTE;
    else if (word_is((u8 *)"void")) type = T_NOTHING;
    else type = T_FIRMWARE;
    next(); while (word == '*') { type = type + T_PLACE; next(); }
    return 1;
}
