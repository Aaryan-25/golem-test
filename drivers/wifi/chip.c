// drivers/wifi/chip.c: the Wi-Fi chip: waking it, putting it to sleep, and the file from its maker
// (It goes on in drivers/wifi/program.c, drivers/wifi/talk.c, drivers/wifi/wifi.c.)
//
// Wi-Fi, for Intel's chips; the one in the Dell is a 7265 (8086:095a). This script wakes it, gives it its maker's file, and talks
// to it. (drivers/wifi/networks.c, below it, lists the networks.)
//
// THE CHIP IS A SMALL COMPUTER OF ITS OWN, with a processor, memory and two radios. When it wakes up it knows nothing: its
// program has to be put into its memory first. Only Intel has that program, and only as a finished file ("closed code": nobody
// outside can read what it does). It is drivers/iwlwifi-7265D-29.ucode, unchanged, with its licence beside it. Everything on our
// side is open, and here.
// The places and the letters are from Intel's own open driver for Linux (iwlwifi).
//
// THE MAKER'S FILE is a row of pieces, each with a kind and a length. Two of the kinds are programs: 20 is the one that measures
// the radio, 19 is the one that works afterwards. Each program is three blocks, with the place in the chip's memory where they
// belong.
//
// TALKING goes through our memory: we write a LETTER into it and tell the chip a new one is there; it fetches it by itself. Its
// answers, and everything it hears, it puts into 256 small boxes in our memory, one after another, and writes down which one was
// the last. So the chip reads and writes our memory by itself: all of that lies in one block that belongs to it, and before the
// block is given back the chip has to say that it has stopped. If it doesn't say so, the block stays its own until the next
// start.
//
// WHAT CAN GO WRONG: while we try, a note lies on the pendrive (golem\wifi-trying), and the PC's alarm clock runs. If everything
// freezes, the PC restarts by itself, and the next try sees the note.
//
// Typing it:  wifi         is the chip there, does it wake up?      wifi file    fetch the maker's file (once)
//             wifi start   start its program, read its address      wifi list    the networks around      wifi again    after a freeze: it may be tried again

// The chip's places. The first ones always answer, the others only when its clock runs.
enum { WF_READY = 0, WF_GATHER = 4, WF_NEWS = 8, WF_CALLS = 12, WF_ROWS = 16, WF_RESET = 0x20, WF_POWER = 0x24, WF_WHO = 0x28,
    WF_CABLE = 0x3c, WF_SAY_CLEAR = 0x5c, WF_RADIO = 0x9c, WF_SHADOW = 0xa8, WF_HABITS = 0x100, WF_WAITING = 0x240 };
enum { WF_IS_READY = 0x400000, WF_PREPARE = 0x8000000, WF_CLOCK = 1, WF_START = 4, WF_STAY = 8, WF_DOZING = 16,
    WF_ALLOWED = 0x8000000 };
// news: its program stopped, or its memory reader did; a block of the program has arrived
enum { WF_BROKE = 0x22000000, WF_BLOCK_IN = 0x8000000 };
// its memory, its inner places, and "so many letters are there"
enum { WF_MEMORY_AT = 0x410, WF_MEMORY = 0x418, WF_IN_PUT_AT = 0x444, WF_IN_GET_AT = 0x448, WF_IN_PUT = 0x44c, WF_IN_GET = 0x450,
    WF_LETTERS = 0x460 };
enum { WF_KIND_WORKS = 19, WF_KIND_MEASURES = 20, WF_KIND_ASKS = 22, WF_KIND_PARTS = 23 };      // pieces of the maker's file
// Our block of memory. The chip gets every one of these addresses.
// (behind the boxes: drivers/wifi/air.c)
enum { WB_BLOCK = 0, WB_LIST = 0x20000, WB_LAST = 0x20400, WB_WARM = 0x21000, WB_LETTERS = 0x22000, WB_EMPTY = 0x2a000,
    WB_COUNTS = 0x32000, WB_TEXTS = 0x37000, WB_BOXES = 0x60000, WB_BOXES_END = 0x160000, WB_ALL = 0x180000 };

