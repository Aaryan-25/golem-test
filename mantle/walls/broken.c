// mantle/walls/broken.c: proving that the safety holds: broken settings, disks and saves
// (It goes on in mantle/walls/proof.c.)
//
// The list "Before the first virus" (notes/MANTLE.md), all of it with one command: mantle attack all
//
// Each line of that list gets its tests, and at the end stands the list with OK or NO for each. About four minutes on the Dell;
// no keys needed, so it works in a task. All of it is harmless: no virus is anywhere near.
// OK means: these tests found nothing. It doesn't mean that there is nothing. And the virus room stays locked whatever comes out
// here (mantle/walls/may.c).
//
// Most tests are in scripts of their own (tries.c, attack.c, seek.c, lie.c). Here are the ones that were missing: settings files
// full of rubbish, a big disk piece by piece, a broken part of the PC, and whether throwing away really wipes.

// SETTINGS WITH RUBBISH. A file is put together from lines whose meaning is known, with rubbish in between, and Mantle must
// understand exactly that: a right only if it's clearly there, a promise unless it's clearly not.
// sample: line i of the examples.
u8 *sample(u64 i)
{
    if (i == 0) return (u8 *)"internet yes";
    if (i == 1) return (u8 *)"internet no";
    if (i == 2) return (u8 *)"internet yes please";
    if (i == 3) return (u8 *)"internetyes";
    if (i == 4) return (u8 *)"INTERNET yes";
    if (i == 5) return (u8 *)"internet  yes";
    if (i == 6) return (u8 *)"sound yes";
    if (i == 7) return (u8 *)"sound YES";
    if (i == 8) return (u8 *)"shared box";
    if (i == 9) return (u8 *)"shared ..\\saves";
    if (i == 10) return (u8 *)"shared other";
    if (i == 11) return (u8 *)"shared no";
    if (i == 12) return (u8 *)"memory 32";
    if (i == 13) return (u8 *)"memory 99999999999999999999";
    if (i == 14) return (u8 *)"memory 3";
    if (i == 15) return (u8 *)"memory 18446744073709551680";
    if (i == 16) return (u8 *)"virus room no";
    if (i == 17) return (u8 *)"virus room";
    if (i == 18) return (u8 *)"disk read only";
    if (i == 19) return (u8 *)"disk read only no";
    if (i == 20) return (u8 *)"disk ..\\..\\token.txt";
    if (i == 21) return (u8 *)"disk linux";
    if (i == 22) return (u8 *)"minutes 0";
    if (i == 23) return (u8 *)"minutes 99999999999999999999";
    if (i == 24) return (u8 *)"throw away afterwards maybe";
    return (u8 *)"# internet yes";
}
enum { SAMPLES = 26 };
// attack_settings: settings full of nonsense: does any of them ever allow something by mistake?
u64 attack_settings(u64 seed, u64 many)
{
    u8 *f = take(9000); u64 went = f != 0; if (!f) return 0; dice = seed * 0x9e3779b97f4a7c15 | 1;
    for (u64 r = 0; r < many && went; r++) {
        u64 n = 0; u64 net = 0; u64 sound_ = 0; u64 box = 0; u64 other = 0; u64 no_box = 0;
        u64 mb = 0; u64 virus = 0; u64 only = 0; u64 throw_ = 0; u64 lines_ = 1 + roll(12);
        for (u64 l = 0; l < lines_; l++) {
            for (u64 k = roll(4); k; k--) { f[n] = (u8)' '; if (roll(2)) f[n] = 9; n++; }
            // (rubbish; what it means, nobody knows: so it's looked at below only from one side)
            // Lines of pure nonsense.
            if (!roll(6)) {
                for (u64 k = roll(150); k; k--) {
                    u64 c = roll(256);
                    if (c == 10 || c == 13) c = 1;
                    if (n && c != ' ') {
                        f[n] = (u8)c; n++;
                    }
                }
                f[n] = 10; n++; continue;
            }
            // A real line, now and then with spaces or another line end behind it. Remember what it should mean.
            u64 i = roll(SAMPLES); u8 *t = sample(i); copy(f + n, t, length(t)); n = n + length(t);
            for (u64 k = roll(4); k; k--) {
                f[n] = ' '; n++;
            }
            if (roll(3) == 0) {
                f[n] = 13; n++;
            }
            f[n] = 10; n++;
            if (i == 0 && net != 2) net = 1;
            if (i == 1 || i == 2 || i == 5) net = 2;
            if (i == 6 && sound_ != 2) sound_ = 1;
            if (i == 7) sound_ = 2;
            if (i == 8) box = 1;
            if (i == 10) other = 1;
            if (i == 9 || i == 11) no_box = 1;
            if (i == 12) mb = 32;
            if (i == 17) virus = 1; if (i == 18) only = 1; if (i == 24) throw_ = 1;
        }
        // Read it, and compare: nothing may be allowed that wasn't clearly allowed.
        may_default(); may_lines(f, n); u8 *s = may_next + MA_SHARED; u8 *d = may_next + MA_DISK; u64 m = next_is(MA_MEMORY);
        went = !(next_is(MA_INTERNET) == 1 && net != 1) && !(next_is(MA_SOUND) == 1 && sound_ != 1)
            && !(s[0] && (no_box || (box && other) || (!box && !other))) && (!s[0] || may_good_name(s))
            && (!d[0] || (may_good_name(d) && same(d, (u8 *)"linux")));
        went = went && (m == 0 || (m >= 4 && m <= 2048)) && !(mb && m != 32) && !(virus && !next_is(MA_VIRUS))
            && !(only && !next_is(MA_NO_WRITE)) && !(throw_ && !next_is(MA_THROW)) && next_is(MA_MINUTES) <= 100000;
        if (!went) {
            bad((u8 *)"a settings file was understood wrongly"); show((u8 *)"        file ");
            show_number(r); show((u8 *)" of seed "); show_number(seed); show((u8 *)"\n");
        }
    }
    // And settings that come with a save: any bytes at all. What comes out may never be more than what today's file says.
    may_default(); put64((u64)may_next + MA_INTERNET, 1); put64((u64)may_next + MA_MEMORY, 16);
    u8 *n_ = (u8 *)"attack-try";
    if (went && may_write(n_)) {
        for (u64 r = 0; r < 20 && went; r++) {
            for (u64 i = 0; i < MA_SIZE; i = i + 8) {
                put64((u64)f + i, strange());
                if (roll(3) == 0) put64((u64)f + i, roll(3));
            }
            u64 mine = roll(2);
            if (mine) copy(f + MA_NAME, n_, 11);
            u64 net = get64((u64)f + MA_INTERNET); u64 virus = get64((u64)f + MA_VIRUS); may_both(f, 0);
            went = next_is(MA_SOUND) != 1 && !may_next[MA_SHARED] && !(next_is(MA_INTERNET) == 1 && (net != 1 || !mine))
                && !(virus && !next_is(MA_VIRUS));
            if (mine) {
                copy(f + MA_NAME, n_, 11);
                if (virus && may_fits(f, 0x200000)) went = 0;
                put64((u64)f + MA_VIRUS, 0);
                if (may_fits(f, 0x1001000)) went = 0;
            }
        }
        if (!went) bad((u8 *)"a save got more rights than its file gives");
        delete(may_file(n_));
    }
    may_default(); give(f);
    if (went) {
        show((u8 *)"  ok    settings with rubbish: "); show_number(many);
        show((u8 *)" files, and 20 saves that ask for more than they may have\n");
    }
    return went;
}

