// mantle/watch/table.c: the list of what a room changed on its disk: how it lies in memory
// (Mantle fills it, mantle/watch/; the page WATCH of Eye shows it, eye/pages/watch.c.)
//
// WHAT DID A PROGRAM DO IN THE ROOM? Its disk tells it, from outside: Golem still has the disk as it was when the room started,
// and it has the disk as the room sees it now. What is different between the two, the room has changed. Nobody inside can hide
// that, because nobody inside is asked.
//
// ONE ROW is one thing that is different: a file that is new, gone, changed, or has another name; a program that was started; or
// a place where the PC looks first when it's switched on.
//
// THREE SHELVES, so that nobody can push out what counts by making thousands of files: what runs by itself at the start of the
// PC; programs; everything else. What no longer fits onto a shelf is counted, and the page says so.
//
// THE SUM ALWAYS FITS: every piece of 512 bytes that is different belongs to exactly one: a row's file, the file system's own
// lists, the start of the disk, or "no file". So if something was written that no file explains, it stands there as a number.
//
// It's only in memory, and only the last look. Its place stands in the ears (EAR_WATCH), so Eye finds it.
enum { W_MARK = 0, W_STATE = 8, W_WHEN = 16, W_KIND = 24, W_TOLD = 32, W_MANY = 40, W_LOST = 64, W_SUMS = 88, W_ALL_ = 128, W_ODD = 136,
    W_ROOM = 144, W_DISK = 176, W_PARTS = 240, W_ROWS = 256, W_MARK_IS = 0x31484354415754 };
//   0 a mark   8 how the look ended, below   16 when (ear_now)   24 which file systems it could read (bits: 1 NTFS, 2 FAT, 4 one
//   it doesn't know, 8 ext, 16 Linux' journal is still open)   32 1 = the room was over, and this was its end   40 rows on each of the three shelves   64 what didn't fit,
//   for each shelf   88 four sums, in pieces of 512 bytes: files, the file system's own, the start, no file   128 all that is
//   different   136 places that make no sense (damaged, or made wrong on purpose)   144 the room   176 its disk   240 partitions
enum { WS_NONE = 0, WS_DONE = 1, WS_NO_BEFORE = 2, WS_NO_MEMORY = 3, WS_UNREADABLE = 4, WS_STRANGE = 5, WS_STOPPED = 6, WS_NO_DISK = 7,
    WS_BUSY = 8 };
//   0 nothing was looked at   1 all of it   2 a disk that is made anew each time: there's no "before"   3 not enough memory
//   4 the disk's file can't be read   5 so wrong that it would take for ever   6 you pressed Esc   7 the room has no disk   8 in the middle
enum { WR_KIND = 0, WR_FLAGS = 8, WR_WAS = 16, WR_NOW = 24, WR_WROTE = 32, WR_ID = 40, WR_PATH = 48, WR_OLD = 256, WR_SIZE = 464,
    WR_LETTERS = 207 };
//   0 what happened   8 see below   16, 24 how long the file was, and is   32 how many pieces of 512 bytes are different in it
//   40 its number in the file system   48 its path   256 its path before, if it has another one now
enum { WK_NEW = 1, WK_GONE = 2, WK_CHANGED = 3, WK_MOVED = 4, WK_DATES = 5, WK_RAN = 6, WK_START = 7, WK_RIGHTS = 8 };
//   5 only its dates were set to something else   6 a program was started (Windows writes that down by itself)   7 no file: the
//   start of the disk, or of a partition   8 only who may do what with it, or whose it is
enum { WF_START = 1, WF_PROGRAM = 2, WF_HIDDEN = 4, WF_FOLDER = 8, WF_MASKED = 16 };
//   1 it's looked at when the PC starts   2 a program   4 something hangs on it that no folder shows (a second stream)
//   8 a folder   16 a program that calls itself something else
enum { W_SHELVES = 3, W_FIRST = 512, W_SECOND = 1024, W_THIRD = 2560, W_MOST = 4096, W_SIZE = 256 + 4096 * 464 };

// watch_first: where a shelf begins.   watch_room: how many rows it has.
u64 watch_first(u64 shelf) { if (!shelf) return 0; if (shelf == 1) return W_FIRST; return W_FIRST + W_SECOND; }
// watch_room: how many rows this shelf has room for.
u64 watch_room(u64 shelf) { if (!shelf) return W_FIRST; if (shelf == 1) return W_SECOND; return W_THIRD; }
// watch_row: where row number i of a shelf is.
u64 watch_row(u64 table, u64 shelf, u64 i) { return table + W_ROWS + (watch_first(shelf) + i) * WR_SIZE; }
// watch_table: where the table is. 0 = nobody has looked yet.
u64 watch_table()
{
    if (!ears) return 0;
    u64 t = get64(ears + EAR_WATCH); if (!t || get64(t + W_MARK) != W_MARK_IS) return 0;
    return t;
}
// watch_many: how many rows are on this shelf. (Never more than it can have, whatever stands there.)
u64 watch_many(u64 table, u64 shelf)
{
    u64 n = get64(table + W_MANY + shelf * 8); if (n > watch_room(shelf)) return watch_room(shelf); return n;
}
// watch_wish: is the setting on?
u64 watch_wish()
{
    u8 *t = read_file(wish_file()); u64 on = wish(t, (u8 *)"watch-rooms", 0, 0, 1); give(t); return on;
}
// watch_fits: do the four sums give all that is different? If not, something is wrong here, and the page has to say so.
u64 watch_fits(u64 table)
{
    u64 n = 0; for (u64 i = 0; i < 4; i++) n = n + get64(table + W_SUMS + i * 8); return n == get64(table + W_ALL_);
}
// watch_did: what happened, in a word.
u8 *watch_did(u64 row)
{
    u64 k = get64(row + WR_KIND);
    if (k == WK_NEW) return (u8 *)"new";
    if (k == WK_GONE) return (u8 *)"gone";
    if (k == WK_CHANGED) return (u8 *)"changed";
    if (k == WK_MOVED) return (u8 *)"renamed";
    if (k == WK_DATES) return (u8 *)"new dates";
    if (k == WK_RIGHTS) return (u8 *)"new rights";
    if (k == WK_RAN) return (u8 *)"started";
    return (u8 *)"written";
}
// watch_how: how the look ended, in a sentence. 0 = all is well.
u8 *watch_how(u64 table)
{
    u64 s = get64(table + W_STATE); if (s == WS_DONE) return 0;
    if (s == WS_NO_BEFORE) return (u8 *)"Golem makes this room's disk anew each time, so there is nothing to compare it with.";
    if (s == WS_NO_MEMORY) return (u8 *)"There wasn't enough memory for this look.";
    if (s == WS_UNREADABLE) return (u8 *)"The disk's file can't be read, so the look stopped in the middle.";
    if (s == WS_STRANGE) return (u8 *)"The lists on this disk go round in circles. Somebody may have done that on purpose. What was found up to there:";
    if (s == WS_STOPPED) return (u8 *)"You stopped the look. What was found up to there:";
    if (s == WS_NO_DISK) return (u8 *)"This room has no disk.";
    return (u8 *)"The look didn't come to its end.";
}