u64 wf_chip, wf_block, wf_was, wf_line_was;                // the chip; our memory; what the firmware had allowed it
u64 wf_box, wf_in, wf_open;                                // which box we read next, how far we are in it, and whether it is open
u64 wf_letters, wf_size;                                   // letters sent so far; how long the last message is
u64 wf_new;                                                // what the chip said its version is
u64 wf_diary;                                              // where in its memory its program notes why it stopped
u8 *wf_why;                                                // what went wrong, in words
u8 wf_address[8];                                          // its own address: six numbers, no other chip on earth has the same
u8 *wf_file; u64 wf_file_size;
u8 *wf_calib; u64 wf_calib_size;                           // what it found out about its radio
enum { WF_CALIB_ROOM = 65536 };

// wf_get: read from the Wi-Fi chip.
u64 wf_get(u64 at) { return chip_read(wf_chip, 0, at); }
// wf_put: write to it.
void wf_put(u64 at, u64 n) { chip_write(wf_chip, 0, at, n); }
// wf_on: switch these bits on.
void wf_on(u64 at, u64 bits) { wf_put(at, wf_get(at) | bits); }
// wf_off: switch them off.
void wf_off(u64 at, u64 bits) { wf_put(at, wf_get(at) & (0xffffffff - bits)); }
// wf_rest: wait so many millionths of a second.
void wf_rest(u64 us) { ask(boot, 248, us, 0, 0, 0, 0, 0); }
// wf_wait: until this bit is there, at most so many thousandths of a second. (All bits 1 = nobody is there any more.)
u64 wf_wait(u64 at, u64 bit, u64 most)
{
    for (u64 i = 0; i <= most * 10; i++) {
        u64 n = wf_get(at); if (chip_no || n == 0xffffffff) return 0; if (n & bit) return 1; wf_rest(100);
    }
    return 0;
}
// wf_owned: there's a second little computer in the PC that may be using the chip. We ask for it, and it's ours when the bit
// "ready" stays.
u64 wf_owned()
{
    wf_on(WF_READY, WF_IS_READY); if (wf_wait(WF_READY, WF_IS_READY, 1)) return 1;
    for (u64 i = 0; i < 10; i++) {
        wf_on(WF_READY, WF_PREPARE); pause(15); wf_on(WF_READY, WF_IS_READY); if (wf_wait(WF_READY, WF_IS_READY, 1)) return 1;
    }
    return 0;
}
// The inner places can't be reached directly: write the number into one place, and the value goes through another. (3 << 24 = all
// four bytes.)
// wf_in_get: read one of the chip's inner places.   wf_in_put: write into one.
u64 wf_in_get(u64 at) { wf_put(WF_IN_GET_AT, (at & 0xfffff) | 0x3000000); return wf_get(WF_IN_GET); }
// wf_in_put: write to one of its inner places: first say which, then what.
void wf_in_put(u64 at, u64 n) { wf_put(WF_IN_PUT_AT, (at & 0xfffff) | 0x3000000); wf_put(WF_IN_PUT, n); }

// ---- Waking it, and putting it to sleep

// wf_wake: from fast asleep to "its clock runs". 1 = it does.
u64 wf_wake()
{
    // four habits that Intel switches off or on because chips stumbled over them
    wf_on(WF_HABITS, 0x20800000); wf_on(WF_WAITING, 0xffff0000); wf_on(WF_READY, 0x80000); wf_on(WF_CABLE, 2);
    wf_on(WF_POWER, WF_START); if (!wf_wait(WF_POWER, WF_CLOCK, 30)) { wf_why = (u8 *)"its clock doesn't start"; return 0; }
    wf_on(WF_POWER, WF_STAY);                              // and it may not doze while we talk to it
    for (u64 i = 0; (wf_get(WF_POWER) & (WF_CLOCK | WF_DOZING)) != WF_CLOCK; i++) {
        if (i > 150) { wf_why = (u8 *)"it goes on dozing"; return 0; } wf_rest(100);
    }
    wf_in_put(0x3004, 0x200); wf_rest(20);                 // its memory reader gets a clock too
    wf_in_put(0x3010, wf_in_get(0x3010) | 0x800); wf_in_put(0x301c, 0x10000000); return 1;
}
// wf_fresh: everything in it forgotten, as if the PC had just been switched on.
u64 wf_fresh()
{
    wf_on(WF_RESET, 0x80); pause(6); if (wf_owned()) return 1; wf_why = (u8 *)"it doesn't answer after its restart"; return 0;
}

