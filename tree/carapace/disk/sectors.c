// carapace/disk/sectors.c: reading and writing a disk by its numbers, and the checks on it
// (It goes on in carapace/disk/parts.c, carapace/disk/look.c, carapace/disk/fat.c, carapace/disk/part.c.)
//
// A second part on the pendrive, for big disks and saves
//
// Golem's part is only 64 MB, but the pendrive has 64 GB. This makes a second part out of the empty rest. Mantle keeps big disks
// and saves there: 2:\mantle\disks and 2:\mantle\saves.
//   part look      only reads: what is on the pendrive, and could a second part be made?
//   part make      makes it, after you typed yes. Not from inside a task.
//
// WHY FAT32, and not something of our own: the firmware can read and write it by itself, so Golem and Mantle need no new code to
// use it, and every other PC can put a disk onto it. One file can have up to 4 GB; for a bigger disk something else would be
// needed one day.
//
// HOW A PENDRIVE IS DIVIDED (the kind is called GPT; a block is 512 bytes):
//   block 0              a note for old PCs: "all of this belongs to GPT"
//   block 1              the head: where the list is, where the second head is, and checksums of both
//   blocks 2 to 33       the list: 128 rows of 128 bytes, one for each part
//   ...                  the parts
//   the last 33 blocks   the same list and a second head, in case the first ones get damaged
// Golem's image has only 66 MB, so there the second head lies at 66 MB, and not at the real end of the pendrive. Here it moves to
// the real end.
//
// THE POWER MAY GO AT ANY MOMENT, and Golem has to start afterwards. So the order is:
//   1. The first and the last 34 blocks, and the old second list, are kept as files (golem\parts-DATE-...), and read back.
//   2. The new part is filled in: an empty FAT32. Nobody knows of it yet, so if it stops here, nothing has happened.
//   3. The new list and the second head, at the real end. The first head doesn't know of them yet. (The old ones, at 66 MB, stay.)
//   4. Now the front. If the list in blocks 2 to 33 were simply overwritten, there'd be a moment when it doesn't fit its checksum. So the new list is first written to a free place behind
//      Golem's part. Then the head, ONE block, says "the list is there now". Before that block the old list counts, after it the new one, and never none.
//   5. Then the list is written to its usual place, blocks 2 to 33, which nobody reads at that moment, and once more one single block, the head, says "it's here".
// SOME TOOLS LAY THE LISTS DIFFERENTLY (the owner's own pendrive, 24 Dec; Rufus wrote it, it seems): the first list lies at 2016
// to 2047, right before Golem's part, and the second head is at the real end already. So the first list may be anywhere from
// block 2 to right before Golem's part, and it stays at its place. And when the second head is at the end already, step 3 would
// write over the spare list that still counts. So before it there's step 2b: the new list AND a second head for it go to the free
// place behind Golem's part, and then block 1, ONE block, says "both are there now".
// Only then the end is written, which nobody needs at that moment. At every moment block 1 leads to two good lists that say the
// same; and whenever block 1 itself is written, the end is good.
// The note for old PCs, block 0, stays as it is. It says how big the pendrive is, and there it still says 66 MB; Linux' tools
// remark on that, but nobody minds. Putting it right would be the only write here that nothing can mend: there's no spare one,
// and if just that block got damaged by a power cut, the PC wouldn't start from the pendrive any more (tried: test/part/cuts.py).
// Every block is read back. If one isn't as it should be, it stops there: also then Golem still starts.
//
// WHICH PENDRIVE? Only the one Golem was started from can be meant. The firmware says from which part it loaded Golem, and the
// "way" to it (golem/files.c): the USB socket, and then the part. The same way without its last step is the pendrive as a whole.
// It has to hang at USB, it has to be one that can be pulled out, and it has to have Golem's own part on it, with the same long
// numbers. A disk inside the PC has another way, so it's never even looked at.

u64 pt_list;  // where the first list belongs: 2, or further behind, but before Golem's part
// counted in blocks: the list, the front, at most so many at once, 1 MB, and the smallest second part (512 MB)
enum { PART_LIST = 32, PART_FRONT = 34, PART_PIECE = 128, PART_MB = 2048, PART_LEAST = 1048576, PART_BLOCK = 512,
    PART_ROW = 128 };
