// colours: makes code easier to read, only with bright, normal and dim letters
// touches: look
// setting: words = bright [bright|normal]  The language's own words: if, while, return ...
// setting: notes = normal [normal|dim|bright]  Notes: what stands behind // or #
// setting: texts = normal [normal|bright|dim]  Texts between quotes
// setting: where = code [code|all]  Only in code (by the end of the file's name), or in every text
// info: It knows C, JavaScript, Python, Nix, Lua and shell scripts by the end of the file's name.

// kind_of_file: what kind of code is this file? 0 = none, 1 = notes start with //, 2 = with #, 3 = with --
u64 kind_of_file()
{
    u8 *t = file_name(); u64 n = length(t); u64 dot = n; for (u64 i = 0; i < n; i++) if (t[i] == '.') dot = i;
    u8 e[8]; put_short(e, t + dot, 6); for (u64 i = 0; e[i]; i++) e[i] = lower(e[i]);
    if (same(e, (u8 *)".c") || same(e, (u8 *)".h") || same(e, (u8 *)".js") || same(e, (u8 *)".cpp")
        || same(e, (u8 *)".rs")) return 1;
    if (same(e, (u8 *)".py") || same(e, (u8 *)".sh") || same(e, (u8 *)".nix") || same(e, (u8 *)".yml")
        || same(e, (u8 *)".conf")) return 2;
    if (same(e, (u8 *)".lua")) return 3;
    if (setting_is((u8 *)"where", (u8 *)"all")) return 1;
    return 0;
}
// how: bright, dim or plain, as you set it. (There are no real colours: Golem is black and white.)
u64 how(u8 *name)
{
    u8 *s = setting(name); if (same(s, (u8 *)"bright")) return BOLD; if (same(s, (u8 *)"dim")) return DIM; return PLAIN;
}
// in_word: can this letter be part of a name?
u64 in_word(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_'; }
// own_word: is it one of the language's own words? They all stand in one text, with spaces around them.
u64 own_word(u8 *w, u64 n)
{
    u8 *t = (u8 *)" if else while for return break continue enum typedef void u64 u8 int char struct static const unsigned def class import from in not and or None True False with as try except elif pass lambda var let function new null true false then fi do done case esac local end nil inherit rec include switch default ";
    for (u64 i = 0; t[i]; i++) if (t[i] == ' ' && same_bytes(t + i + 1, w, n) && t[i + 1 + n] == ' ') return 1;
    return 0;
}

// touch: for each line that is drawn: go through it, and give words, notes and texts in quotes their look.
void touch(u64 when, u64 what)
{
    u64 kind = kind_of_file(); if (!kind) return;
    u64 e = line_end(what); u64 p = what; u64 a = how((u8 *)"words"); u64 b = how((u8 *)"notes"); u64 c = how((u8 *)"texts");
    while (p < e && p - what < 1000) {
        u64 l = text[p];
        if ((kind == 1 && l == '/' && p + 1 < e && text[p + 1] == '/') || (kind == 2 && l == '#')
            || (kind == 3 && l == '-' && p + 1 < e && text[p + 1] == '-')) {
            while (p < e) { paint(p - what, b); p++; } return;
        }
        // a text: up to the same quote again. A \ in it hides the letter behind it
        if (l == '"' || l == '\'') {
            u64 q = p; p++; while (p < e && text[p] != l) { if (text[p] == '\\') p++; p++; }
            if (p < e) p++; else p = e;
            while (q < p) { paint(q - what, c); q++; }
            continue;
        }
        if (in_word(l)) {
            u64 q = p; while (p < e && in_word(text[p])) p++;
            if (p - q < 12 && own_word(text + q, p - q)) while (q < p) { paint(q - what, a); q++; } continue;
        }
        p++;
    }
}
