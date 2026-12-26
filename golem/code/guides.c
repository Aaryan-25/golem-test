// golem/code/guides.c: the guides, all in one text: is it whole, and is this script or program in it?
//
// The user's guide, the guide for changing Golem and the map come with every update, as one file: guides\guides.txt.
// builder/guides.py makes it. Needle shows it (needle/guide/), and Golem looks into it before an update is put in
// (carapace/updates/bring.c).
//   //#page NAME | TITLE      here begins a page; its text goes on until the next such line
//   //#for golem 73           the guides are true for this version, one line for each program
//   //#known NAME             this script is explained in them, one line for each
//   //#end 16 DIGITS          the last line: the fingerprint of everything before it
enum { GUIDES_TAIL = 24 };                                 // how long the last line is
// guides_file: where they lie.
u8 *guides_file() { return (u8 *)"guides\\guides.txt"; }
// guides_print: the fingerprint that stands in the last line. 0 = this isn't the end of such a file.
u64 guides_print(u8 *end)
{
    if (!starts(end, (u8 *)"//#end ")) return 0;
    u64 h = 0; for (u64 i = 7; i < 23; i++) {
        u8 c = lower(end[i]); if (!is_number(c) && !(c >= 'a' && c <= 'f')) return 0;
        h = h << 4 | hex_value(c);
    }
    return h;
}
// guides_whole: is this file whole? A piece that is missing changes the fingerprint.
u64 guides_whole(u8 *t, u64 n)
{
    if (!t || n < 100) return 0;
    u64 h = guides_print(t + n - GUIDES_TAIL); return h && h == fingerprint(t, n - GUIDES_TAIL);
}
// guides_line: the first line from p on that begins with "//#" and these words. Behind the last word the line, or a space, has to
// follow. 0 = there is none.
u8 *guides_line(u8 *p, u8 *what, u8 *name)
{
    u64 a = length(what); u64 b = length(name);
    while (p && *p) {
        if (p[0] == '/' && p[2] == '#' && starts(p + 3, what) && starts(p + 3 + a, name)) {
            u8 c = p[3 + a + b]; if (!c || c == '\n' || c == ' ') return p;
        }
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    return 0;
}
// guides_know: is this script explained in them?
u64 guides_know(u8 *t, u8 *script) { return guides_line(t, (u8 *)"known ", script) != 0; }
// guides_for: are they made for this version of this program?
u64 guides_for(u8 *t, u8 *who, u8 *version)
{
    u8 b[80]; b[0] = 0; add(b, who); add(b, (u8 *)" "); add(b, version); return guides_line(t, (u8 *)"for ", b) != 0;
}
// says_its_job: does a script begin with a note that says what it's for? It has to be longer than its own name.
u64 says_its_job(u8 *t, u8 *name)
{
    if (!starts(t, (u8 *)"//")) return 0;
    t = t + 2; while (*t == ' ') t++;
    if (starts(t, name)) t = t + length(name);
    u64 letters = 0; while (*t && *t != '\n') { if (lower(*t) >= 'a' && lower(*t) <= 'z') letters++; t++; }
    return letters > 3;
}
