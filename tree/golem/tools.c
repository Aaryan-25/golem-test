// golem/tools.c: the small tools
// Text, numbers, memory, the clock. Everything else is made with these. They ask the firmware through one function: ask.

u64 system_table;      // the firmware's list of everything it offers, given to us at the start
u64 boot;              // its "boot services": memory, starting programs, finding devices
u64 runtime;           // its "runtime services": the clock, restart, power off
u64 self;              // our own handle (the firmware's name for this running program)

// get16, get32, get64: read a number that lies in memory as 2, 4 or 8 bytes. The processor keeps the smallest part first, so
// the second byte counts 256 times as much as the first, and so on. The bigger ones are simply two smaller ones together.
u64 get16(u64 at) { u8 *p = (u8 *)at; return p[0] | (u64)p[1] << 8; }
// get32: read four bytes.
u64 get32(u64 at) { return get16(at) | get16(at + 2) << 16; }
// get64: read eight bytes.
u64 get64(u64 at) { return get32(at) | get32(at + 4) << 32; }
// put16, put32, put64: the other way round: cut a number into bytes, and put them into memory.
void put16(u64 at, u64 n) { u8 *p = (u8 *)at; p[0] = (u8)n; p[1] = (u8)(n >> 8); }
// put32: write four bytes.
void put32(u64 at, u64 n) { put16(at, n); put16(at + 2, n >> 16); }
// put64: write eight bytes.
void put64(u64 at, u64 n) { put32(at, n); put32(at + 4, n >> 32); }

// Ask the firmware for something. Its offers are lists of places to jump to: "list" is which list, "slot" how far down.
// Always ten things are handed over; the firmware ignores the ones it doesn't need. The answer 0 means "went well".
typedef u64 (*firmware_function)(u64, u64, u64, u64, u64, u64, u64, u64, u64, u64);
// ask: call number "slot" of a list of the firmware's functions, with up to six things to go with it.
u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)
{
    firmware_function go = (firmware_function)get64(list + slot);
    return go(a, b, c, d, e, f, 0, 0, 0, 0);
}

// copy: n bytes from one place to another. Eight at a time, because the processor moves eight as quickly as one; what is left
// over at the end goes one by one.
// The two places may overlap: when you type a letter in the middle of a file, everything behind it moves up one place, over
// itself. Then the order matters, so it starts at the end that is safe. (Eight at once stay safe too: all eight are read before
// the first one is written, and what comes later in the row hasn't been written over yet.)
void copy(u8 *to, u8 *from, u64 n)
{
    if (to < from) {
        u64 i = 0; while (i + 8 <= n) { u64 *a = (u64 *)(to + i); u64 *b = (u64 *)(from + i); a[0] = b[0]; i = i + 8; }
        while (i < n) { to[i] = from[i]; i++; }
    } else {                                               // backwards, so an overlapping move doesn't eat itself
        while (n >= 8) { n = n - 8; u64 *a = (u64 *)(to + n); u64 *b = (u64 *)(from + n); a[0] = b[0]; }
        while (n > 0) { n--; to[n] = from[n]; }
    }
}

// fill: n bytes, all the same. Also eight at a time: the byte, eight times beside itself, is one big number.
void fill(u8 *to, u64 value, u64 n)
{
    u64 eight = (value & 255) * 0x0101010101010101; u64 i = 0;
    while (i + 8 <= n) { u64 *a = (u64 *)(to + i); a[0] = eight; i = i + 8; }
    while (i < n) { to[i] = (u8)value; i++; }
}

