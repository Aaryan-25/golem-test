// chips-seniors.c: picture, keys and clocks of a room, against Mantle's own scripts, built by chips-seniors.sh.  1: a program asks the BIOS to write 4000 letters into the biggest picture, and all of them mean "one line down": Mantle must be back soon, or Esc and F12 wait. And an ordinary text of 4000 letters is still written to its end.  2: dice turn all switches of picture, keys, mouse and clocks, 60000 times, with a BIOS (2 1) and a UEFI (2 2), and between that the picture is drawn, the beats are looked at, and the room stands still and goes on: nothing divides by 0, nothing lies outside, and no step takes long.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
// (native.c brings Mantle and a pretend processor along; only its own beginning is left out)
#define main native_main
#include "native.c"
#undef main
static double now_(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
// a text of n letters at 2000:0, written by call 10 with 13 in ah, from the top left on
static double text_(int l,int n){for(int i=0;i<n;i++)((u8*)ram(0x20000))[i]=l;note_(0x6806,0x20000);put64(boxes+B_AX,0x1301);put64(boxes+B_BX,7);put64(boxes+B_CX,n);put64(boxes+B_DX,0);put64(boxes+B_BP,0);double t=now_();call_screen();return now_()-t;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);B[19]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;said=take(SAID_ROOM+8);dice=77;watch_start();
 int w=atoi(v[1]); u64 bad=0; may_default(); if(!attack_make(0)){puts("not made");return 2;}
 if(w==1){
  screen_new(); if(!picture_big(0x118,0)){puts("no big picture");return 2;}
  double one=now_();for(int i=0;i<20;i++)letters_up(1);one=(now_()-one)/20; double all=text_(10,4000);
  printf("one line up: %.2f ms; 4000 of them in one call: %.0f ms, as long as %.0f\n",one,all,all/one); if(all>one*200)bad=1;
  text_('A',4000); if(pad2(0x50)!=24<<8){printf("an ordinary text ends at %llx\n",(unsigned long long)pad2(0x50));bad=1;}
  puts(bad?"one call keeps Mantle busy, and Esc waits":"no text keeps Mantle busy for long"); return bad; }
 if(w==2){
  int uefi=atoi(v[2])==2; put64(room_note+NOTE_KIND,KIND_PC); put64(room_note+NOTE_UEFI,uefi); plugs_start(); if(!uefi)screen_new(); nb[R_CR0]=0x80000011; double worst=0; const char*what=""; u64 seen=0; srand(5);
  static int p_[]={0x3c0,0x3c2,0x3c4,0x3c5,0x3c6,0x3c7,0x3c8,0x3c9,0x3ce,0x3cf,0x3d4,0x3d5,0x3da,0x40,0x42,0x43,0x61,0x60,0x64,0x70,0x71,0x20,0x21,0xa0,0xa1,0xcf8,0xcfc,0x1ce,0x1cf};
  static int sizes[]={0,1,8,63,64,65,320,641,800,1023,1024,1280,1281,4096,65535}; static int bits_[]={0,8,8,16,16,32,32,24};
  for(int i=0;i<60000;i++){ int r=rand()%100; u64 a=rand()&255; double t=now_(); const char*did="a port";
   if(r<45){int q=p_[rand()%29]; if(q==0x64&&a==0xfe)a=0; u64 many=1+rand()%2; if(q==0xcf8){a=0x80008000|(rand()&0x3c);many=4;} if(q==0xcfc){a=(u64)rand()<<4;many=4;} if(q>=0x1ce&&q<0x1d0){a=rand()&15;many=2;} port_out(q,a|(u64)(rand()&255)<<8,many); port_in(q,1); }
   else if(r<60&&uefi){port_out(0x1ce,1+rand()%9,2);u64 n=port_in(0x1ce,2);port_out(0x1cf,n==3?bits_[rand()%8]:n==4?rand()&255:sizes[rand()%15],2);}
   else if(r<60){ put64(boxes+B_AX,rand()%2?0x4f00|rand()%10:rand()&0x1fff); put64(boxes+B_BX,rand()%3?0x100|big_numbers[rand()%9]:rand()&0xffff); put64(boxes+B_CX,rand()%2?rand()&0xffff:rand()&255); put64(boxes+B_DX,rand()%2?rand()&0xffff:rand()&255); note_(0x6806,0x20000); put64(boxes+B_BP,0); put64(boxes+B_DI,0x8000); did="a call of the BIOS"; call_screen(); }
   else if(r<75){ int at=(rand()%64)*16; u64 x=rand()%3?rand()&7:(u64)rand()<<1; if(rand()%4)apic_writes(at,x); else board_told(rand()%2*16,x); apic_says(at); }
   else if(r<88){ did="a picture"; seen+=picture_draw(rand()%8==0); }
   else if(r<97){ did="the beats"; nb[PUT_IN]=0;nb[R_FLAGS]=0x202;nb[NOT_NOW]=0; tell_room(); if(!nap_(0)){puts("no time at all");bad=1;} if(chip(C_BEATS+B_NEXT))chip_put(C_BEATS+B_NEXT,chip(C_BEATS+B_NEXT)-ticks_ms*(rand()%200)); if(rand()%9==0){did="its count moved";clock_moved((u64)rand()<<(rand()%40));} }
   else if(r<98){ did="standing still"; time_stops(); time_goes_on(); if(rand()%2)for(int k=0;k<4;k++)card_big_put(V_BIG+8*(rand()%8),rand()%2?sizes[rand()%15]:(u64)rand()<<(rand()%33)); plugs_wake(); }
   else { did="keys"; key_into(rand()%300); mouse_moved(rand()%900-450,rand()%900-450,rand()&7); mouse_beat(); mouse_in(0x60,1); screen_draw(0); }
   t=now_()-t; if(t>worst){worst=t;what=did;} }
  printf("%llu pictures; the longest step: %.0f ms, %s\n",(unsigned long long)seen,worst,what); if(worst>500||!seen)bad=1;
  puts(bad?"the switches can stop Mantle":"whatever the switches say, Mantle goes on"); return bad; }
 return 9; }
