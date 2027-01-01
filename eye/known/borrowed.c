// eye/known/borrowed.c: every piece of Golem that somebody else made
//
// Golem's own code can be read on the page STRINGS. These pieces can't: they came finished, or their code is closed. So here
// stands what is known about each: who made it, which version, whether its source is open, and where that is. Whether it lies on
// the disk, and which of our functions name it, isn't written here: Eye looks for itself (eye/pages/borrowed.c).
//
// NONE MAY BE MISSING. The guard (test/eye.py) goes through all files that come along with Golem. If one of them isn't text, and
// isn't in this list, or if this list names one that isn't there, nothing is published.

// borrowed_row: piece number i. 0 = there are no more. Its columns, with | between them:
//   0 its name   1 its files, with a space between them   2 who made it   3 which version   4 OPEN, CLOSED, or REMADE (we wrote it
//   anew, after theirs)   5 its licence   6 where its source is   7 what it does here   8 our script that has to do with it
u8 *borrowed_row(u64 i)
{
    if (i == 0) return (u8 *)"The PC's firmware||the maker of this PC|?|CLOSED|its maker's|nobody outside gets it|It starts Golem, and does for it what Golem has no driver for: the disk, USB, the picture. Its tables have small programs in them too, and those can be read (the command tables). It isn't a file: it lies in a chip of the PC.|drivers/board/tables.c";
    if (i == 1) return (u8 *)"Intel's Wi-Fi program|drivers\\iwlwifi-7265D-29.ucode|Intel|29.9ef079ed.0|CLOSED|Intel's, drivers/iwlwifi-LICENCE.txt in the repo|nobody outside gets it. The file itself is from linux-firmware|It runs inside the Wi-Fi chip, not on the processor. Golem looks at its fingerprint, and carries it there. What it does with the packets can't be seen, so Golem seals everything before it gets there.|drivers/wifi/program.c";
    if (i == 2) return (u8 *)"Intel's Bluetooth repairs|drivers\\ibt-hw-37.8.10-fw-22.50.19.14.f.bseq drivers\\ibt-hw-37.8.10-fw-1.10.3.11.e.bseq drivers\\ibt-hw-37.8.10-fw-1.10.2.27.d.bseq drivers\\ibt-hw-37.8.bseq|Intel|37.8|CLOSED|Intel's, drivers/ibt-LICENCE.txt in the repo|nobody outside gets it. The files themselves are from linux-firmware|Repairs for the program inside the Bluetooth chip. Which of the four fits depends on the chip.|drivers/blue/chip.c";
    if (i == 3) return (u8 *)"Linux for the rooms|mantle\\linux.bin|Linus Torvalds and thousands of others|6.8.0-163.163|OPEN|GPL 2|kernel.org, and Ubuntu's package linux-source-6.8.0. How ours is made: mantle/linux/make.sh in the repo|The small Linux that a room can start. It only ever runs inside a room, behind the wall. Its source has more than a gigabyte, so it isn't on this disk.|mantle/making/linux.c";
    if (i == 4) return (u8 *)"BusyBox|mantle\\linux.bin|Denys Vlasenko and others|1.36.1|OPEN|GPL 2|busybox.net, and Ubuntu's package busybox-static 1:1.36.1-6ubuntu3.1|The commands inside that small Linux. It lies in the same file.|mantle/making/linux.c";
    if (i == 5) return (u8 *)"The firmware for rooms|mantle\\ovmf.fd|TianoCore (edk2)|2024.02-2ubuntu0.10|OPEN|BSD 2-clause with patents, mantle/uefi/LICENCE.txt in the repo|github.com/tianocore/edk2, edk2-stable202402|What a real PC has in its chip, for a room that is like a new PC. It runs only inside the room.|mantle/making/uefi.c";
    if (i == 6) return (u8 *)"The browser's disk|mantle\\disks\\browser.img|Ubuntu, NetSurf, X.Org and others|Ubuntu 24.04|OPEN|each package its own, mostly GPL and MIT|each package: apt-get source. How it's made: test/rooms/browser/make.sh in the repo|A room with a browser. It's only here if you once chose BROWSER.|carapace/github/get.c";
    if (i == 7) return (u8 *)"The small letters||Frederic Cambus (the font Spleen)|8x16|OPEN|BSD 2-clause|github.com/fcambus/spleen|The letters on Eye's pages. Their dots stand in our own script, so you can change them.|eye/letters.c";
    if (i == 8) return (u8 *)"The big letters||Huerta Tipografica (the font Caladea)|?|OPEN|Apache 2|the font Caladea|The letters of Lantern, and the big words on top of these pages. Their dots stand in our own script.|lantern/look/letters.c";
    if (i == 9) return (u8 *)"The keys GitHub is proved with||Sectigo, USERTrust, DigiCert, ISRG|4 keys|OPEN|public numbers|every browser has the same ones|Whoever says he is GitHub has to be signed for by one of these four. Only numbers, no code.|golem/seal/certificate.c";
    if (i == 10) return (u8 *)"Spider||larp.archive (crimson-ascii-spider)|2026|REMADE|MIT, at the top of spider.c|github.com/Deathmetal-1/crimson-ascii-spider|The same legs, steps and hunting, but written anew: theirs is Python, ours is C.|spider.c";
    if (i == 11) return (u8 *)"The ring||MoulikRT (pretty-events)|?|REMADE|MIT|github.com/MoulikRT/pretty-events|Only the look of the page LIVE: names around a ring, and lights that fly. The code is our own.|eye/pages/ring.c";
    if (i == 12) return (u8 *)"The sand||Gather|?|REMADE|only its ideas|gather.be-of-dao.com|How the sand in Lantern and in the eye drifts and flies. The code is our own.|lantern/look/sand.c";
    return 0;
}
// borrowed_piece: column number n of a row.
void borrowed_piece(u8 *to, u8 *p, u64 n, u64 most)
{
    while (n && *p) { if (*p == '|') n--; p++; }
    u64 k = 0; while (p[k] && p[k] != '|' && k < most) { to[k] = p[k]; k++; }
    to[k] = 0;
}
// borrowed_file: file number n of a row. 0 = it has no more.
u64 borrowed_file(u8 *to, u8 *row_, u64 n)
{
    u8 b[260]; borrowed_piece(b, row_, 1, 250); u64 i = 0;
    while (n && b[i]) { if (b[i] == ' ') n--; i++; }
    u64 k = 0; while (b[i + k] && b[i + k] != ' ' && k < 90) { to[k] = b[i + k]; k++; }
    to[k] = 0; return k;
}
// is_borrowed: is this file one of them?
u64 same_file(u8 *a, u8 *b);                               // further down: eye/known/owners.c
u64 is_borrowed(u8 *name)
{
    u8 f[100]; u8 *r = borrowed_row(0);
    for (u64 i = 0; r; i++) {
        for (u64 n = 0; borrowed_file(f, r, n); n++) if (same_file(f, name)) return 1;
        r = borrowed_row(i + 1);
    }
    return 0;
}
