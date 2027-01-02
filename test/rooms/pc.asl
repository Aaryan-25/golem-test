// pc.asl: what the room's firmware says about its parts, in ACPI's own language. "iasl -tc pc.asl" turns it into the bytes that stand in mantle/chips/apic.c (dsdt_).
DefinitionBlock ("dsdt.aml", "DSDT", 1, "INTEL ", "440BX   ", 1)
{
    Name (\_S5, Package () { 0, 0, 0, 0 })                          // "off" is number 0 in the chip that switches the PC off
    Scope (\_PR) { Processor (CPU0, 0, 0x610, 6) {} }
    Method (\_PIC, 1) { }                                           // the system says which interrupt chip it uses: the lines are the same with both
    Scope (\_SB)
    {
        Device (PCI0)
        {
            Name (_HID, EisaId ("PNP0A03"))
            Name (_ADR, 0)
            Name (_BBN, 0)
            Name (_UID, 0)
            Name (_CRS, ResourceTemplate ()
            {
                WordBusNumber (ResourceProducer, MinFixed, MaxFixed, PosDecode, 0, 0, 255, 0, 256)
                IO (Decode16, 0xcf8, 0xcf8, 1, 8)
                WordIO (ResourceProducer, MinFixed, MaxFixed, PosDecode, EntireRange, 0, 0, 0xcf7, 0, 0xcf8)
                WordIO (ResourceProducer, MinFixed, MaxFixed, PosDecode, EntireRange, 0, 0xd00, 0xffff, 0, 0xf300)
                DWordMemory (ResourceProducer, PosDecode, MinFixed, MaxFixed, Cacheable, ReadWrite, 0, 0xa0000, 0xbffff, 0, 0x20000)
                DWordMemory (ResourceProducer, PosDecode, MinFixed, MaxFixed, NonCacheable, ReadWrite, 0, 0x80000000, 0xfebfffff, 0, 0x7ec00000)
            })
            Name (_PRT, Package ()                                  // the picture card's line is 10, the network card's 11, the sound card's 5
            {
                Package () { 0x0002ffff, 0, 0, 10 },
                Package () { 0x0003ffff, 0, 0, 11 },
                Package () { 0x0005ffff, 0, 0, 5 },
            })
            Device (ISA)
            {
                Name (_ADR, 0x00070000)
                Device (PIC)  { Name (_HID, EisaId ("PNP0000")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x20, 0x20, 1, 2) IO (Decode16, 0xa0, 0xa0, 1, 2) IO (Decode16, 0x4d0, 0x4d0, 1, 2) IRQNoFlags () { 2 } }) }
                Device (TIMR) { Name (_HID, EisaId ("PNP0100")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x40, 0x40, 1, 4) IRQNoFlags () { 0 } }) }
                Device (SPKR) { Name (_HID, EisaId ("PNP0800")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x61, 0x61, 1, 1) }) }
                Device (RTC)  { Name (_HID, EisaId ("PNP0B00")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x70, 0x70, 1, 2) IRQNoFlags () { 8 } }) }
                Device (KBD)  { Name (_HID, EisaId ("PNP0303")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x60, 0x60, 1, 1) IO (Decode16, 0x64, 0x64, 1, 1) IRQNoFlags () { 1 } }) }
                Device (MOU)  { Name (_HID, EisaId ("PNP0F13")) Name (_CRS, ResourceTemplate () { IRQNoFlags () { 12 } }) }
                Device (COM1) { Name (_HID, EisaId ("PNP0501")) Name (_UID, 1) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x3f8, 0x3f8, 1, 8) IRQNoFlags () { 4 } }) }
                Device (MISC) { Name (_HID, EisaId ("PNP0C02")) Name (_CRS, ResourceTemplate () { IO (Decode16, 0x600, 0x600, 1, 0x40) IO (Decode16, 0x92, 0x92, 1, 1) Memory32Fixed (ReadWrite, 0xfec00000, 0x1000) Memory32Fixed (ReadWrite, 0xfee00000, 0x1000) }) }
            }
            Device (IDE0) { Name (_ADR, 0x00070001) }
        }
    }
}
