// golem/keeps/home.c: Golem on a pendrive of its own: where are your things on this PC?
//
// "install pendrive" (carapace/disk/stick.c) makes a pendrive that only has what Golem is made of. It may be locked by its
// switch, so nothing is written there while Golem runs. What Golem and you write goes to the PC. golem/files.c decides that for
// every name; this script finds the place, once, at the start:
//   1. A part of a disk inside the PC that Golem was once installed on: it has the folders golem and mantle in its first folder. A disk at a USB socket is never taken. Nothing else on the PC is written to.
//   2. If there's none, the PC isn't one of yours. Then the place is a piece of memory: 64 MB that look like a small disk to the firmware. When the PC is switched off, all of it is gone.
// The place's name goes into the ears (golem/ears.c), where every program finds it when it opens.

// home_mark: the file that says "this pendrive has only Golem on it".
u8 *home_mark() { return (u8 *)"golem\\mainframe"; }
// home_has: is there a folder with this name below this top folder?
u64 home_has(u64 top, u8 *name)
{
    u64 f = open_in(top, name, 1, 0, 0); if (!f) return 0;
    u64 is = get_info(f) && get64((u64)info + 72) & 16; close(f); return is != 0;
}
// home_usb: does the way to this thing lead over a USB socket? (Without a way nobody knows, and it counts as yes.)
u64 home_usb(u64 handle)
{
    u64 w = way_of(handle); if (!w) return 1;
    for (u64 at = 0; at < 1000 && !way_ends(w + at);) {
        u64 n = get16(w + at + 2); if (get16(w + at) == 0x503 || n < 4) return 1;
        at = at + n;
    }
    return 0;
}
// home_look: go through every part that the firmware can read. The answer: the first one that is ours. 0 = none.
u64 home_look()
{
    u64 count = 0; u64 all = 0; u64 it = 0;
    if (ask(boot, 312, 2, (u64)name_file_system, 0, (u64)&count, (u64)&all, 0)) return 0;
    for (u64 i = 0; i < count && !it; i++) {
        u64 h = get64(all + i * 8); if (h == get64(me + 24) || home_usb(h)) continue;
        u64 top = part_top(h); if (!top) continue;
        if (home_has(top, (u8 *)"golem") && home_has(top, (u8 *)"mantle")) it = h;
        ask(top, 16, top, 0, 0, 0, 0, 0);
    }
    give((u8 *)all); return it;
}
// home_wake: at a quick start the firmware only wakes what it needs. So: wake everything, and what hangs behind it.
void home_wake()
{
    u64 count = 0; u64 all = 0; if (ask(boot, 312, 0, 0, 0, (u64)&count, (u64)&all, 0)) return;
    for (u64 i = 0; i < count; i++) {
        ask(boot, 256, 60, 0x10000, 0, 0, 0, 0);           // (the PC's alarm clock: a minute for each)
        ask(boot, 264, get64(all + i * 8), 0, 0, 1, 0, 0);
    }
    give((u8 *)all);
}

// ---- A small disk made of memory
// The firmware can keep files on anything that knows how to read and to write a block. So here are two little pieces of code that
// do that with memory. The firmware calls them, so they stand here as the processor reads them. Both do the same: how many blocks
// is it, and would it end beyond the last one? Then say no (8000000000000002). Else copy the bytes, and say 0.
u8 o_ram_read[64] = { 0x56, 0x57, 0x4c, 0x89, 0xc8, 0x48, 0xc1, 0xe8, 0x09, 0x4c, 0x01, 0xc0, 0x72, 0x21, 0x48, 0x3b, 0x41, 0x38,
    0x77, 0x1b, 0x49, 0xc1, 0xe0, 0x09, 0x48, 0x8b, 0x71, 0x30, 0x4c, 0x01, 0xc6, 0x48, 0x8b, 0x7c, 0x24, 0x38, 0x4c, 0x89, 0xc9,
    0xfc, 0xf3, 0xa4, 0x31, 0xc0, 0x5f, 0x5e, 0xc3, 0xb8, 0x02, 0x00, 0x00, 0x00, 0x48, 0x0f, 0xba, 0xe8, 0x3f, 0x5f, 0x5e, 0xc3,
    0x90, 0x90, 0x90, 0x90 };
