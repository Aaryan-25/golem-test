// mantle/trials/seek.c: is the token still somewhere in the memory?
//
// While a room runs, your GitHub token shouldn't lie in memory: what isn't there, nobody can steal. Golem wipes its own copy
// before it opens Mantle (golem/open/program.c, token_forget). But the file went through other hands on its way: the firmware
// read it from the pendrive, and may keep pieces of it in its own store. So this looks through all of the memory: "mantle attack
// token".
//
// MANTLE DOESN'T KNOW THE TOKEN, and nothing here can show it. Golem hands over fingerprints of its pieces, 8 letters each
// (carapace/github/github.c, token_prints). Mantle makes the same kind of fingerprint of every 8 bytes in memory, and compares.
// The answer is only numbers: how many places, how long, and whose memory it is. A piece of less than 15 letters can be missed.
//
// IS IT ABLE TO FIND ANYTHING? Otherwise "nothing found" would say nothing. So there's a pretend token too, made of dice: it's
// put into two places, one of them crooked, and has to be found there; then into the room's own memory. After that it's wiped,
// and may not be found any more.
//
// WHOSE MEMORY: the firmware has a list of all memory, with a number for what each piece is used for. 1, 2: programs, and what
// they asked for: that's Golem and its programs. 3 to 6: the firmware's own. 7: free. What lies in free memory is what somebody
// left there: that can be wiped safely, by taking the page, wiping it, and giving it back. In the firmware's own memory nothing
// is touched: it still uses that.

enum { SEEK_OURS = 0, SEEK_ROOM = 1, SEEK_FIRMWARE = 2, SEEK_FREE = 3, SEEK_OTHER = 4, SEEK_KINDS = 5, SEEK_MOST = 200,
    SEEK_MAP = 65536, SEEK_LETTERS = 93 };
// the fingerprints: so many altogether; the first so many are the real token's, the others the pretend one's
u64 *seek_list; u64 seek_many, seek_real;
u64 seek_salt;
u8 *seek_short;  // 65536 bytes: 1 = there's a fingerprint that begins like this. So nearly every place needs only one look
// (the same as token_print in carapace/github/github.c)
// seek_print: fingerprint number i.
u64 seek_print(u64 v, u64 salt)
{
    v = (v ^ salt) * 0x9e3779b97f4a7c15; v = (v ^ v >> 29) * 0xbf58476d1ce4e5b9;
    return v ^ v >> 32;
}
u64 seek_real_at[5], seek_pretend_at[5], seek_longest;     // how many places, for each owner; and the longest row of real letters
u64 seek_free_at[32], seek_free_count;                     // the pages of free memory with something in them
u64 seek_shown;                                            // how many places were named already (only the first few)
u64 seek_bytes, seek_holes;  // how much was looked through; and how much the firmware has locked (no page there)

u64 quiet_look_();                                         // further down: mantle/begin.c

