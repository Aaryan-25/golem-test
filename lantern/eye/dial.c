// lantern/eye/dial.c: the eye beside the menu: who talks to whom, and the lights
// (It goes on in lantern/eye/ring.c, lantern/eye/gaze.c.)
//
// The living circle beside the menu, where the moon used to be: the one from the program Eye (eye/pages/ring.c), page LIVE
//
// In the middle is the eye, made of sand. Around it is a double ring, and on the ring stands everyone who talks: programs and
// commands, then the folders of the pendrive, then the internet. Who talks more gets a bigger piece. The dotted web in the dark
// behind the eye is everything that was ever heard. When something really happens, a light flies from one to another, through the
// eye, and bursts out on the other side. Under the eye, inside the ring, stands
// the last of it in words: LIVE.
//
// The eye looks at the lantern, so it follows you. When you type, it looks at your letters, and when a light flies, at where it
// goes. The one that belongs to the word you're on (HEALTH: health, ROOM: mantle ...) is lit on the ring. When you leave the
// laptop alone, the words blow away, and only the lantern and this stay.
//
// (The look comes from pretty-events by MoulikRT, github.com/MoulikRT/pretty-events, MIT; see eye/pages/ring.c.)
//
// WHAT IT COSTS: everything that stands still is drawn once, onto a sheet of its own ("dial_sheet"), and copied into each
// picture. Only the lights and the eye are drawn anew.
//
// TO CHANGE IT: the numbers right here. Or choose another picture: SETTINGS, "Picture" (nothing, the moon, your own, the eye).
enum { DIAL_OUT = 190, DIAL_IN = 169 };  // how big the ring is: its outer and its inner line, in dots from the middle
enum { DIAL_Y = 250, DIAL_EDGE = 118 };  // its middle: so far from the top; and so much room for the names at the right
// the sand the eye takes at most; and what must stay spare, for the word that gets big
enum { GAZE_GRAINS = 15000, GAZE_SPARE = 10000 };

// ---- Who talks to whom
// It lies in the memory that stays while Lantern is closed (room), so the long record on the pendrive is read only once.
enum { DIAL_MOST = 44, DIAL_NAME = 24, DIAL_AT = 5620000, DIAL_MARK = 0x4c414944 };
// [0] the mark   [1] how many there are   [2] the last thing that was counted   [3] how much was wiped when it was counted   [4]
// and the time limit then   then for each: how often it talked, and its kind
u64 *dial;
u8 *dial_names; u8 *dial_pairs;                            // the names; and how often each two talked (at most 255)
u64 dial_from[44]; u64 dial_to[44];                        // where the piece of each one begins and ends: a full turn is 4096
// dial_name: the name of number i on the ring.
u8 *dial_name(u64 i) { return dial_names + i * DIAL_NAME; }
// dial_find: the number of this name on the ring. A new one gets a place. kind: 0 a program or a command, 1 a folder, 2 outside.
u64 dial_find(u8 *name, u64 kind)                          // kind: 0 a program or a command, 1 a folder, 2 outside
{
    for (u64 i = 0; i < dial[1]; i++) if (dial[60 + i] == kind && same(dial_name(i), name)) return i;
    if (dial[1] >= DIAL_MOST) return DIAL_MOST;            // full: this one isn't shown
    u64 n = dial[1]; ear_text(dial_name(n), name, DIAL_NAME - 1); dial[60 + n] = kind;
    dial[10 + n] = 0; dial[1] = n + 1;
    return n;
}
u64 dial_a, dial_b;                                        // the two that talked last
// dial_hear: one line of the record: "who" did this with "what". (The same rules as in eye/known/heard.c.)
void dial_hear(u8 *who, u8 *did, u8 *what, u64 times_)
{
    u8 b[24]; u64 n = 0; u64 a = dial_find(who, 0); u64 other = 0;
    u64 calls = same(did, (u8 *)"asked for") || same(did, (u8 *)"opened");
    u64 outside = ear_outside(did);
    if (calls) { ear_text(b, what, 15); other = dial_find(b, 0); }
    else if (outside) { while (what[n] && what[n] != '/' && n < 22) { b[n] = what[n]; n++; } b[n] = 0; other = dial_find(b, 2); }
    else if (same(did, (u8 *)"read all of")) other = dial_find((u8 *)"all the code", 1);
    else {
        while (what[n] && what[n] != '\\' && what[n] != ' ' && n < 21) { b[n] = what[n]; n++; }
        if (what[n] != '\\') other = dial_find((u8 *)"the files", 1); else { b[n] = '\\'; b[n + 1] = 0; other = dial_find(b, 1); }
    }
    if (a >= DIAL_MOST || other >= DIAL_MOST) return;
    dial[10 + a] = dial[10 + a] + times_; dial[10 + other] = dial[10 + other] + times_; dial_a = a; dial_b = other;
    u8 *p = dial_pairs + a * DIAL_MOST + other; if (*p < 255) *p = (u8)(*p + 1);
}
// dial_record: the record on the pendrive (golem/keeps/diary.c writes it: one line for each thing, always the same columns).
// dial_cut: a column of such a line, without the spaces at its end.
void dial_cut(u8 *to, u8 *t, u64 n) { while (n > 0 && t[n - 1] == ' ') n--; copy(to, t, n); to[n] = 0; }
// dial_record: read Eye's list of who really talked to whom, so the lines in the ring are true ones.
void dial_record()
{
    ear_hush++; u8 *t = read_file((u8 *)"eye\\record.txt"); u64 n = file_size; ear_hush--; if (!t) return;
    u64 p = 0; while (p < n) {
        u64 e = p; while (e < n && t[e] != '\n') e++;
        u8 *l = t + p; if (e - p > 80 && e - p < 160 && l[20] == '|' && l[38] == '|' && l[56] == '|' && l[78] == '|') {
            u8 who[24]; u8 did[24]; u8 what[80]; dial_cut(who, l + 22, 15);
            dial_cut(did, l + 40, 15); u64 k = e - p - 80;
            if (k > 63) k = 63;
            dial_cut(what, l + 80, k);
            u64 m = 0; for (u64 i = 57; i < 64; i++) if (is_number(l[i])) m = m * 10 + l[i] - '0';
            if (!ear_old(line_when(l, 19), second_of(ear_now()))) dial_hear(who, did, what, m);
        }
        p = e + 1;
    }
    give(t);
}
// dial_places: who stands where. The three kinds are kept together, with a little room between them.
void dial_places()
{
    u64 all = 1; for (u64 i = 0; i < dial[1]; i++) all = all + root_of(root_of(dial[10 + i])) + 3;
    u64 a = 1100; u64 before = 9; for (u64 kind = 0; kind < 3; kind++) for (u64 i = 0; i < dial[1]; i++) {
        if (dial[60 + i] != kind) continue;
        if (before != 9 && before != kind) a = a + 50;
        before = kind; dial_from[i] = a; a = a + 3946 * (root_of(root_of(dial[10 + i])) + 3) / all; dial_to[i] = a;
    }
}
// dial_mid: the middle of a program's piece of the ring, as an angle.
u64 dial_mid(u64 i) { return (dial_from[i] + dial_to[i]) / 2; }

