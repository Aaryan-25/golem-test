// mantle/drives/ide.c: the room's disk chip: its doors, and what it answers
// (It goes on in mantle/drives/carry.c, mantle/drives/orders.c, mantle/drives/cd.c.)
//
// The old IDE chip (ports 1f0 to 1f7, 3f6, 170 to 177, 376; lines 14 and 15): for systems that don't ask the BIOS
//
// A system like Linux or Windows only asks the BIOS at its start. After that it talks to the disk's chip itself. In a PC that is
// IDE (its other names: ATA, and ATAPI for CDs).
// There are two cables, and two drives can hang on each. Here:
//   first cable   (ports 1f0 to 1f7 and 3f6, line 14):  the room's disk, and as the second drive a shared folder, if the room has one
//   second cable  (ports 170 to 177 and 376, line 15):  the CD
// The disks themselves are in mantle/drives/disk.c. A floppy doesn't hang here: that has another chip, and only the BIOS knows
// it.
//
// HOW A SYSTEM READS A SECTOR: it puts the wish into the doors, one byte each: how many (door 2), which one (3, 4, 5, and a bit
// of 6), and which drive (6). Then the order goes into door 7. The chip pulls its line: "ready". Now the bytes come out of door
// 0, two or four at a time. Writing is the same the other way round. Door 7 always says how it stands:
//   128 I'm busy   64 I'm awake   16 I'm there   8 bytes are waiting (or wanted)   1 something went wrong, and door 1 says what
// THE QUICK WAY (its name is DMA). Newer chips put the bytes into the memory by themselves. The system writes a list, "so many
// bytes to this place, so many to that one", tells the chip where the list lies, gives the order, and says "go". One interrupt at
// the end, instead of one for every few sectors. For that the chip has 8 doors more for each cable, from c000 on
// (mantle/chips/pci.c says where):
//   0 go (1), and in which direction (8 = into the memory)   2 how it stands: 1 at work, 2 something went wrong, 4 done   4 to 7 where the list lies
// The places on the list come from the room, so each one is looked at before anything goes there: the room's own memory, or
// nothing. The CD knows this way too: then the packet itself goes through door 0, and what it asks for goes into the memory.
//
// THE CD understands other orders: twelve bytes, sent through door 0 after the order a0 ("a packet is coming").
//
// WHAT THE ROOM MAY DO WRONG: anything. Each number of a sector is looked at before each piece (drive_there), and door 0 can only
// reach the box of 8192 bytes for this cable.
//
// All of it lies in the extra memory at X_IDE, 32 KB for each cable: first these numbers, then the box, then what the CD answers:
// the doors
enum { I_FEATURE = 0, I_COUNT = 8, I_LOW = 16, I_MID = 24, I_HIGH = 32, I_DRIVE = 40, I_STATUS = 48, I_ERROR = 56, I_CONTROL = 64,
       // the line is pulled; 1 = just switched on, 2 = just restarted: the doors say which kind of drive it is
       I_WAITS = 72, I_NEW = 80,
       // what goes through door 0 now: how far in the box, where the box ends, the next sector, how many are left, how many at a
       // time
       I_DOES = 88, I_AT = 96, I_END = 104, I_FIRST = 112, I_LEFT = 120, I_BLOCK = 128,
       // for the CD: do the bytes come from the CD (0) or from an answer (1); how many bytes the system wants at a time; what
       // went wrong last
       I_FROM = 136, I_LIMIT = 144, I_SENSE = 152,
       // for each of the two drives: sectors at a time for the "many" orders; and how it counts heads and sectors in the oldest
       // way. And the doors of the quick way; and does this packet want it?
       I_MANY = 160, I_HEADS = 176, I_RING = 192, I_GO = 208, I_STANDS = 216, I_LIST = 224, I_QUICK = 232,
       // on the CD's cable: 1 = there's a drive, even when it's empty; 1 = the CD was changed, and the room hasn't heard of it
       I_THERE = 240, I_CHANGED = 248,
       // the quick way, when it's too much for one go (mantle/drives/carry.c): 1 = it's in the middle of it; where the list goes
       // on, how many of its lines are through, how much of the line it's at, and how many bytes in all
       I_FLIES = 256, I_NEXT = 264, I_LINES = 272, I_PART = 280, I_MOVED = 288,
       I_BOX = 4096, I_BOX_SIZE = 8192, I_ANSWER = 16384, I_SIZE = 32768 };
