// mantle/chips/pci.c: PCI: how a system finds the newer parts of a PC (ports cf8 and cfc)
//
// In a real PC every newer part has a small page of its own, 256 bytes: who made me, what am I, which ports or which piece of
// memory do I answer to, which interrupt line do I pull. A system asks for all of these pages, one after the other, and so finds
// out what is there. It puts into port cf8 which page and which byte it means, and then reads or writes it at cfc.
//
// This room has the parts of an ordinary PC of 1998 (Intel's 440BX board), which every system knows: the bridge to the memory
// (part 0), and one chip that is several things at once (part 7): the bridge to the old parts, the disk's chip
// (mantle/drives/ide.c), and the one that switches the PC off (mantle/chips/power.c). And places for a picture card (part 2) and
// a network card (part 3), and a sound card (part 5).
//
// FOR THE OTHER SCRIPTS. A part says in its ..._start what it is, and everything else happens here:
//   pci_part(PCI_NET, 0x100e8086, 0x020000);      who made it (the lower half) and which one it is, and its kind (a network card)
//   pci_wants(PCI_NET, 0, 0x20000, 0, 0xf0000000);      its first wish: 128 KB of memory (0; 1 = ports; 8 = memory for pictures), and where it's put at the start. The size must be 16, 32, 64 ...
//   pci_place(PCI_NET, 0)      where is it now? 0 = switched off. The system may move it: so ask each time
//   pci_pulls(PCI_NET, 1)      the part pulls its interrupt line, until it's let go with 0
//   pci_byte(PCI_NET, at)      a byte of its page
// Memory of a part: nothing lies there at first. When the room reaches for it, ..._outside is asked: compare with pci_place, and
// answer (mantle/chips/decode.c), or show the room memory of your own there (wall_shows). When the system moves or switches off
// the part, such memory is taken away here, and ..._outside is asked again at the new place.
//
// In the extra memory: 1024 bytes for each part: its page, and behind that a page that says which bits of it the system may
// change. At 8192: what stands in port cf8.
enum { PCI_MANY = 8, PCI_HOST = 0, PCI_OLD = 1, PCI_DISK = 2, PCI_POWER = 3, PCI_PICTURE = 4, PCI_NET = 5, PCI_VOICE = 6, PCI_ASKED = 8192,
    PCI_HELD = 8196, PCI_SIZES = 8200, LINE_PICTURE = 10, LINE_NET = 11, LINE_VOICE = 5, POWER_PORTS = 0x600 };
