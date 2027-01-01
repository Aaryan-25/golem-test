// lantern/eye/strings.c: the page EYE: which script uses which
// (It goes on in lantern/eye/look.c.)
//
// Where is my eye: every script of the system, and the strings between them
//
// At the left: all scripts. At the right: an eye made of sand, with the scripts as points around it. It looks at the one you're
// on, and strings run from there, through the pupil, to every script that it uses, and that uses it. Beads run along them: away
// from it to what it uses, and towards it from what uses it. So before you change a script, you see what hangs on it. Enter opens
// it in the editor.
//
// This page is the face. The program Eye (eye.c) goes deeper: what happens live, every name, and whose file is whose. Tab opens
// it.
//
// HOW IT KNOWS: it reads the code itself. Round 1: which functions does each script make? (A line that begins with a letter, and
// has a name with a "(" behind it.) Round 2: which names with a "(" behind them stand in each script, and who made those?

enum { EYES = 192, EYE_NAME = 40, TIES = 4096, EYE_LID = 202, EYE_IRIS = 203 };
u8 *eye_names; u8 *eye_ties; u64 eye_count;                // the names; ties[a * EYES + b]: how often a uses something of b
u64 *made_hash; u8 *made_by;                               // round 1: a number for each function's name, and which script made it
u64 eye_on, eye_top;                                       // the script you're on, and the first one on the screen
u64 eye_clock;  // its clock. (How open it is, 256 = open, and where it looks, in 16ths of a dot, stand in lantern/look/sand.c)
// eye_name: the name of script i.
u8 *eye_name(u64 i) { return eye_names + i * EYE_NAME; }
// is_word: can this letter be part of a name in the code?
u64 is_word(u64 c) { return (lower(c) >= 'a' && lower(c) <= 'z') || is_number(c) || c == '_'; }
// eye_add: a script for the list, once.
void eye_add(u8 *name)
{
    if (eye_count >= EYES || length(name) >= EYE_NAME) return;
    for (u64 i = 0; i < eye_count; i++) if (same(eye_name(i), name)) return;
    copy(eye_name(eye_count), name, length(name) + 1); eye_count++;
}
// folder_same: are two scripts in the same folder?
u64 folder_same(u64 a, u64 b)
{
    u8 *p = eye_name(a); u8 *q = eye_name(b);
    while (*p && *p == *q) {
        if (*p == '/') return 1;
        p++; q++;
    }
    return 0;
}
// maker: who made this function, seen from script "from"? First its own folder, then Golem's (all programs have those), then
// Carapace's. 255 = nobody.
u64 maker(u64 hash, u64 from)
{
    u64 best = 255; u64 score = 0;
    for (u64 k = hash % TIES; made_hash[k]; k = (k + 1) % TIES) {
        if (made_hash[k] != hash) continue;
        u64 w = made_by[k]; if (w == from) return from;
        u64 s = 0;
        if (folder_same(w, from)) s = 3; else if (starts(eye_name(w), (u8 *)"golem/")) s = 2;
        else if (starts(eye_name(w), (u8 *)"carapace/") && starts(eye_name(from), (u8 *)"golem/")) s = 1;
        if (s > score) { score = s; best = w; }
    }
    return best;
}
// eye_read: go through one script. Round 0: note the functions it makes. Round 1: note what it uses.
void eye_read(u64 me_, u8 *t, u64 round)
{
    // heading: we are in a line that begins with a letter, and its first "(" isn't there yet
    u64 start = 1; u64 i = 0; u64 heading = 0;
    while (t[i]) {
        u64 c = t[i];
        // A new line. Only at its beginning can a function begin.
        if (c == '\n') { start = 1; heading = 0; i++; continue; }
        if (start) { start = 0; heading = is_word(c) && !starts(t + i, (u8 *)"typedef"); }
        // Notes and texts in quotes are stepped over: what stands there is no code.
        if (c == '/' && t[i + 1] == '/') { while (t[i] && t[i] != '\n') i++; continue; }
        if (c == '"' || c == 39) {
            i++;
            while (t[i] && t[i] != c && t[i] != '\n') {
                if (t[i] == '\\') i++;
                i++;
            }
            if (t[i] == c) i++;
            continue;
        }
        // A word is made into a number, which can be found faster. A ( behind it means: a function.
        if (!is_word(c)) { if (c == ';' || c == '=') heading = 0; i++; continue; }
        u64 h = 0xcbf29ce484222325; while (is_word(t[i])) { h = (h ^ t[i]) * 0x100000001b3; i++; }
        if (t[i] != '(') continue;
        // First round: who makes which function?
        if (round == 0 && heading) {
            u64 z = i; while (t[z] && t[z] != ')' && t[z] != '\n') z++;
            if (t[z] == ')' && t[z + 1] != ';') {
                u64 k = h % TIES;
                while (made_hash[k]) k = (k + 1) % TIES;
                made_hash[k] = h; made_by[k] = (u8)me_;
            }
        }
        heading = 0;
        // Second round: who uses one that somebody else makes? That's a tie between two scripts.
        if (round == 1) {
            u64 w = maker(h, me_);
            if (w != 255 && w != me_) {
                u8 *n = eye_ties + me_ * EYES + w;
                if (*n < 255) *n = (u8)(*n + 1);
            }
        }
    }
}
// eye_room: the list and the strings lie behind the sand in the memory that stays, so they are read only when you open the eye.
enum { ROOM_EYES = 240, EYE_AT = 5600000 };
void eye_room()
{
    eye_names = (u8 *)(room + EYE_AT); eye_ties = eye_names + EYES * EYE_NAME;
    eye_count = get64(room + ROOM_EYES);
}
// eye_look: read all scripts of the pendrive. 0 = not enough memory.
u64 eye_look()
{
    eye_room();
    made_hash = (u64 *)take(TIES * 8); made_by = take(TIES); u8 **text_ = (u8 **)take(EYES * 8);
    if (!made_hash || !made_by || !text_) return 0;
    eye_count = 0; fill(eye_names, 0, EYES * EYE_NAME); fill(eye_ties, 0, EYES * EYES);
    for (u64 p = 0; p < PROGRAMS; p++) {                   // golem.c, needle.c and lantern.c say which scripts there are
        u8 l[40]; l[0] = 0; add(l, program(p)); add(l, (u8 *)".c"); u8 *t = read_file(l); if (!t) continue;
        for (u8 *q = t; *q; q = line_after(q)) if (starts(q, script_line())) {
            u8 n[80]; u64 k = 0; u8 *s = q + 10;
            while (*s && *s != '"' && *s != '\n' && k < 70) {
                n[k] = *s; k++; s++;
            }
            n[k] = 0; eye_add(n);
        }
        give(t);
    }
    for (u64 i = 0; i < eye_count; i++) { text_[i] = read_file(eye_name(i)); if (text_[i]) eye_read(i, text_[i], 0); }
    for (u64 i = 0; i < eye_count; i++) if (text_[i]) { eye_read(i, text_[i], 1); give(text_[i]); }
    give((u8 *)text_); give((u8 *)made_hash); give(made_by); put64(room + ROOM_EYES, eye_count); return eye_count > 0;
}
