// calls-seniors.c: the suspicions of files 18 to 20 (notes/seniors/7-whole-files.md): the newer interrupt chips and the picture card. Mantle on the building computer itself, with gcc's memory guards on (native.c).
// Each line says 1 if the fault is THERE, and 0 if it's gone. calls-seniors.sh builds it.
#define main native_main
#include "native.c"
#undef main
static void says(char*name,u64 there,char*what){printf("%s %llu  %s\n",name,there,what);}
// told: the room goes on once, and listens. Which number does the processor get? 0 = none
static u64 told(void){nb[PUT_IN]=0;nb[R_FLAGS]=0x202;nb[NOT_NOW]=0;tell_room();return nb[PUT_IN]>>31?nb[PUT_IN]&255:0;}
static u64 told_in(int n){u64 g=0;for(int i=0;i<n&&!g;i++)g=told();return g;}
// fresh: all parts as after switching on, and the old chips covered
static void fresh(void){plugs_start();chip_put(C_HELD,0);fill((u8*)chips+C_LINES,0,2*L_SIZE);apic_writes(A_LINE0,0x10000);}
// reads_page: the room reads from this place, as an order that Mantle stops at. If Mantle asked to be woken after one step (bit 27), it is, as by a real processor
static void reads_page(u64 p){if(!plugs_outside(p,0x181))outside(p,0x181);if(nb[0x4002]>>27&1)outside_over();}
static u64 ones(u64 p){return (get64(wall_line(p))&0xffffffffff000)==rubbish;}
int main(void)
{
    begin_(); may_default(); if(!attack_make(0)){puts("not made");return 2;}
    put64(room_note+NOTE_KIND,KIND_PC); plugs_start(); nb[R_CR0]=0x80000011;
    // A1: the chip off, a read, the chip on: does the page of ones stay?
    fresh(); u64 before=ones(0xfee00000); apic_base_told(0xfee00000); reads_page(0xfee00020); apic_base_told(0xfee00800);
    if(before){puts("A1: the test itself is wrong");return 2;} says("A1a",ones(0xfee00000),"after off, read and on the page of ones hides the chip"); plugs_start(); says("A1b",ones(0xfee00000),"it's still there after the room's restart");
    // A2: number 66 is asked for, then the whole chip is switched off
    fresh(); apic_writes(A_CALL,0x40066); apic_base_told(0xfee00000); says("A2",told_in(3)==0x66,"a chip that's off still hands a number over"); apic_base_told(0xfee00800);
    // B1: line 11 is held, number 51. First with the chip awake (the check of this test), then asleep and awake afterwards
    fresh(); board_told(0,16+22); board_told(16,0x8051); holds(11,1); if(told_in(5)!=0x51){puts("B1: the test itself is wrong");return 2;}
    fresh(); apic_writes(A_ON,0xff); board_told(0,16+22); board_told(16,0x8051); holds(11,1); told_in(2); apic_writes(A_ON,0x1ff); says("B1",told_in(50)!=0x51,"a held line that called while the chip slept stays silent"); holds(11,0);
    // V1: a UEFI room asks for the biggest picture the card itself offers
    put64(room_note+NOTE_UEFI,1); plugs_start(); u64 most[3]; uefi_out(0x1ce,4,2); uefi_out(0x1cf,2,2); for(u64 i=0;i<3;i++){uefi_out(0x1ce,i+1,2);most[i]=uefi_in(0x1cf,2);}
    uefi_out(0x1ce,4,2); uefi_out(0x1cf,0,2); for(u64 i=0;i<3;i++){uefi_out(0x1ce,i+1,2);uefi_out(0x1cf,most[i],2);} uefi_out(0x1ce,4,2); uefi_out(0x1cf,0x41,2);
    says("V1",uefi_in(0x1cf,2)&1&&!card_big(V_BIG),"the biggest picture the card offers is refused, and it still says 'on'");
    fflush(stdout); _exit(0);
}
