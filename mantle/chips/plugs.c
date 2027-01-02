// mantle/chips/plugs.c: the sockets for the bigger pretend parts
//
// Each bigger part has a script of its own, with the same seven functions. Here they're plugged in. So a new part needs one more
// line in each of these, and nothing else changes.
// further down: mantle/making/uefi.c
u64 uefi_has(u64 port); u64 uefi_in(u64 port, u64 bytes); void uefi_out(u64 port, u64 value, u64 bytes); void uefi_wake();
// plugs_in: the room reads a port: which part has it? Ask them one after the other.
u64 plugs_in(u64 port, u64 bytes, u64 *v)                  // 1 = one of them answered; the answer is in v
{
    if (ide_has(port)) { *v = ide_in(port, bytes); return 1; }
    if (picture_has(port)) { *v = picture_in(port, bytes); return 1; }
    if (mouse_has(port)) { *v = mouse_in(port, bytes); return 1; }
    if (net_has(port)) { *v = net_in(port, bytes); return 1; }
    if (card_has(port)) { *v = card_in(port, bytes); return 1; }
    if (voice_has(port)) { *v = voice_in(port, bytes); return 1; }
    if (pci_has(port)) { *v = pci_in(port, bytes); return 1; }
    if (apic_has(port)) { *v = apic_in(port, bytes); return 1; }
    if (uefi_has(port)) { *v = uefi_in(port, bytes); return 1; }
    return 0;
}
// plugs_out: which part does this door belong to? It gets the write. 0 = to none.
u64 plugs_out(u64 port, u64 value, u64 bytes)
{
    if (ide_has(port)) { ide_out(port, value, bytes); return 1; }
    if (picture_has(port)) { picture_out(port, value, bytes); return 1; }
    if (mouse_has(port)) { mouse_out(port, value, bytes); return 1; }
    if (net_has(port)) { net_out(port, value, bytes); return 1; }
    if (card_has(port)) { card_out(port, value, bytes); return 1; }
    if (voice_has(port)) { voice_out(port, value, bytes); return 1; }
    if (pci_has(port)) { pci_out(port, value, bytes); return 1; }
    if (apic_has(port)) { apic_out(port, value, bytes); return 1; }
    if (uefi_has(port)) { uefi_out(port, value, bytes); return 1; }
    return 0;
}
// plugs_outside: the same for a place in memory.
u64 plugs_outside(u64 place_, u64 how)
{
    if (apic_outside(place_, how)) return 1;               // (first, because the room goes there thousands of times a second)
    if (ide_outside(place_, how)) return 1;
    if (picture_outside(place_, how)) return 1;
    if (mouse_outside(place_, how)) return 1;
    if (net_outside(place_, how)) return 1;
    if (card_outside(place_, how)) return 1;
    if (pci_outside(place_, how)) return 1;
    return 0;
}
// plugs_answer: does a part answer at this place by being asked each time? Then no page may stay there. (The newer interrupt
// chips, also while they're off, and the newer network card. The picture's memory is shown as pages of its own.)
u64 plugs_answer(u64 place_)
{
    if (has_apic() && (apic_place(place_) || board_place(place_))) return 1;
    u64 p = 0; if (card_on()) p = pci_place(PCI_NET, 0);
    return p && place_ >= p && place_ < p + CARD_SIZE;
}
// plugs_start: all parts, as after switching on.
void plugs_start()
{
    pci_start();                                           // (first: the others write into its list what they are)
    apic_start();
    ide_start();
    picture_start();
    mouse_start();
    net_start();
    voice_start();
    clock_start();
}
// plugs_wake: the room goes on: each part looks whether something has to be put right.
void plugs_wake()
{
    ide_wake();
    picture_wake();
    mouse_wake();
    net_wake();
    voice_wake();
    pci_wake();
    apic_wake();
    uefi_wake();
    clock_wake();
}
// plugs_beat: every thousandth of a second: each part does what is due.
void plugs_beat()
{
    ide_beat();
    picture_beat();
    mouse_beat();
    card_beat();
    net_beat();
    voice_beat();
    pci_beat();
    apic_beat();
    clock_beat();
}