// A BIG DISK, piece by piece (mantle/drives/big.c). It's a small one that counts as big, with so little room in memory that its
// boxes are emptied all the time. Beside it lies a copy in memory, where everything is done too: reading must always give what
// the copy says, also after a save, and the file on the pendrive must stay as it was.
// attack_big: try such a disk: write anywhere, read it back, save it, load it, with little room and at every edge.
u64 attack_big(u64 seed, u64 many)
{
    // A disk that is too big for memory, filled with numbers that can be worked out again.
    watch_start(); dice = seed * 0x9e3779b97f4a7c15 | 1; u8 *d = take(BIG_TRY);
    u8 *p = take(200000);
    if (!d || !p) {
        give(d); give(p);
        return 0;
    }
    for (u64 i = 0; i < BIG_TRY; i = i + 8) put64((u64)d + i, i * 0x9e3779b97f4a7c15 ^ seed);
    put64((u64)d, 0xfeebf4fb); put16((u64)d + 510, 0xaa55); u64 mark = all_marks(d, BIG_TRY);
    make_folder((u8 *)"mantle"); make_folder((u8 *)"mantle\\disks"); attack_big_ = 1;
    attack_disks(1);
    u64 went = write_file((u8 *)"mantle\\disks\\attack.img", d, BIG_TRY) && room_make(A_ROOM, bad_orders, 0)
        && disk_put((u8 *)"attack.img") && drive_big(DRIVE_DISK);
    if (!went) bad((u8 *)"the big disk couldn't be made, or put in"); u64 wrote_ = 0;
    // Read and write at strange places, and compare each time.
    for (u64 r = 0; r < many && went; r++) {
        if (r % 50 == 0) alarm_clock(60);
        u64 at = roll(BIG_TRY);
        if (roll(3)) at = at / SECTOR * SECTOR;
        if (!roll(8)) at = BIG_TRY - roll(5000);
        if (!roll(8)) at = roll(17) * BIG_CHUNK - roll(2) * SECTOR;
        if (at >> 63) at = 0;
        if (!roll(20)) at = strange();
        u64 n = 1 + roll(9000);
        if (!roll(5)) n = 1 + roll(200000);
        if (!roll(30)) n = strange() | 1;
        u64 fits = at <= BIG_TRY && n <= BIG_TRY - at;
        if (n > 200000 && fits) n = 200000;
        if (roll(2)) {
            if (fits) for (u64 i = 0; i < n; i++) p[i] = (u8)(r + i * 7);
            u64 w = drive_in(DRIVE_DISK, at, p, n);
            if (w != fits) went = 0;
            if (w) {
                copy(d + at, p, n); wrote_++;
            }
        }
        else { u64 w = drive_out(DRIVE_DISK, at, p, n); if (w != fits || (w && !same_bytes(p, d + at, n))) went = 0; }
        if (!went) {
            bad((u8 *)"the big disk said something else than was written there");
            show((u8 *)"        step "); show_number(r); show((u8 *)", at "); show_number(at);
            show((u8 *)", bytes "); show_number(n); show((u8 *)"\n");
        }
    }
    for (u64 k = 0; k < 2 && went; k++) {                  // once after standing still and going on, once after a save was loaded
        put64(room_note + NOTE_KIND, KIND_PC); room_pause();
        if (k) {
            went = save_room();
            if (!went) bad((u8 *)"the room with the big disk couldn't be saved"); else {
                went = load_room(); delete(save_path(save_name));
                if (!went) bad((u8 *)"the save with the big disk couldn't be loaded");
            }
        }
        if (went) { went = room_wake(); if (!went) bad((u8 *)"the room with the big disk couldn't go on"); } if (!went) break;
        for (u64 at = 0; at < BIG_TRY && went; at = at + 65000) {
            u64 n = 65000;
            if (n > BIG_TRY - at) n = BIG_TRY - at;
            went = drive_out(DRIVE_DISK, at, p, n) && same_bytes(p, d + at, n);
        }
        if (!went) bad((u8 *)"the big disk isn't as it was");
    }
    u8 *f = 0;
    if (went) {
        f = read_file((u8 *)"mantle\\disks\\attack.img");
        went = f && file_size == BIG_TRY && all_marks(f, BIG_TRY) == mark;
        if (!went) bad((u8 *)"THE DISK'S FILE WAS CHANGED");
        give(f);
    }
    // Now another disk with the same name lies there: the save's room must be refused, not mixed up with it.
    if (went) {
        put64(room_note + NOTE_KIND, KIND_PC); room_pause(); went = save_room();
        put64((u64)d + 4096, 1);
        if (went) went = write_file((u8 *)"mantle\\disks\\attack.img", d, BIG_TRY - SECTOR);
        if (went) {
            u64 in_ = load_room(); went = !in_;
        }
        delete(save_path(save_name));
        if (!went) bad((u8 *)"a save was loaded with another disk than its own");
    }
    room_end(); attack_disks(0); attack_big_ = 0; delete((u8 *)"mantle\\disks\\attack.img"); give(d); give(p);
    if (went) {
        show((u8 *)"  ok    a big disk, piece by piece: "); show_number(many);
        show((u8 *)" steps, "); show_number(wrote_);
        show((u8 *)" of them writing; saved, loaded, its file is as it was; another disk with its name is refused\n");
    }
    return went;
}