u8 o_ram_write[64] = { 0x56, 0x57, 0x4c, 0x89, 0xc8, 0x48, 0xc1, 0xe8, 0x09, 0x4c, 0x01, 0xc0, 0x72, 0x21, 0x48, 0x3b, 0x41,
    0x38, 0x77, 0x1b, 0x49, 0xc1, 0xe0, 0x09, 0x48, 0x8b, 0x79, 0x30, 0x4c, 0x01, 0xc7, 0x48, 0x8b, 0x74, 0x24, 0x38, 0x4c, 0x89,
    0xc9, 0xfc, 0xf3, 0xa4, 0x31, 0xc0, 0x5f, 0x5e, 0xc3, 0xb8, 0x02, 0x00, 0x00, 0x00, 0x48, 0x0f, 0xba, 0xe8, 0x3f, 0x5f, 0x5e,
    0xc3, 0x90, 0x90, 0x90, 0x90 };
u8 o_ram_fine[3] = { 0x31, 0xc0, 0xc3 };                   // "nothing to do": say 0
// The note about this disk, in one page of memory. The firmware reads its first 48 bytes (which functions there are). Behind them
// the two pieces find where the memory is, and how many blocks it has. Then: the medium, the way to it, and the code.
enum { RAM_AT = 48, RAM_MANY = 56, RAM_MEDIA = 128, RAM_WAY = 192, RAM_CODE = 256, RAM_SIZE = 4096 };
// ram_empty: write an empty file system into it, of the older kind (FAT16): one block in front, the list of pieces twice, the
// first folder with room for 512 names, and then the pieces ("each" blocks in one).
void ram_empty(u8 *b, u64 blocks, u64 each)
{
    u64 p = (u64)b; u64 list_ = (blocks / each * 2 + 511) / 512; fill(b, 0, (1 + 2 * list_ + 32) * 512);
    b[0] = 0xeb; b[1] = 0x3c; b[2] = 0x90; copy(b + 3, (u8 *)"MSDOS5.0", 8); put16(p + 11, 512); b[13] = (u8)each;
    put16(p + 14, 1); b[16] = 2; put16(p + 17, 512); b[21] = 0xf8; put16(p + 22, list_); put16(p + 24, 63); put16(p + 26, 255);
    put32(p + 32, blocks); b[36] = 0x80; b[38] = 0x29; put32(p + 39, 0x601e6); copy(b + 43, (u8 *)"GOLEM PC   ", 11);
    copy(b + 54, (u8 *)"FAT16   ", 8); put16(p + 510, 0xaa55);
    put32(p + 512, 0xfffffff8); put32(p + 512 + list_ * 512, 0xfffffff8);
}
// home_memory: make such a disk, and tell the firmware. The answer: its name there. 0 = it doesn't work.
u64 home_memory()
{
    u64 blocks = 131072; u8 *b = take(blocks * 512); if (!b) { blocks = 65536; b = take(blocks * 512); }
    u64 r = 0; if (!b || ask(boot, 64, 1, RAM_SIZE, (u64)&r, 0, 0, 0)) { give(b); return 0; }      // (memory that may be run)
    u8 *n = (u8 *)r; fill(n, 0, RAM_SIZE); ram_empty(b, blocks, blocks / 32768);
    copy(n + RAM_CODE, o_ram_read, 64); copy(n + RAM_CODE + 64, o_ram_write, 64); copy(n + RAM_CODE + 128, o_ram_fine, 3);
    // its version, the medium, and its functions: begin anew, read, write, "is it written?"
    put64(r, 0x10000); put64(r + 8, r + RAM_MEDIA); put64(r + 16, r + RAM_CODE + 128); put64(r + 24, r + RAM_CODE);
    put64(r + 32, r + RAM_CODE + 64); put64(r + 40, r + RAM_CODE + 128); put64(r + RAM_AT, (u64)b); put64(r + RAM_MANY, blocks);
    // the medium: number 1; it's in; it counts as a part, so nobody takes it for a disk; 512 bytes in a block; its last block
    u8 *m = n + RAM_MEDIA; put32((u64)m, 1); m[5] = 1; m[6] = 1; put32((u64)m + 12, 512); put64((u64)m + 24, blocks - 1);
    // the way to it: one step, "a maker's own thing" with a long number, and the end
    u8 *w = n + RAM_WAY; w[0] = 1; w[1] = 4; w[2] = 20; copy(w + 4, (u8 *)"GOLEM-6-MEMORY-1", 16); w[20] = 0x7f; w[21] = 0xff;
    w[22] = 4; u64 handle = 0;
    if (ask(boot, 328, (u64)&handle, (u64)name_disk, r, (u64)name_way, (u64)w, 0)) { give(b); give(n); return 0; }
    ask(boot, 264, handle, 0, 0, 1, 0, 0); return handle;
}