// Text is letters with a 0 after the last one.
// length: how many letters a text has.
u64 length(u8 *t) { u64 n = 0; while (t[n]) n++; return n; }
// same: are these two texts equal? Walk along both as long as the letters agree. If both end there, they are.
u64 same(u8 *a, u8 *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
// same_bytes: the same question for n bytes, where a 0 is an ordinary byte and not the end.
u64 same_bytes(u8 *a, u8 *b, u64 n)
{
    // eight at a time, like copy
    u64 i = 0; while (i + 8 <= n) { u64 *x = (u64 *)(a + i); u64 *y = (u64 *)(b + i); if (x[0] != y[0]) return 0; i = i + 8; }
    while (i < n) { if (a[i] != b[i]) return 0; i++; }
    return 1;
}
// starts: does this text begin with that one?
u64 starts(u8 *t, u8 *with) { while (*with) { if (*t != *with) return 0; t++; with++; } return 1; }
// bare_name: a name in quotes, "my text.txt", without them. (Only if they stand around all of it.) It's changed where it lies.
void bare_name(u8 *t)
{
    u64 n = length(t); while (n && t[n - 1] == ' ') n--; if (n < 2 || t[0] != '"' || t[n - 1] != '"') return;
    for (u64 i = 1; i < n - 1; i++) if (t[i] == '"') return;
    copy(t, t + 1, n - 2); t[n - 2] = 0;
}
// add: put more text behind the text that is there. There must be room for it: nothing checks that here.
void add(u8 *to, u8 *more) { u64 n = length(to); copy(to + n, more, length(more) + 1); }
// LETTERS BEYOND ENGLISH: é, ₹, ह. In our texts such a letter takes two or three bytes (the usual way, UTF-8: the first byte says
// how many follow). The firmware wants every letter as one number of two bytes.
// letter_at: the letter that begins here, as a number, and in "used" how many bytes it took. A byte that makes no sense counts as
// itself.
u64 letter_at(u8 *t, u64 *used)
{
    u64 c = t[0]; *used = 1; if (c < 0xc2 || c > 0xef || (t[1] & 0xc0) != 0x80) return c;
    if (c < 0xe0) { *used = 2; return (c & 31) << 6 | (t[1] & 63); }
    if ((t[2] & 0xc0) != 0x80) return c;
    *used = 3; return (c & 15) << 12 | (u64)(t[1] & 63) << 6 | (t[2] & 63);
}
// letter_put: the other way round. The answer: how many bytes it needs.
u64 letter_put(u8 *to, u64 c)
{
    if (c < 0x80) {
        to[0] = (u8)c;
        return 1;
    }
    if (c < 0x800) {
        to[0] = (u8)(0xc0 | c >> 6); to[1] = (u8)(0x80 | (c & 63));
        return 2;
    }
    to[0] = (u8)(0xe0 | c >> 12); to[1] = (u8)(0x80 | (c >> 6 & 63)); to[2] = (u8)(0x80 | (c & 63)); return 3;
}
// add_number: put a number behind a text, as digits. The last digit is what is left when you divide by 10. So the digits come
// out from right to left, and are written into a small row from its end.
void add_number(u8 *to, u64 n, u64 digits)                 // digits: at least this many, with zeros in front
{
    u8 t[24]; u64 i = 23; t[23] = 0;
    while (n > 0 || digits > 0 || i == 23) { i--; t[i] = (u8)('0' + n % 10); n = n / 10; if (digits > 0) digits--; }
    add(to, t + i);
}

// Memory: take some, give it back. New memory is all zeros.
u64 place;
// take: ask the firmware for memory. It gives 8 bytes more than asked, all zeros, so a text always has its 0 at the end.
// 0 = there is none left.
u8 *take(u64 size)
{
    place = 0;
    if (ask(boot, 64, 2, size + 8, (u64)&place, 0, 0, 0)) return 0;
    fill((u8 *)place, 0, size + 8);
    return (u8 *)place;
}

// give: hand memory back. Giving back "nothing" is allowed, so nobody has to check first.
void give(u8 *p) { if (p) ask(boot, 72, (u64)p, 0, 0, 0, 0, 0); }

// A LIST THAT GROWS. Rows with a fixed size get full one day, and what doesn't fit is lost. So a long list is four numbers:
// where it lies, how many things there's room for, how big one is, and how often something didn't fit. Whoever uses it counts the
// things itself, and asks list_fit before it adds one. It may lie somewhere else after that: never keep a place in it meanwhile.
enum { LIST_AT = 0, LIST_ROOM = 1, LIST_SIZE = 2, LIST_LOST = 3, LIST_LONG = 4 };
// list_start: an empty list for things of this many bytes.
void list_start(u64 *l, u64 size) { l[LIST_AT] = 0; l[LIST_ROOM] = 0; l[LIST_SIZE] = size; l[LIST_LOST] = 0; }
// list_fit: there has to be room for n things. If there isn't, take twice as much as before, and carry everything over. 1 = there
// is room. 0 = the PC has no memory left: what was there stays, and LIST_LOST counts it. Then say so: never lose anything
// silently.
u64 list_fit(u64 *l, u64 n)
{
    if (!l[LIST_SIZE]) return 0;  // (list_start was forgotten: refuse, instead of writing over other memory)
    if (n <= l[LIST_ROOM]) return 1;
    u64 more = l[LIST_ROOM] * 2; if (more < n) more = n; if (more < 32) more = 32;
    u8 *fresh = take(more * l[LIST_SIZE]);
    if (!fresh) { more = n + n / 16; fresh = take(more * l[LIST_SIZE]); }                  // (not twice as much, but a little)
    if (!fresh) { l[LIST_LOST] = l[LIST_LOST] + 1; return 0; }
    copy(fresh, (u8 *)l[LIST_AT], l[LIST_ROOM] * l[LIST_SIZE]); give((u8 *)l[LIST_AT]);
    l[LIST_AT] = (u64)fresh; l[LIST_ROOM] = more; return 1;
}
// list_end: give its memory back. It's an empty list again.
void list_end(u64 *l) { give((u8 *)l[LIST_AT]); l[LIST_AT] = 0; l[LIST_ROOM] = 0; }

// lower: a big letter becomes a small one, anything else stays.
u8 lower(u64 c) { if (c >= 'A' && c <= 'Z') c = c + 32; return (u8)c; }
// is_number: is this letter a digit?
u64 is_number(u64 c) { return c >= '0' && c <= '9'; }
// hex_value: the value of one hex digit. Hex counts to 16 with one sign: 0 to 9, then a (10) to f (15).
u64 hex_value(u8 c) { if (c >= 'a') return c - 'a' + 10; return c - '0'; }
// add_date: the date and time as 2026-12-23_0915-30. (The PC's own clock; Windows sets it to local time.)
void add_date(u8 *to)
{
    u8 t[16]; u64 r = (u64)t; if (ask(runtime, 24, r, 0, 0, 0, 0, 0)) { add(to, (u8 *)"no-clock"); return; }
    add_number(to, get16(r), 4); add(to, (u8 *)"-"); add_number(to, t[2], 2); add(to, (u8 *)"-"); add_number(to, t[3], 2);
    add(to, (u8 *)"_"); add_number(to, t[4], 2); add_number(to, t[5], 2); add(to, (u8 *)"-"); add_number(to, t[6], 2);
}

// alarm_clock: the PC has an alarm clock of its own. If nobody switches it off in time, it restarts the PC, even if Golem hangs.
// So it is set before anything risky, and switched off after it. 0 = off.
// alarm_under: a longer alarm that is running meanwhile (while auto looks, or an update is checked): then "off" means: back to
// that one.
u64 alarm_under;
u64 play;                    // keys are being pressed by a task (golem/play.c). 0 = no
// 0 = off
void alarm_clock(u64 seconds)
{
    if (!seconds) seconds = alarm_under;
    if (play && !seconds) seconds = 300;
    ask(boot, 256, seconds, 0x10000, 0, 0, 0, 0);
}