// ---- The lights
enum { FLYING = 6 };
u64 fly_a[6]; u64 fly_b[6]; u64 fly_age[6];                // from whom, to whom, and how far (0 = this place is free)
// dial_send: a light sets off from one name on the ring to another. If six are flying already, this one isn't shown.
void dial_send(u64 a, u64 b)
{
    for (u64 i = 0; i < FLYING; i++) if (!fly_age[i]) {
        fly_a[i] = a; fly_b[i] = b; fly_age[i] = 1;
        return;
    }
}
u64 dial_dirty;                                            // 1 = the sheet has to be drawn again
u64 busy_in;                                               // 1 = a timer is drawing just now (lantern/start/close.c)
// dial_anew: with a time limit things are forgotten, and whoever is on the ring only because of them has to go. So count again
// from the beginning: the record, and what isn't in it yet. That reads a file, so not while a timer draws, and at most once a
// minute.
u64 dial_next;                                             // not before this second
void dial_anew()
{
    u64 gone = get64(ears + EAR_GONE); u64 most = get64(ears + EAR_LIMIT); if (busy_in) return;
    if (gone == dial[3] && most == dial[4]) return;
    u64 now = second_of(ear_now()); if (now < dial_next && most == dial[4]) return;
    dial_next = now + 60; fill((u8 *)dial, 0, 1024 + DIAL_MOST * DIAL_NAME + DIAL_MOST * DIAL_MOST);
    dial[0] = DIAL_MARK; dial[3] = gone; dial[4] = most; dial_record(); for (u64 i = 0; i < FLYING; i++) fly_age[i] = 0;
}
// dial_listen: has something been heard since the last time? Each new thing sends a light.
void dial_listen()
{
    if (!ears || !dial) return;
    dial_anew();
    u64 all = get64(ears + EAR_COUNT); if (!all || get64(ear_at(all - 1) + E_NUMBER) <= dial[2]) return;
    u64 from = 0; if (all > 60) from = all - 60;
    if (!dial[2]) { from = get64(ears + EAR_SAVED); if (all > EAR_MOST && from < all - EAR_MOST) from = all - EAR_MOST; }
    for (u64 i = from; i < all; i++) {
        u8 one[128]; u64 e = (u64)one; if (!ear_take(one, i) || get64(e + E_NUMBER) <= dial[2]) continue;  // (wiped, or known)
        dial_hear((u8 *)(e + E_WHO), (u8 *)(e + E_DID), (u8 *)(e + E_WHAT), 1);
        dial_send(dial_a, dial_b);
    }
    dial[2] = get64(ear_at(all - 1) + E_NUMBER); dial_places(); dial_dirty = 1;
}