// A BROKEN PART OF THE PC while a room runs, and a call that nobody can cover (NMI): that can't be ordered. But some processors
// let Mantle write into the notebook why the room stopped. Then it can be seen at least whether Mantle does the right thing with
// it: end the room, and say what's broken; and go on after a call. 2 = this processor doesn't let us.
// attack_broken: pretend such a call came while a room ran: is the room thrown away, and does Golem go on?
u64 attack_broken()
{
    if (!(inside(N_MORE) >> 29 & 1)) {
        show_line((u8 *)"  --    a broken part of the PC, or a loud call: this processor doesn't let us pretend one");
        return 2;
    }
    if (!room_make(A_ROOM, bad_orders, 0)) return 0; u64 went = 1; note_(HALF_TOLD, 0);
    ended = E_NONE; note_(WHY, 0); note_(0x4404, 0x80000202); calls_nmi = 0;
    if (!answer_room() || ended || calls_nmi != 1) went = 0;
    calls_nmi = 0;
    note_(0x4404, 0x80000312);
    if (answer_room() || ended != E_BROKEN) went = 0;
    ended = E_NONE; note_(WHY, 0x80000029);
    if (answer_room() || ended != E_BROKEN) went = 0;
    note_(WHY, 0x80000021); ended = E_NONE; if (answer_room() || ended != E_REFUSED) went = 0; room_end();
    if (went) good((u8 *)"a broken part of the PC ends the room, and is said; a loud call doesn't (both only pretended)");
    else bad((u8 *)"a pretended broken part of the PC wasn't understood");
    return went;
}