u64 pt_disk, pt_media, pt_last;  // the pendrive as a whole: the firmware's name for it, its number, its last block
u64 pt_first, pt_end, pt_row;                              // Golem's part: its first and last block, and its row in the list
u64 pt_step;                                               // the last step of the way to it (golem/files.c: way_is_part)
u64 pt_old, pt_spare;                                      // where the second head is now, and where its list begins
u64 pt_new, pt_new_end;                                    // the new part: its first and last block
u64 pt_state;                                              // what we found: see here
// nothing can be done; it can be made; it was made, but the last step is missing; it's there and finished
enum { PART_NONE = 0, PART_CAN = 1, PART_HALF = 2, PART_THERE = 3 };
u8 *pt_front;                                              // the first 34 blocks, as they are
u8 *pt_box;                                                // 64 KB for reading and writing
u8 *pt_kept;                                               // the first 34 blocks, as they were when you were asked

// check32: the checksum GPT wants (CRC32). Every bit that goes in changes about half of the 32 bits of the answer, so nearly no
// mistake stays unseen. The list has the answer for each of the 256 bytes.
u64 *check_list;
// check32_on: go on with a checksum when the bytes come in pieces. The list of 256 answers is worked out the first time.
u64 check32_on(u64 c, u8 *p, u64 n)
{
    if (!check_list) {
        check_list = (u64 *)take(2048); if (!check_list) return 0;
        for (u64 i = 0; i < 256; i++) {
            u64 x = i;
            for (u64 k = 0; k < 8; k++) {
                u64 low = x & 1; x = x >> 1;
                if (low) x = x ^ 0xedb88320;
            }
            check_list[i] = x;
        }
    }
    for (u64 i = 0; i < n; i++) c = check_list[(c ^ p[i]) & 255] ^ c >> 8;
    return c;
}
// check32: the checksum (CRC-32) that lists of parts carry, over n bytes in one go.
u64 check32(u8 *p, u64 n) { return check32_on(0xffffffff, p, n) ^ 0xffffffff; }

// part_size: show so many blocks as MB, or as GB when it's much.
void part_size(u64 blocks)
{
    u64 mb = blocks / 2048;
    if (mb < 10240) {
        show_number(mb); show((u8 *)" MB");
    } else {
        show_number(mb / 1024); show((u8 *)" GB");
    }
}
// part_read: read blocks from the pendrive, in pieces that fit into our box. 0 = the pendrive said no, or it would be beyond the
// end.
u64 part_read(u64 block, u8 *to, u64 n)
{
    while (n) {
        u64 k = n; if (k > PART_PIECE) k = PART_PIECE;
        if (block > pt_last || k > pt_last + 1 - block
            || ask(pt_disk, 24, pt_disk, pt_media, block, k * PART_BLOCK, (u64)pt_box, 0)) return 0;
        copy(to, pt_box, k * PART_BLOCK); to = to + k * PART_BLOCK; block = block + k; n = n - k;
    }
    return 1;
}
// part_write: the only place here that writes past the files. One piece of at most 64 KB, and it's read back at once. It refuses
// to touch Golem's part, whatever it's told.
u8 *part_back;
u64 part_write(u64 block, u8 *from, u64 n)
{
    if (!n || n > PART_PIECE || block > pt_last || n > pt_last + 1 - block) return 0;
    if (block <= pt_end && (block != 1 || n != 1)) {
        // behind Golem's part, or the head (block 1), or the first list at its place. Nowhere else
        if (pt_list < 2 || pt_list + PART_LIST > pt_first || block < pt_list || block + n > pt_list + PART_LIST) return 0;
    }
    copy(pt_box, from, n * PART_BLOCK); if (ask(pt_disk, 32, pt_disk, pt_media, block, n * PART_BLOCK, (u64)pt_box, 0)) return 0;
    return part_read(block, part_back, n) && same_bytes(part_back, from, n * PART_BLOCK);
}
// part_write_each: the same, one block after the other: for the lists, where the order counts.   part_settled: "is all of it
// really written?"
u64 part_write_each(u64 block, u8 *from, u64 n)
{
    for (u64 i = 0; i < n; i++) if (!part_write(block + i, from + i * PART_BLOCK, 1)) return 0;
    return 1;
}
// part_settled: tell the pendrive to really write what it still holds back.
u64 part_settled() { return ask(pt_disk, 40, pt_disk, 0, 0, 0, 0, 0) == 0; }