u8 pci_where[8] = { 0, 56, 57, 59, 16, 24, 40, 0xff };   // part * 8 + which piece of it
// further down: mantle/making/uefi.c. Such a room has a board that is a little older (440FX): the same parts, but the second chip
// sits at place 1, not 7
u64 is_uefi();
// pci_spot: at which place of the list this part sits.
u64 pci_spot(u64 i) { u64 w = pci_where[i]; if (w > 55 && w < 64 && is_uefi()) w = w - 48; return w; }
void power_moved();                                        // further down: mantle/chips/power.c
// pci_page: the page of memory in which the card of this chip lies.
u64 pci_page(u64 which) { return extra(X_PCI + which * 1024); }
// pci_byte: one byte of a card's description.
u64 pci_byte(u64 which, u64 at) { u8 *p = (u8 *)pci_page(which & 7); return p[at & 255]; }
// pci_size: how big one of its windows is.
u64 pci_size(u64 which, u64 n) { return get64(extra(X_PCI + PCI_SIZES + which * 48 + n * 8)); }
// pci_may: from this byte on, these bits may be changed.
void pci_may(u64 which, u64 at, u64 bits) { put32(pci_page(which) + 256 + at, bits); }
// pci_part: a card, with maker and kind.
void pci_part(u64 which, u64 who, u64 kind)
{
    u64 p = pci_page(which); put32(p, who); put32(p + 8, kind << 8); pci_may(which, 4, 0x547);
    pci_may(which, 12, 0xffff); pci_may(which, 0x3c, 0xff);
}
// pci_wants: it wants a window of this size, and says where.
void pci_wants(u64 which, u64 n, u64 size, u64 kind, u64 at)
{
    u64 p = pci_page(which); put32(p + 16 + n * 4, at | kind);
    pci_may(which, 16 + n * 4, (size - 1) ^ 0xffffffff);
    put64(extra(X_PCI + PCI_SIZES + which * 48 + n * 8), size);
    u8 *b = (u8 *)p; if (kind & 1) b[4] = b[4] | 1; else b[4] = b[4] | 2;
}
// pci_place: where the room has put that window. 0 = nowhere.
u64 pci_place(u64 which, u64 n)
{
    u64 v = get32(pci_page(which) + 16 + n * 4); u64 on = pci_byte(which, 4); if (!pci_size(which, n)) return 0;
    if (v & 1) { if (on & 1) return v & 0xfffc; return 0; } if (on & 2) return v & 0xfffffff0; return 0;
}
// wall_hides: what was shown to the room there is taken away again.
void wall_hides(u64 at, u64 size)
{
    if (!pages_taken || at < room_size || size > 0x2000000) return;
    for (u64 i = 0; i < size; i = i + PAGE) {
        u64 l = wall_line(at + i);
        if (l) put64(l, 0);
    }
    wall_forget();
}
// pci_hide: let the room be stopped when it touches these places.
void pci_hide(u64 which)
{
    if (small_side) { hatch(ASK_HIDE, which, 0, 0); return; }
    for (u64 n = 0; n < 6; n++) {
        u64 p = pci_place(which, n);
        if (p > 0xffff) wall_hides(p, pci_size(which, n));
    }
}
// pci_line: which interrupt line this part has, and let it be pulled or let go.
// pci_pulls: the part pulls its interrupt line, or lets it go.
void pci_pulls(u64 which, u64 on)
{
    u64 n = pci_byte(which, 0x3c) & 15;
    if (!pci_byte(which, 0x3d) || n < 3) return;
    holds(n, on);
}

