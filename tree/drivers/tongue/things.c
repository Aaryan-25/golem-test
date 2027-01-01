// drivers/tongue/things.c: the firmware's own language (AML): its memory, and what a thing is
// (It goes on in drivers/tongue/names.c, drivers/tongue/hardware.c, drivers/tongue/values.c, drivers/tongue/run.c, drivers/tongue/words.c, drivers/tongue/orders.c, drivers/tongue/tongue.c.)
//
// Reading the firmware's own little language
//
// WHY: how to ask the battery how full it is differs in every laptop. The maker wrote it down in the firmware's tables
// (drivers/board/tables.c), as small programs in a language made for that (AML, from the ACPI book). Whoever can read that
// language can ask any laptop's battery, and also finds the touchpad. So this is a reader: it takes in the tables, and runs the
// one small program we ask for.
//
// HOW IT WORKS
//   1. THE TREE. Everything in the tables has a name of four letters and lies in a tree, like files in folders: \_SB_.PCI0.BAT0._BST. First all tables are read once, and the tree is built.
//   2. RUNNING. A program there is a row of bytes. Each byte is an order: add, compare, if, while, store. We read one after the other and do what it says. An order can have others
//      inside it, so the functions here call each other again and again.
//   3. FIELDS. Some names stand for places in the hardware. To read such a name means asking the hardware: memory, a numbered door ("port"), a chip's card, or the helper chip on the
//      board that looks after the battery (it's called the EC).
//
// WHAT IT CHANGES: reading the tables changes nothing. The programs themselves may write to the hardware, that is how the maker
// made them; Windows and Linux run the same ones every few seconds. We only ever run those that somebody asks for. If one runs
// too long, or needs something that isn't here, we stop and say so.
//
// All memory for this is taken at once and given back at once at the end (tongue_start, tongue_end), so nothing has to be tidied
// up one by one.

// ---- Memory, and things
enum { TONGUE_ROOM = 12582912, STEPS_MOST = 3000000, DEEP_MOST = 16 };
u64 t_room, t_used;                                        // our memory, and how much of it is used
u64 t_at;                                                  // where we are reading
// how many orders were done, and how many programs are inside each other
u64 t_steps, t_deep;
u64 t_root;                                                // the top of the tree
u64 t_all;                                                 // all bits of a number that count: old tables only know 32
u8 t_wrong[120];                                           // if something is wrong: what. Empty = all is well
// t_stop: something isn't as it should be: stop reading, and remember why.
void t_stop(u8 *why, u64 what)
{
    if (t_wrong[0]) return; add(t_wrong, why);
    if (what) {
        u8 w[5]; put32((u64)w, what); w[4] = 0; for (u64 i = 0; i < 4; i++) if (w[i] < 32 || w[i] > 126) w[i] = '?';
        add(t_wrong, w);
    }
}
// t_stop_order: the tables have an order we don't know. Stop there: guessing could do harm.
void t_stop_order(u64 o)
{
    if (t_wrong[0]) return; add(t_wrong, (u8 *)"an order that Golem doesn't know: "); add_hex4(t_wrong, o);
}
// t_take: a piece of our memory, all zeros. If it's full we stop, but still give a place, so that nobody writes to nowhere.
u64 t_take(u64 n)
{
    n = (n + 15) / 8 * 8;
    if (t_used + n > TONGUE_ROOM) {
        t_stop((u8 *)"too little memory", 0); t_used = TONGUE_ROOM - 65536; if (n > 65000) return t_room;
    }
    u64 p = t_room + t_used; t_used = t_used + n; fill((u8 *)p, 0, n); return p;
}

// A THING is what a name can stand for, or what comes out of a sum. Four numbers: what sort it is, and up to three more.
//   T_NUMBER  the number          T_TEXT, T_BYTES  where it is, how long       T_LIST  where the row of things is, how many
//   T_PLACE   not a thing itself, but where one is: the sort of place, and which one
enum { T_NOTHING = 0, T_NUMBER = 1, T_TEXT = 2, T_BYTES = 3, T_LIST = 4, T_PLACE = 5 };
// a name in the tree, a box with a thing in it, one byte, nowhere (what is put there is forgotten), a box that a program was
// given
enum { P_NAME = 1, P_BOX = 2, P_BYTE = 3, P_NOWHERE = 4, P_GIVEN = 5 };
// thing: a new thing of this sort, with its three numbers.
u64 thing(u64 sort, u64 a, u64 b) { u64 p = t_take(24); put64(p, sort); put64(p + 8, a); put64(p + 16, b); return p; }
// number_: a number as a thing of this language.
u64 number_(u64 n) { return thing(T_NUMBER, n & t_all, 0); }
// flip: every bit turned round
u64 flip(u64 n) { return n ^ (0 - (u64)1); }
// sort_: what kind of thing is it?
u64 sort_(u64 x) { if (!x) return T_NOTHING; return get64(x); }

// THE TREE: each name has ten numbers.
// its letters, the one above it, its kind, what belongs to that kind, the first one below it, the next one beside it
enum { N_NAME = 0, N_ABOVE = 8, N_KIND = 16, N_A = 24, N_B = 32, N_C = 40, N_D = 48, N_E = 56, N_FIRST = 64, N_NEXT = 72,
    N_SIZE = 80 };
enum { K_PLAIN = 0, K_NAME = 1, K_PROGRAM = 2, K_REGION = 3, K_FIELD = 4, K_PIECE = 5, K_ALSO = 6, K_WINDOWS = 7 };
//   K_NAME     A: the thing                                      K_PROGRAM  A, B: from where to where; C: how many things it's given
//   K_REGION   a piece of hardware. A: which sort, B: where it begins, C: how long     K_ALSO  A: the name it really is
//   K_FIELD    bits in a region. A: the region, B: the first bit, C: how many, D: how they are read; E: for fields behind another field, a list (see field_unit)
//   K_PIECE    bits in a row of bytes. A: the thing with the bytes, B, C the same     K_WINDOWS  the question "are you Windows?"
// name_below: is there a name with these four letters below n? 0 = no.
u64 name_below(u64 n, u64 letters)
{
    u64 k = get64(n + N_FIRST); while (k && get64(k) != letters) k = get64(k + N_NEXT); return k;
}
// name_make: a new name below n. If it's there already, that one is used again
u64 name_make(u64 n, u64 letters, u64 kind)
{
    u64 k = name_below(n, letters);
    if (!k) {
        k = t_take(N_SIZE); put64(k, letters); put64(k + N_ABOVE, n); put64(k + N_NEXT, get64(n + N_FIRST));
        put64(n + N_FIRST, k);
    }
    put64(k + N_KIND, kind); return k;
}
// name_real: some names only stand for another one. Go on to the real one.
u64 name_real(u64 k) { u64 i = 0; while (k && get64(k + N_KIND) == K_ALSO && i < 8) { k = get64(k + N_A); i++; } return k; }
// letters_: a name of four letters, as one number.
u64 letters_(u8 *t) { return get32((u64)t); }