// home_folder: make a folder in the place, if it isn't there.
void home_folder(u8 *name) { u64 f = open_in(root_pc, name, 3, 1, 1); if (f) close(f); }
// home_begin: is this such a pendrive? Then find the place, make the folders there, and leave its name in the ears. The first
// Golem does it, and hands over to the newest one, which finds it done.
void home_begin()
{
    if (!ears || on_disk()) return;
    u64 f = open_in(root, home_mark(), 1, 0, 0); if (!f) return;
    close(f); if (root_pc) return;
    u64 kind = PC_DISK; u64 h = home_look(); if (!h) { home_wake(); h = home_look(); }
    if (!h) { kind = PC_MEMORY; h = home_memory(); }
    root_pc = part_top(h);
    if (!root_pc) {
        show_line((u8 *)"This PC has no place for Golem, and not enough memory to make one."); return;
    }
    put64(ears + EAR_PC, h); put64(ears + EAR_PC_KIND, kind); ask(boot, 256, 60, 0x10000, 0, 0, 0, 0);
    home_folder((u8 *)"extensions"); home_folder((u8 *)"tasks"); home_folder((u8 *)"reports"); home_folder((u8 *)"pendrive");
    for (u64 i = 0; i < PROGRAMS; i++) {                   // (the second: route_trial, golem/files.c)
        home_folder(program(i)); u8 t[60]; t[0] = 0; add(t, (u8 *)"pendrive\\"); add(t, program(i)); home_folder(t);
    }
}
// home_in_memory: is everything of yours only in this PC's memory?
u64 home_in_memory() { return root_pc && get64(ears + EAR_PC_KIND) == PC_MEMORY; }
// home_tell: a line about it on Lantern's first page, but only if something would be lost.
void home_tell()
{
    if (home_in_memory()) show_line((u8 *)"This PC has no place for Golem. So what you write is only in its memory, and gone when it's switched off. To keep a text, copy it onto a second pendrive: copy NAME 3:\\NAME");
}

// stick_reads: does the firmware say that the pendrive can only be read? This only looks.
u64 stick_reads()
{
    u8 size[8]; put64((u64)size, 1200);
    return root_pc && !ask(root, 64, root, (u64)name_file_room, (u64)size, (u64)info, 0, 0) && info[8];
}
// stick_locked: is the pendrive locked by its switch? The surest way to know is to try. (Only asked for a pendrive that has
// nothing but Golem on it: on any other every note would fail long before.)
u64 stick_locked()
{
    if (!root_pc) return 0;
    u64 f = open_in(root, (u8 *)"update\\lock-try", 3, 1, 0); if (!f) return 1;
    u8 n[8]; put64((u64)n, 1); u64 bad = ask(f, 40, f, (u64)n, (u64)n, 0, 0, 0);
    if (ask(f, 80, f, 0, 0, 0, 0, 0)) bad = 1;
    ask(f, 24, f, 0, 0, 0, 0, 0); return bad != 0;
}
// stick_says: say that it's locked, and what to do. "what": who wanted to write.
void stick_says(u8 *what)
{
    show(what); show_line((u8 *)": LOCKED. The pendrive's switch is on, so nothing was changed.");
    show_line((u8 *)"To unlock it: type off, pull the pendrive out, move its switch, put it in, and switch the PC on again.");
}
// home_info: for the command info: where Golem lives, and where your files are.
void home_info()
{
    if (!root_pc) return;
    show((u8 *)"Golem lives on its own pendrive"); if (stick_reads()) show((u8 *)" (locked)");
    show((u8 *)", your files "); if (home_in_memory()) show_line((u8 *)"only in this PC's memory, until it's switched off");
    else show_line((u8 *)"on the disk inside this PC");
}
