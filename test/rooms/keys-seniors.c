// keys-seniors.c: the suspicions of files 14 to 17 (notes/seniors/7-whole-files.md): keyboard, mouse, metronome, clock. Mantle on the building computer itself, with gcc's memory guards on (native.c).
// Each line says 1 if the fault is THERE, and 0 if it's gone. So before a mend all of them say 1. keys-seniors.sh builds it.
#define main native_main
#include "native.c"
#undef main
static u64 asked_(u64 n){return chip(C_LINES+n/8*L_SIZE+L_ASKED)>>(n&7)&1;}
static void took(u64 n){u64 at=C_LINES+n/8*L_SIZE+L_ASKED;chip_put(at,chip(at)&~((u64)1<<(n&7)));}
// fresh: all parts as after switching on, lines 1 and 12 wanted, and the mouse speaks
static void fresh(void){fill((u8*)chips+C_LINES,0,C_FAST-C_LINES);fill((u8*)parts,0,P_SIZE);plugs_start();chip_put(C_KEYS,0x47);mouse_put(M_ON,1);}
static u64 mouse_calls(int n){u64 c=0;for(int i=0;i<n;i++){mouse_moved(1,0,i&1);mouse_last=0;mouse_beat();c|=asked_(12);}return c;}
static u64 empty_row(u64*fa){u64 n=0;while(port_in(0x64,1)&1&&n<1000){if(port_in(0x60,1)==0xfa)*fa=1;n++;}return n;}
static void says(char*name,u64 there,char*what){printf("%s %llu  %s\n",name,there,what);}
int main(void)
{
    begin_(); may_default(); if(!attack_make(0)){puts("not made");return 2;} u64 fa=0;
    // K1: the mouse calls; before its piece looks, a key comes. The mouse's piece sees "keyboard" and leaves; the keyboard's piece fetches its key
    fresh(); u64 called=mouse_calls(1); took(12); key_put(0x1e); u64 sees=port_in(0x64,1); took(1); port_in(0x60,1);
    if(!called||sees!=0x15){puts("K1: the test itself is wrong");return 2;} says("K1",!mouse_calls(2000),"the mouse is silent after a key at a bad moment");
    // K2, one half: how many bytes may wait? Linux takes 16 (the other half: EARLY=10 run.sh with linux.bin)
    fresh(); for(int i=0;i<40;i++)key_into('a'); u64 n=empty_row(&fa); printf("K2 %d  %llu bytes of keys may wait\n",n>16,n);
    // K3: the row is full, and the keyboard is asked "what are you?"
    for(int i=0;i<40;i++)key_into('a'); port_out(0x60,0xf2,1); fa=0; empty_row(&fa); says("K3",!fa,"its answer gets lost when the row is full");
    // K3b: is Shift ever left down, when keys of all kinds are pressed into a row that's nearly full?
    u64 down=0; for(int r=0;r<20000;r++){fresh(); for(int i=0;i<12;i++)key_into((u64[]){'a','A','!',3,UP,F1+2,' ',13}[rand()%8]); u64 held=0; while(port_in(0x64,1)&1){u64 k=port_in(0x60,1); if(k==42||k==29)held=1; if(k==42+128||k==29+128)held=0;} down|=held;} says("K3b",down,"Shift or Ctrl stays down");
    // K4: a save written by hand: too many keys wait; the mouse has called already
    fresh(); put64(parts+P_COUNT,(u64)-1); plugs_wake(); key_into('b'); says("K4a",get64(parts+P_COUNT)==(u64)-1,"a huge number of waiting keys from a save is believed");
    fresh(); mouse_put(M_PULLED,1); plugs_wake(); says("K4b",!mouse_calls(100),"'the mouse has called already' from a save is believed");
    // T1: the metronome: "how do you stand?" gets the count instead
    fresh(); port_out(0x43,0xb6,1); port_out(0x42,0x34,1); port_out(0x42,0x12,1); port_out(0x43,0xe8,1); says("T1",(port_in(0x42,1)&0x3f)!=0x36,"the metronome doesn't say how it stands");
    // T2: an alarm at the nonsense second 99, any minute, any hour
    port_out(0x70,11,1); port_out(0x71,0x22,1); port_out(0x70,1,1); port_out(0x71,0x99,1); port_out(0x70,3,1); port_out(0x71,0xff,1); port_out(0x70,5,1); port_out(0x71,0xff,1);
    u64 rang=0; port_out(0x70,12,1); port_in(0x71,1); for(int i=0;i<5;i++){clock_+=clock_second();clock_rings();rang+=port_in(0x71,1)>>5&1;} says("T2",rang==5,"an alarm at second 99 rings each second");
    fflush(stdout); _exit(0);
}