enum { DOES_NOTHING = 0, GIVES_BOX = 1, GIVES_DISK = 2, TAKES_DISK = 3, TAKES_PACKET = 4, GIVES_PACKET = 5, QUICK_READ = 6,
    QUICK_WRITE = 7 };
enum { S_FINE = 0x50, S_BYTES = 0x58, S_WRONG = 0x51, WRONG_ORDER = 4, WRONG_SECTOR = 16, WRONG_READ = 64 };
// ide: one of the numbers this chip remembers for a cable.   ide_put: change it.
u64 ide(u64 c, u64 at) { return get64(extra(X_IDE + c * I_SIZE + at)); }
// ide_put: write one of the numbers of a cable. There are two cables, with two disks each.
void ide_put(u64 c, u64 at, u64 v) { put64(extra(X_IDE + c * I_SIZE + at), v); }
// ide_box: the box through which data goes.
u8 *ide_box(u64 c) { return (u8 *)extra(X_IDE + c * I_SIZE + I_BOX); }
// ide_answer: the CD's answer.
u8 *ide_answer(u64 c) { return (u8 *)extra(X_IDE + c * I_SIZE + I_ANSWER); }

// WHICH DRIVE? ide_drive: the drive (mantle/drives/disk.c) at this end of this cable.   ide_now: the one the system has chosen.
// ide_drive: the drive at this end of this cable. NO_DRIVE = nothing hangs there. (A floppy never hangs on these cables.)
u64 ide_drive(u64 c, u64 second)
{
    u64 d = NO_DRIVE; if (!c) d = second; else if (!second) d = DRIVE_CD;
    // (an empty CD drive is a drive too: a room that may share has one, mantle/drives/given.c)
    if (d == DRIVE_CD && ide(1, I_THERE)) return d;
    if (d != NO_DRIVE && (!drive_(d, D_AT) || drive_(d, D_FLOPPY) == IS_FLOPPY)) d = NO_DRIVE;
    return d;
}
// ide_second: is the second disk on the cable meant?
u64 ide_second(u64 c) { return ide(c, I_DRIVE) >> 4 & 1; }
// ide_now: which of our disks that is.
u64 ide_now(u64 c) { return ide_drive(c, ide_second(c)); }
// ide_cable: which of the two cables does this port belong to? 0 = the first, 1 = the second.
u64 ide_cable(u64 port) { return port < 0x1f0 || port == 0x376; }
// ide_door: which of a cable's doors this port is.
u64 ide_door(u64 port) { if (port == 0x3f6 || port == 0x376) return 8; return port & 7; }
// ide_has: is this door one of mine? A cable with nothing on it isn't there at all: all ones, as at every empty port.
u64 pci_place(u64 which, u64 n); u64 pci_byte(u64 which, u64 at);      // further down: mantle/chips/pci.c
// is this one of the quick way's doors? 99 = no
// quick_door: is this port one of the quick way's doors, and which one? 99 = no.
u64 quick_door(u64 port)
{
    if (port < 0x1000) return 99;
    u64 p = pci_place(2, 4);
    if (!p || port < p || port >= p + 16) return 99;
    return port - p;
}
// ide_has: does this port belong to a disk?
u64 ide_has(u64 port)
{
    if (quick_door(port) < 16) return 1;
    if (!((port >= 0x1f0 && port <= 0x1f7) || port == 0x3f6 || (port >= 0x170 && port <= 0x177) || port == 0x376)) return 0;
    u64 c = ide_cable(port); return ide_drive(c, 0) != NO_DRIVE || ide_drive(c, 1) != NO_DRIVE;
}