// seek_page: is there a page behind this place? The firmware may have locked some: touching them would stop the PC. Follow the
// processor's own tree. The answer: where this piece ends; seek_there = is it there?
u64 seek_there;
u64 seek_page(u64 p)
{
    u64 at = order(DO_GET_CR3, 0, 0, 0) & 0xffffffffff000; seek_there = 1;
    for (u64 floor = 4; floor > 0; floor--) {
        u64 low = 3 + floor * 9; u64 l = get64(at + (p >> low & 511) * 8); u64 end = ((p >> low) + 1) << low;
        if (!(l & 1)) { seek_there = 0; return end; }
        if (floor == 1 || (floor < 4 && l >> 7 & 1)) return end;
        at = l & 0xffffffffff000;
    }
    return p + PAGE;
}
// seek_owner: whose piece of memory is this?
u64 seek_owner(u64 kind, u64 p)
{
    if (room_note && room_at) for (u64 i = 0; i < ram_many; i++) if (p >= ram_at[i]
        && p - ram_at[i] < ram_run(ram_from[i])) return SEEK_ROOM;
    if (kind == 1 || kind == 2) return SEEK_OURS;
    if (kind >= 3 && kind <= 6) return SEEK_FIRMWARE;
    if (kind == 7) return SEEK_FREE;
    return SEEK_OTHER;
}
// seek_name: the same in words.
u8 *seek_name(u64 k)
{
    if (k == SEEK_OURS) return (u8 *)"Golem's and its programs'";
    if (k == SEEK_ROOM) return (u8 *)"the room's";
    if (k == SEEK_FIRMWARE) return (u8 *)"the firmware's";
    if (k == SEEK_FREE) return (u8 *)"free";
    return (u8 *)"other";
}
// seek_is: is the number at p one of the fingerprints? 0 = no, 1 = of the real one, 2 = of the pretend one.
u64 seek_is(u64 v)
{
    u64 h = seek_print(v, seek_salt);
    if (!seek_short[h & 65535]) return 0;
    for (u64 i = 0; i < seek_many; i++) if (seek_list[i] == h) return 1 + (i >= seek_real);
    return 0;
}
// seek_row: look through one row of memory, 8 bytes at a time. Pieces that lie side by side count as one place.
void seek_row(u64 p, u64 end, u64 kind)
{
    u64 *a = (u64 *)p; u64 n = (end - p) / 8; u64 salt = seek_salt; u8 *short_ = seek_short; seek_bytes = seek_bytes + end - p;
    for (u64 i = 0; i < n; i++) {
        u64 v = (a[i] ^ salt) * 0x9e3779b97f4a7c15; v = (v ^ v >> 29) * 0xbf58476d1ce4e5b9;
        if (!short_[(v ^ v >> 32) & 65535]) continue;
        u64 is = seek_is(a[i]); if (!is) continue;
        u64 k = i + 1; while (k < n && seek_is(a[k]) == is) k++;
        u64 who = seek_owner(kind, p + i * 8); if (is == 2) { seek_pretend_at[who] = seek_pretend_at[who] + 1; i = k; continue; }
        seek_real_at[who] = seek_real_at[who] + 1; if ((k - i) * 8 > seek_longest) seek_longest = (k - i) * 8;
        if (seek_shown < 12) {
            seek_shown++; show((u8 *)"        a place in memory that is "); show(seek_name(who));
            show((u8 *)" (kind "); show_number(kind); show((u8 *)"): "); show_hex(p + i * 8, 10);
            show((u8 *)", about "); show_number((k - i) * 8); show((u8 *)" letters\n");
        }
        for (u64 page = (p + i * 8) / PAGE; who == SEEK_FREE
            && page <= (p + k * 8 - 1) / PAGE; page++) if (seek_free_count < 32) {
            seek_free_at[seek_free_count] = page * PAGE; seek_free_count++;
        }
        i = k;
    }
}
// seek_all: look through all memory that's on the firmware's list. 0 = there's no list.
u64 seek_all(u8 *map)
{
    for (u64 i = 0; i < SEEK_KINDS; i++) {
        seek_real_at[i] = 0; seek_pretend_at[i] = 0;
    }
    seek_longest = 0; seek_free_count = 0; seek_shown = 0; seek_bytes = 0; seek_holes = 0;
    u8 size[8]; u8 key_[8]; u8 each_[8]; u8 version_[8]; put64((u64)size, SEEK_MAP); put64((u64)each_, 0);
    if (ask(boot, 56, (u64)size, (u64)map, (u64)key_, (u64)each_, (u64)version_, 0)) return 0;
    u64 each = get64((u64)each_); u64 all = get64((u64)size); if (each < 40 || all > SEEK_MAP) return 0;
    for (u64 i = 0; i + 40 <= all; i = i + each) {
        // (the others aren't memory, or belong to parts of the PC: reading them may do something)
        u64 kind = get32((u64)map + i); if (kind < 1 || (kind > 7 && kind != 9 && kind != 10)) continue;
        // (place 0 is "nowhere" in our C)
        u64 p = get64((u64)map + i + 8); u64 end = p + get64((u64)map + i + 24) * PAGE; if (!p) p = PAGE;
        while (p < end) {
            u64 to = seek_page(p);
            if (to > end) to = end;
            if (to - p > 0x4000000) to = p + 0x4000000;
            if (seek_there) {
                alarm_clock(60); seek_row(p, to, kind);
            } else seek_holes = seek_holes + to - p;
            p = to;
        }
    }
    return 1;
}
// seek_sum: all together.
u64 seek_sum(u64 *a) { u64 n = 0; for (u64 i = 0; i < SEEK_KINDS; i++) n = n + a[i]; return n; }
// seek_say: show what was found.
void seek_say(u8 *when, u64 t)
{
    show((u8 *)"  "); show(when); show((u8 *)": pieces of the token in memory that is ");
    for (u64 i = 0; i < SEEK_KINDS; i++) {
        if (i == SEEK_ROOM && !room_note) continue;
        if (i) show((u8 *)", ");
        show(seek_name(i)); show((u8 *)" "); show_number(seek_real_at[i]);
    }
    show((u8 *)"\n        the longest row: "); show_number(seek_longest);
    show((u8 *)" letters. Looked through "); show_number(seek_bytes / 1048576);
    show((u8 *)" MB in "); show_number((ticks() - t) / ticks_ms);
    show((u8 *)" thousandths of a second; locked by the firmware: ");
    show_number(seek_holes / 1024); show((u8 *)" KB\n");
}
// seek_wipe: free memory where something was found: take that page, wipe it, give it back.
void seek_wipe()
{
    u64 n = 0;
    for (u64 i = 0; i < seek_free_count; i++) {
        u64 p = seek_free_at[i];
        if (ask(boot, 40, 2, 2, 1, (u64)&p, 0, 0)) continue;
        fill((u8 *)p, 0, PAGE); ask(boot, 48, p, 1, 0, 0, 0, 0); n++;
    }
    if (seek_free_count) { show((u8 *)"        wiped in free memory: "); show_number(n); show((u8 *)" pages\n"); }
}
// seek_push: the firmware keeps what it read last from the pendrive, and new things push old ones out. The usual firmware cuts
// the pendrive into pieces of 64 KB, and has 64 boxes: a piece only fits into one certain box. So a little of each piece of other
// files is read, until every box has something else in it. Never the first and the last 64 KB of a file: the token may lie in the
// same piece, and would come back with it.
//   more = 0: the big files that are there. That's quick, but one of the boxes can be missed.   1: a file of 4.5 MB is made for it, and deleted afterwards: that has a piece for every box.   The answer: how many pieces.
enum { PUSH_FILE = 4718592 };
// seek_big_file: the name of big file number k. 0 = there are no more.
u8 *seek_big_file(u64 k)
{
    if (k == 0) return (u8 *)"mantle\\ovmf.fd";
    if (k == 1) return (u8 *)"mantle\\linux.bin";
    if (k == 2) return (u8 *)"EFI\\BOOT\\BOOTX64.EFI";
    if (k == 3) return (u8 *)"golem\\newest.efi";
    if (k == 4) return (u8 *)"golem\\before.efi";
    if (k == 5) return (u8 *)"mantle\\newest.efi";
    if (k == 6) return (u8 *)"mantle\\before.efi";
    if (k == 7) return (u8 *)"needle\\newest.efi";
    if (k == 8) return (u8 *)"lantern\\newest.efi";
    if (k == 9) return (u8 *)"eye\\newest.efi";
    return (u8 *)"mantle\\push.tmp";
}
// seek_push: fill memory with something else, so that old pieces that nobody uses any more get written over.
u64 seek_push(u64 more)
{
    u8 *b = take(65536); u64 n = 0; if (!b) return 0; u8 s[8]; u64 f = 0;
    if (more) {
        f = open(seek_big_file(10), 3, 1, 0);
        for (u64 at = 0; f && at < PUSH_FILE; at = at + 65536) {
            put64((u64)s, 65536);
            if (ask(f, 40, f, (u64)s, (u64)b, 0, 0, 0) || get64((u64)s) != 65536) break;
        }
        if (f) {
            ask(f, 80, f, 0, 0, 0, 0, 0); close(f);
        }
    }
    for (u64 k = more * 10; k < 10 + more; k++) {
        alarm_clock(60); f = open(seek_big_file(k), 1, 0, 0);
        if (!f) continue;
        u64 size = 0;
        if (get_info(f)) size = get64((u64)info + 8);
        for (u64 at = 65536; at + 65536 <= size; at = at + 32768) {
            put64((u64)s, 100);
            if (ask(f, 56, f, at, 0, 0, 0, 0) || ask(f, 32, f, (u64)s, (u64)b, 0, 0, 0)) break;
            n++;
        }
        close(f);
    }
    if (more) delete(seek_big_file(10)); give(b); return n;
}
// seek_trial: is the pretend token found where it lies, and nowhere else? "ours" and "rooms": how many places there should be.
u64 seek_trial(u64 ours, u64 rooms)
{
    return seek_pretend_at[SEEK_OURS] == ours && seek_pretend_at[SEEK_ROOM] == rooms && seek_sum(seek_pretend_at) == ours + rooms;
}

