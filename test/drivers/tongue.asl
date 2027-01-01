DefinitionBlock ("t.aml", "SSDT", 2, "GOLEM", "TEST", 1) {
  Scope (\) {
    Name (NUM, 5) Name (LST, Package () { 1, "two", Buffer () {3,4,5}, Package () { 7, 8 }, NUM })
    Name (BUF, Buffer (12) { 0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88 })
    CreateDWordField (BUF, 2, DWF) CreateBitField (BUF, 9, BTF) CreateField (BUF, 12, 20, CRF)
    Method (FACT, 1) { If (LLessEqual (Arg0, 1)) { Return (1) } Return (Multiply (Arg0, FACT (Subtract (Arg0, 1)))) }
    Method (SWP, 2) { Local0 = DerefOf (Arg0) Arg0 = DerefOf (Arg1) Arg1 = Local0 }
    Method (SWT, 1) { Switch (ToInteger (Arg0)) { Case (1) { Return ("one") } Case (Package () {2,3}) { Return ("few") } Default { Return ("many") } } }
    Method (TST, 0, Serialized) {
      Name (R, Package (40) {}) Name (LCL, 3)
      R[0] = FACT (10) Local0 = 0 Local1 = 0
      While (Local0 < 20) { Local0++ If (Local0 == 5) { Continue } If (Local0 > 12) { Break } Local1 += Local0 }
      R[1] = Local1 R[2] = SizeOf (LST) R[3] = DerefOf (DerefOf (LST[3])[1]) R[4] = DerefOf (LST[1])
      R[5] = DWF DWF = 0xA1B2C3D4 R[6] = BUF R[7] = BTF BTF = 0 R[8] = CRF CRF = 0x12345 R[9] = BUF
      R[10] = Concatenate ("ab", "cd") R[11] = Concatenate ("x", 0x1f) R[12] = ToHexString (0xbeef) R[13] = ToDecimalString (1234)
      R[14] = Mid ("golem six", 2, 4) R[15] = ToInteger ("0x1F") R[16] = FindSetLeftBit (0x50) R[17] = FindSetRightBit (0x50)
      Local2 = 7 Local3 = 9 SWP (RefOf (Local2), RefOf (Local3)) R[18] = Local2 R[19] = Local3
      Divide (100, 7, Local4, Local5) R[20] = Local4 R[21] = Local5 R[22] = ~5 R[23] = (1 << 40) R[24] = !0 
      R[25] = SWT (1) R[26] = SWT (3) R[27] = SWT (9) R[28] = Match (Package () {4,5,6,9}, MGT, 5, MTR, 0, 0)
      R[29] = ("abc" < "abd") R[30] = FromBCD (0x1234) R[31] = ToBCD (1234) R[32] = CondRefOf (\NOPE, Local6) R[33] = CondRefOf (\NUM, Local6)
      R[34] = DerefOf (Local6) R[35] = ObjectType (LST) R[36] = ToString (Buffer () { 0x41,0x42,0x00,0x43 }, Ones) R[37] = (LCL ^ 0xF0)
      R[38] = _OSI ("Windows 2015") LCL = BUF R[39] = LCL
      Return (R) } }
  Scope (\_SB) {
    OperationRegion (CMS, SystemIO, 0x70, 2) Field (CMS, ByteAcc, NoLock, Preserve) { CIX, 8, CDT, 8 }
    IndexField (CIX, CDT, ByteAcc, NoLock, Preserve) { Offset (0x0E), Offset (0x32), CENT, 8 }
    OperationRegion (RAM, SystemMemory, 0x80000, 0x40) Field (RAM, DWordAcc, NoLock, Preserve) { AA, 4, BB, 13, CC, 31, DD, 1, Offset (16), LONG, 100, DVID, 32 }
    Method (RAMT) { AA = 5 BB = 0x1ABC CC = 0x2BCDEF01 DD = 1 LONG = Buffer (13) {1,2,3,4,5,6,7,8,9,10,11,12,13} BB = 0x0F0F Return (Package () { AA, BB, CC, DD, LONG }) }
    Device (HB) { Name (_ADR, Zero) OperationRegion (HCF, PCI_Config, 0, 0x100) Field (HCF, WordAcc, NoLock, Preserve) { VID, 16, DID, 16 } Method (IDS) { Return (Package () { VID, DID, CENT }) } }
    Device (EC0) { Name (_HID, EisaId ("PNP0C09")) Name (ECOK, 0) Method (_REG, 2) { If (Arg0 == 3) { ECOK = Arg1 } } }
    Device (AC) { Name (_HID, "ACPI0003") Method (_PSR) { Return (0) } }
    Device (BAT1) { Name (_HID, EisaId ("PNP0C0A")) Name (_UID, 1) Method (_STA) { Return (0x0F) } }
    Device (BAT0) { Name (_HID, EisaId ("PNP0C0A")) Method (_STA) { If (^^EC0.ECOK) { Return (0x1F) } Return (0x0F) }
      Name (PBIF, Package () { 1, 0xFFFFFFFF, 0xFFFFFFFF, 1, 11400, 200, 100, 10, 10, "", "123", "LION", "" }) Name (PBST, Package () { 0, 0, 0, 0 })
      Method (_BIF) { PBIF[1] = 3684 PBIF[2] = 2947 PBIF[9] = Concatenate ("DELL ", "CYMGM79") Return (PBIF) }
      Method (_BST) { PBST[0] = 1 PBST[1] = 700 PBST[2] = 1400 Local0 = 12603 PBST[3] = Local0 Return (PBST) } } } }