// ide_line: "look at me", unless the system has said that it doesn't want to hear of it (bit 2 of door 8). Then it's remembered.
// (The quick way's chip notes each pull, whatever it was for: 4)
void ide_line(u64 c)
{
    ide_put(c, I_WAITS, 1);
    if (!(ide(c, I_CONTROL) & 2)) {
        ide_put(c, I_STANDS, ide(c, I_STANDS) | 4); pull(14 + c);
    }
}
// The three ends of an order: good; wrong; and "I put these numbers into the doors that say what a drive is" (a CD says eb14
// there, a disk 0).
// ide_done: the order is done, and all went well.
void ide_done(u64 c) { ide_put(c, I_DOES, DOES_NOTHING); ide_put(c, I_STATUS, S_FINE); ide_line(c); }
// ide_wrong: an order couldn't be done: say why.
void ide_wrong(u64 c, u64 why)
{
    ide_put(c, I_DOES, DOES_NOTHING); ide_put(c, I_STATUS, S_WRONG); ide_put(c, I_ERROR, why);
    ide_line(c);
}
// ide_says_kind: disk or CD? That can be seen from two numbers.
void ide_says_kind(u64 c)
{
    u64 d = ide_now(c); u64 kind = 0; if (d == DRIVE_CD) kind = 0xeb14;
    ide_put(c, I_COUNT, 1); ide_put(c, I_LOW, 1); ide_put(c, I_MID, kind & 255); ide_put(c, I_HIGH, kind >> 8);
}
// ide_settle: after switching on, the doors say of the drive that's chosen, what it is. That goes on until the first order.
void ide_settle(u64 c)
{
    u64 new_ = ide(c, I_NEW); if (!new_) return;
    ide_says_kind(c); ide_put(c, I_ERROR, 1); u64 s = S_FINE;
    if (new_ == 2 && ide_now(c) == DRIVE_CD) s = 0;
    ide_put(c, I_STATUS, s);
}

// THE DATA, DOOR 0.
// ide_fill: the next piece of the disk into the box.   ide_wants: the box is empty; the system may fill it.
void ide_fill(u64 c)
{
    u64 d = ide_now(c); u64 n = ide(c, I_LEFT); u64 first = ide(c, I_FIRST); if (n > ide(c, I_BLOCK)) n = ide(c, I_BLOCK);
    if (d == NO_DRIVE || d == DRIVE_CD || !n || n * SECTOR > I_BOX_SIZE || !drive_there(d, first, n)) {
        ide_wrong(c, WRONG_SECTOR);
        return;
    }
    // (a big disk comes from the pendrive, and that could be pulled out)
    cnt_[4]++; cnt_[5] += n; if (!drive_out(d, first * SECTOR, ide_box(c), n * SECTOR)) { ide_wrong(c, WRONG_READ); return; }
    ide_put(c, I_AT, 0); ide_put(c, I_END, n * SECTOR); ide_put(c, I_FIRST, first + n); ide_put(c, I_LEFT, ide(c, I_LEFT) - n);
    ide_put(c, I_DOES, GIVES_DISK); ide_put(c, I_STATUS, S_BYTES); ide_line(c);
}
// ide_wants: the disk is ready to take data.
void ide_wants(u64 c)
{
    u64 n = ide(c, I_LEFT);
    if (n > ide(c, I_BLOCK)) n = ide(c, I_BLOCK);
    ide_put(c, I_AT, 0); ide_put(c, I_END, n * SECTOR); ide_put(c, I_DOES, TAKES_DISK);
    ide_put(c, I_STATUS, S_BYTES);
}
// ide_store: the box is full: onto the disk with it.
void ide_store(u64 c)
{
    u64 d = ide_now(c); u64 n = ide(c, I_END) / SECTOR; u64 first = ide(c, I_FIRST);
    if (d == NO_DRIVE || d == DRIVE_CD || may_not_write() || n > ide(c, I_LEFT) || !drive_there(d, first, n)) {
        ide_wrong(c, WRONG_SECTOR);
        return;
    }
    cnt_[6]++; cnt_[7] += n; if (!drive_in(d, first * SECTOR, ide_box(c), n * SECTOR)) { ide_wrong(c, WRONG_READ); return; }
    ide_put(c, I_FIRST, first + n); ide_put(c, I_LEFT, ide(c, I_LEFT) - n);
    if (ide(c, I_LEFT)) { ide_wants(c); ide_line(c); } else { ide_put(c, I_COUNT, 0); ide_done(c); }
}
