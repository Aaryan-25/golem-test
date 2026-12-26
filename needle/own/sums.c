// sums: works out a sum in the text
// touches: text
// key: work = F1  Work out the sum on this line, and write the answer behind it
// setting: places = 2 [0..4]  How many digits behind the point
// info: Write 12*(3+4.5) and press the key: it becomes 12*(3+4.5) = 90. Pressing it again works it out anew.
// info: It takes the last piece of the line that can be a sum: numbers, + - * / and ( ). sums 3*7 works on the command screen too.

// Numbers are kept as ten-thousandths, so 4.5 is 45000. "minus" numbers are the far end of the u64 numbers: 0 - 1 is the biggest
// one.
u8 *p; u64 bad;                                            // where we are in the sum; 1 = it isn't right
// minus: is this number below zero?
u64 minus(u64 a) { return a >> 63; }
// size_of: how big a number is, whether below 0 or not.
u64 size_of(u64 a) { if (minus(a)) return 0 - a; return a; }
// not_too_big: every number on the way stays below this one (a hundred million million). So two of them can always be added, and
// a minus stays a minus.
u64 BIGGEST = 1000000000000000000;
u64 not_too_big(u64 a) { if (size_of(a) > BIGGEST) { bad = 2; return 0; } return a; }
// times: multiply two numbers that have four places behind the point. The whole and the broken part are done apart, or it would
// run over.
u64 times(u64 a, u64 b)
{
    // In three pieces, because a * b at once would be too big: what's before the point in a, times b; and what's behind it, times
    // both parts of b.
    u64 m = minus(a) != minus(b); a = size_of(a); b = size_of(b); u64 w = a / 10000; u64 f = a % 10000;
    if (w && b > BIGGEST / w) { bad = 2; return 0; }
    a = w * b + f * (b / 10000) + f * (b % 10000) / 10000;
    if (m) return 0 - a;
    return a;
}
// divided: divide, digit by digit, to four places behind the point.
u64 divided(u64 a, u64 b)
{
    if (bad) return 0;
    if (!b) { bad = 3; return 0; }
    // As on paper: how often does it fit, and then four digits more, each one out of what is left.
    u64 m = minus(a) != minus(b); a = size_of(a); b = size_of(b); u64 v = a / b; u64 left = a % b;
    for (u64 i = 0; i < 4; i++) { if (v > BIGGEST / 10) { bad = 2; return 0; } v = v * 10 + left * 10 / b; left = left * 10 % b; }
    if (m) return 0 - v;
    return v;
}
// spaces: step over spaces.
void spaces() { while (*p == ' ') p++; }
u64 whole_sum();
// smallest: read the smallest piece: a number, something in ( ), or either with a - in front.
u64 smallest()                                             // a number, a sum in ( ), or - in front of one of them
{
    spaces(); if (*p == '-') { p++; return 0 - smallest(); }
    // (what went wrong first is what counts)
    if (*p == '(') { p++; u64 v = whole_sum(); spaces(); if (*p == ')') p++; else if (!bad) bad = 1; return v; }
    if (!is_number(*p) && *p != '.') { if (!bad) bad = 1; return 0; }
    u64 v = 0; while (is_number(*p)) { v = v * 10 + *p - '0'; p++; if (v > 100000000000000) { bad = 2; return 0; } }
    v = v * 10000;
    if (*p == '.') { p++; u64 part = 1000; while (is_number(*p)) { v = v + (*p - '0') * part; part = part / 10; p++; } }
    return v;
}
// product: * and / come before + and -: so this is asked for each piece of a sum.
u64 product()
{
    u64 v = smallest();
    while (!bad) {
        spaces();
        if (*p == '*') {
            p++; v = not_too_big(times(v, smallest()));
        } else if (*p == '/') {
            p++; v = not_too_big(divided(v, smallest()));
        } else break;
    }
    return v;
}
// whole_sum: pieces, put together with + and -.
u64 whole_sum()
{
    u64 v = product();
    while (!bad) {
        spaces();
        if (*p == '+') {
            p++; v = not_too_big(v + product());
        } else if (*p == '-') {
            p++; v = not_too_big(v - product());
        } else break;
    }
    return v;
}

// say_it: the answer as text, with only as many digits behind the point as needed.
void say_it(u8 *to, u64 v)
{
    if (minus(v)) { add(to, (u8 *)"-"); v = 0 - v; }
    u64 places = setting_number((u8 *)"places"); u64 cut = 1; for (u64 i = places; i < 4; i++) cut = cut * 10;
    v = (v + cut / 2) / cut * cut; add_number(to, v / 10000, 0); u64 rest = v % 10000; if (!rest) return;
    add(to, (u8 *)"."); add_number(to, rest, 4); u64 n = length(to); while (to[n - 1] == '0') { n--; to[n] = 0; }
}
// in_sum: can this letter be part of a sum?
u64 in_sum(u64 c)
{
    return is_number(c) || c == '.' || c == '+' || c == '-' || c == '*' || c == '/' || c == '(' || c == ')' || c == ' ';
}
// why: what's wrong with it, in words.
u8 *why()
{
    if (bad == 2) return (u8 *)"the numbers are too big"; if (bad == 3) return (u8 *)"dividing by 0 can't be done";
    return (u8 *)"there's no sum here that I understand";
}

// extension: as a command: sums 3*4.
void extension(u8 *words)
{
    bad = 0; p = words; u64 v = whole_sum(); if (*p || bad) { if (!bad) bad = 1; show_line(why()); return; } u8 t[60]; t[0] = 0;
    say_it(t, v); show_line(t);
}
// touch: in a text: works out the sum in this line, and writes the answer behind =.
void touch(u64 when, u64 what)
{
    if (when != WHEN_ACTION || !what) return;
    u64 a = line_start(at); u64 e = line_end(at); u64 z = e;
    for (u64 i = a; i < e; i++) if (text[i] == '=') { z = i; break; }                   // an old answer: work it out again
    while (z > a && text[z - 1] == ' ') z--;
    u64 s = z; while (s > a && in_sum(text[s - 1])) s--;
    while (s < z && (text[s] == ' ' || text[s] == ')' || text[s] == '*' || text[s] == '/')) s++;
    if (z - s > 300 || s == z) { bad = 1; tell(why()); return; }
    u8 t[400]; copy(t, text + s, z - s); t[z - s] = 0; bad = 0; p = t; u64 v = whole_sum();
    if (*p || bad) { if (!bad) bad = 1; tell(why()); return; }
    u8 r[80]; r[0] = 0; add(r, (u8 *)" = "); say_it(r, v); if (change_text(z, e - z, r, length(r))) at = z + length(r);
}