// seek_test: all of it. "prints" is where Golem left the fingerprints (0 = there's no token). "again" = 0: only once, while a
// room runs (for "mantle attack all"). 1 = nothing of it is in Golem's hands, and nothing in free memory.
// seek_left: how many places there still are in the firmware's hands.
u64 seek_left, seek_known;
u64 seek_test(u64 prints, u64 again)
{
    show_line((u8 *)"Mantle of Lies: is the token still somewhere in the memory? (Only numbers are shown)");
    watch_start(); u64 went = 0; seek_left = 0; seek_known = prints != 0;
    seek_list = (u64 *)take(SEEK_MOST * 8); seek_short = take(65536); u8 *map = take(SEEK_MAP);
    u8 *a = take(PAGE); u8 *b = take(PAGE); u8 *t = take(128); seek_real = 0;
    seek_salt = ticks() * 0x9e3779b97f4a7c15;
    if (seek_list && seek_short && map && a && b && t) {
        if (prints) {
            seek_real = get64(prints); seek_salt = get64(prints + 8);
            if (seek_real > SEEK_MOST - SEEK_LETTERS) seek_real = SEEK_MOST - SEEK_LETTERS;
            copy((u8 *)seek_list, (u8 *)prints + 16, seek_real * 8);
            fill((u8 *)prints, 0, 16 + seek_real * 8);
        }
        else show_line((u8 *)"  --    there's no token on this pendrive, so only the pretend one is looked for");
        dice = ticks() | 1;
        for (u64 i = 0; i < SEEK_LETTERS; i++) t[i] = (u8)('a' + roll(26));
        seek_many = seek_real;
        for (u64 i = 0; i + 8 <= SEEK_LETTERS; i++) {
            seek_list[seek_many] = seek_print(get64((u64)t + i), seek_salt); seek_many++;
        }
        for (u64 i = 0; i < seek_many; i++) seek_short[seek_list[i] & 65535] = 1;
        // (one at a whole place, one at a crooked one)
        u64 found_ = 1; u64 s = ticks(); u8 *plant = a + 64; copy(plant, t, SEEK_LETTERS);
        plant = b + 1333; copy(plant, t, SEEK_LETTERS); fill(t, 0, 128);
        if (again) {
            found_ = seek_all(map) && seek_trial(2, 0); seek_say((u8 *)"before a room", s);
            if (found_) good((u8 *)"(the pretend token was found in both places where it lay: so it would find the real one too)");
            else bad((u8 *)"the pretend token wasn't found where it lay: this test is worth nothing");
            seek_wipe();
        }
        // Now a room, and the pretend token only in there.
        if (quiet_look_()) {
            // Put a pretend token into a room's memory: if this search is any good, it has to find it.
            if (room_make(ROOM_16, bad_orders, 0)) {
                plant = (u8 *)room_at + 0x5003; copy(plant, a + 64, SEEK_LETTERS);
                u8 *m = (u8 *)room_at + PAGE; m[0] = 0xeb; m[1] = 0xfe; room_run(200);
            } else {
                bad((u8 *)"a room couldn't be made"); found_ = 0;
            }
        } else show_line((u8 *)"  --    (this PC can't make rooms: looked without one)");
        // Wipe it, and look again: now it must be gone.
        fill(a, 0, PAGE); fill(b, 0, PAGE); u64 inside_ = room_note != 0; s = ticks();
        if (!seek_all(map) || !seek_trial(0, inside_)) {
            found_ = 0; bad((u8 *)"the pretend token wasn't where it should be");
        } else if (inside_) good((u8 *)"(the pretend token: found in the room's memory, and gone where it was wiped)");
        else good((u8 *)"(the pretend token is gone where it was wiped)");
        if (inside_) seek_say((u8 *)"while a room is there", s); else seek_say((u8 *)"once more", s); if (!again) seek_wipe();
        // And the real one? Pieces in the firmware's own memory can't be wiped by us, only pushed out, by reading other files.
        seek_left = seek_real_at[SEEK_FIRMWARE] + seek_real_at[SEEK_OTHER];
        u64 ours = seek_real_at[SEEK_OURS] + seek_real_at[SEEK_ROOM];
        went = found_ && !ours && (!again || !seek_real_at[SEEK_FREE]);
        if (seek_real) {
            if (!ours) good((u8 *)"nothing of the token is in Golem's memory, nor in the room's");
            else bad((u8 *)"PIECES OF THE TOKEN ARE STILL IN GOLEM'S MEMORY");
        }
        if (seek_left && again) {
            for (u64 more = 0; more < 2 && seek_left; more++) {
                s = ticks(); u64 n = seek_push(more); u64 took = (ticks() - s) / ticks_ms;
                s = ticks(); seek_all(map);
                u64 now = seek_real_at[SEEK_FIRMWARE] + seek_real_at[SEEK_OTHER];
                seek_say((u8 *)"after reading other files", s);
                show((u8 *)"        ("); show_number(n);
                show((u8 *)" small pieces of other files were read in "); show_number(took);
                show((u8 *)" thousandths of a second, to push it out of the firmware's store: ");
                show_number(seek_left); show((u8 *)" places before, "); show_number(now);
                show((u8 *)" now)\n"); seek_left = now;
            }
}
        if (seek_left) show_line((u8 *)"  --    what the firmware keeps, only a restart takes away. No room can reach it: that's what the wall is for");
        else if (seek_real) good((u8 *)"nor in the firmware's");
        if (inside_) room_end();
    } else show_line((u8 *)"  not enough memory");
    if (seek_list) fill((u8 *)seek_list, 0, SEEK_MOST * 8);
    if (seek_short) fill(seek_short, 0, 65536);
    give((u8 *)seek_list); give(seek_short); give(map); give(a); give(b); give(t);
    return went;
}