// wf_stop: it may not touch our memory any more. 1 = it says it doesn't.
u64 wf_stop()
{
    wf_put(WF_CALLS, 0);
    if (wf_get(WF_POWER) & WF_CLOCK) {
        wf_in_put(0xa02c10, 0); for (u64 i = 0; i < 8; i++) wf_put(0x1d00 + i * 32, 0);      // no more letters
        // and no more boxes
        wf_wait(0x1eb0, 0xff0000, 5); wf_put(0x1c00, 0); wf_wait(0x1c44, 0x1000000, 5); wf_in_put(0x3008, 0x200);
    }
    wf_off(WF_POWER, WF_STAY); wf_on(WF_RESET, 0x200); u64 stopped = wf_wait(WF_RESET, 0x100, 5);
    wf_on(WF_RESET, 0x80); pause(6); wf_off(WF_POWER, WF_START); return stopped;
}

// ---- The maker's file

// wf_name: the file with the chip's own program. It comes from Intel, and has to be given to the chip after each start.
u8 *wf_name() { return (u8 *)"drivers\\iwlwifi-7265D-29.ucode"; }
// Its fingerprint (SHA-256). Closed code has to be exactly the file that Intel gave out, not one letter else.
u8 wf_print[32] = { 0xc5, 0x2b, 0xca, 0xa0, 0x59, 0x5f, 0x64, 0xd5, 0xfb, 0x32, 0xb7, 0xdb, 0x3d, 0xd4, 0xb8, 0x32, 0xea, 0x7b,
    0xf7, 0x8f, 0x10, 0x37, 0xbc, 0xaf, 0xc1, 0x9d, 0x9c, 0x0f, 0x5c, 0x5c, 0x61, 0x7e };
// wf_real: is this file exactly the one that Intel gave out?
u64 wf_real(u8 *p, u64 n) { u8 h[32]; sha256(h, p, n); return same_bytes(h, wf_print, 32); }

// wf_need_file: the maker's file into memory; from the pendrive, or the first time from GitHub, and then it stays on the
// pendrive. 1 = it's there, and it's the right one.
u64 wf_need_file()
{
    if (wf_file) return 1;
    wf_file = read_file(wf_name()); wf_file_size = file_size; if (wf_file && wf_real(wf_file, wf_file_size)) return 1;
    give(wf_file); wf_file = 0;
    show_line((u8 *)"The chip's program isn't on the pendrive yet. Fetching it (1 MB, only once) ...");
    if (!github((u8 *)"GET", golem_repo(), (u8 *)"drivers/iwlwifi-7265D-29.ucode?ref=main", (u8 *)".raw", 0, 0)) {
        wf_why = (u8 *)"its program couldn't be fetched"; return 0;
    }
    if (!wf_real(answer, answer_size)) { wf_why = (u8 *)"what came isn't Intel's file"; return 0; }
    make_folder((u8 *)"drivers");
    if (!write_file(wf_name(), answer, answer_size)) show_line((u8 *)"(it couldn't be kept on the pendrive)");
    wf_file = take(answer_size); if (!wf_file) { wf_why = (u8 *)"there isn't enough memory"; return 0; }
    copy(wf_file, answer, answer_size); wf_file_size = answer_size; return 1;
}
// wf_piece: piece number i of this kind: where its content begins. 0 = there are no more. Its length is left in wf_piece_size.
// (The file's own top part is 88 bytes.)
u64 wf_piece_size;
u64 wf_piece(u64 kind, u64 i)
{
    u64 p = (u64)wf_file + 88; u64 end = (u64)wf_file + wf_file_size;
    while (p + 8 <= end) {
        u64 n = get32(p + 4); if (n > end - p - 8) return 0;
        if (get32(p) == kind) { if (!i) { wf_piece_size = n; return p + 8; } i--; }
        p = p + 8 + (n + 3) / 4 * 4;
    }
    return 0;
}