// pci_find: which part does cf8 mean? 99 = there's none.
u64 pci_find(u64 asked)
{
    if (!(asked >> 31) || asked >> 16 & 0x7fff) return 99;
    for (u64 i = 0; i < PCI_MANY; i++) if (pci_spot(i) == (asked >> 8 & 255) && get32(pci_page(i))) return i;
    return 99;
}
// pci_has: does this port belong to the list of parts? (4d0 and 4d1 belong to the bridge too: there a system notes which
// interrupt lines are held, and which are only pulled. Here the parts themselves know.)
u64 pci_has(u64 port) { return port == 0xcf8 || port == 0x4d0 || port == 0x4d1 || (port >= 0xcfc && port <= 0xcff); }
// pci_in: the room reads a card's description.
u64 pci_in(u64 port, u64 bytes)
{
    if (port < 0x4d2) return get16(extra(X_PCI + PCI_HELD)) >> (port & 1) * 8;
    u64 asked = get32(extra(X_PCI + PCI_ASKED)); if (port == 0xcf8) { if (bytes == 4) return asked; return 0xffffffff; }
    u64 which = pci_find(asked); if (which == 99) return 0xffffffff;
    u64 at = (asked & 0xfc) + port - 0xcfc; u64 v = 0;
    for (u64 i = 0; i < bytes; i++) {
        if (port + i > 0xcff) v = v | (u64)0xff << i * 8;
        else v = v | pci_byte(which, at + i) << i * 8;
    }
    return v;
}
// pci_out: the room writes to it.
void pci_out(u64 port, u64 value, u64 bytes)
{
    if (port < 0x4d2) {
        u8 *h = (u8 *)extra(X_PCI + PCI_HELD); h[port & 1] = (u8)value;
        if (bytes == 2 && port == 0x4d0) h[1] = (u8)(value >> 8);
        return;
    }
    u64 asked = get32(extra(X_PCI + PCI_ASKED));
    if (port == 0xcf8) {
        if (bytes == 4) put32(extra(X_PCI + PCI_ASKED), value & 0x80fffffc);
        return;
    }
    u64 which = pci_find(asked); if (which == 99) return;
    u64 at = (asked & 0xfc) + port - 0xcfc; u64 moves = at == 4 || (at >= 16 && at < 40); if (moves) pci_hide(which);
    u8 *p = (u8 *)pci_page(which);
    for (u64 i = 0; i < bytes && port + i <= 0xcff; i++) {
        u64 may_ = p[256 + at + i];
        p[at + i] = (u8)((p[at + i] & (may_ ^ 255)) | ((value >> i * 8) & may_));
    }
    // (and at the new place: the room may have read there before, when nothing was there, and got the page of ones. It would
    // stay, in front of the part)
    if (moves) pci_hide(which);
    if (which == PCI_POWER) power_moved();
}
// pci_outside: no place outside the room's memory belongs to this script.
u64 pci_outside(u64 place_, u64 how) { (void)place_; (void)how; return 0; }
// pci_start: as the BIOS leaves everything after switching on.
void pci_start()
{
    if (pages_taken) for (u64 i = 0; i < PCI_MANY; i++) pci_hide(i);
    fill((u8 *)extra(X_PCI), 0, 16384); u8 *p;
    pci_part(PCI_HOST, 0x71928086, 0x060000); put16(pci_page(PCI_HOST) + 4, 6);
    pci_may(PCI_HOST, 0x58, 0xffffffff);
    for (u64 i = 0x50; i < 0x80; i = i + 4) pci_may(PCI_HOST, i, 0xffffffff);
    pci_part(PCI_OLD, 0x71108086, 0x060100); p = (u8 *)pci_page(PCI_OLD); p[4] = 7; p[8] = 2;
    p[14] = 0x80;
    for (u64 i = 0x40; i < 0xd0; i = i + 4) pci_may(PCI_OLD, i, 0xffffffff);
    // (which line the four wires between the parts lead to)
    p[0x60] = LINE_NET; p[0x61] = LINE_PICTURE; p[0x62] = LINE_NET; p[0x63] = LINE_PICTURE;
    pci_part(PCI_DISK, 0x71118086, 0x010180); p = (u8 *)pci_page(PCI_DISK); p[8] = 1;
    pci_wants(PCI_DISK, 4, 16, 1, 0xc000); put32(pci_page(PCI_DISK) + 0x40, 0x80008000);
    pci_may(PCI_DISK, 0x40, 0xffffffff); pci_may(PCI_DISK, 0x44, 0xff);
    pci_may(PCI_DISK, 0x48, 0x330f);
    pci_part(PCI_POWER, 0x71138086, 0x068000); p = (u8 *)pci_page(PCI_POWER); p[4] = 1; p[8] = 3;
    p[0x3c] = 9; p[0x3d] = 1; put32(pci_page(PCI_POWER) + 0x40, POWER_PORTS | 1);
    pci_may(PCI_POWER, 0x40, 0xffc0); p[0x80] = 1; pci_may(PCI_POWER, 0x80, 1);
    if (is_uefi()) {
        put32(pci_page(PCI_HOST), 0x12378086); put32(pci_page(PCI_OLD), 0x70008086);
        put32(pci_page(PCI_DISK), 0x70108086); p = (u8 *)pci_page(PCI_POWER); p[0x80] = 0;
    }
    p = (u8 *)pci_page(PCI_PICTURE); p[0x3c] = LINE_PICTURE; p[0x3d] = 1;
    p = (u8 *)pci_page(PCI_NET); p[0x3c] = LINE_NET; p[0x3d] = 1;
}
// pci_wake: nothing to do.
void pci_wake() { }
// pci_beat: nothing to do.
void pci_beat() { }
