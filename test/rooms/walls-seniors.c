// walls-seniors.c: the processor's side of a room, against Mantle's own scripts, built by walls-seniors.sh.  1: a table of the old tree of pages lies in the room's last page: its last line counts too.  2: a part of the PC breaks while the room rests: it must be said.  3: switches of the third row that the room is told it hasn't got: it can't turn them on, not itself, not through Mantle, not out of a save.  4: movs between the old screen's memory and two pages of a program: the piece on the edge comes from these two pages, and never from the one that lies next to the first.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
static unsigned long long cr4_may_=0x3727ff,rests_(void);      // (which switches this pretend processor has, and what a room does that rests: walls-seniors.sh puts both into native.c)
// (native.c brings Mantle and a pretend processor along; only its own beginning is left out)
#define main native_main
#include "native.c"
#undef main
static u64 breaks; static unsigned long long rests_(void){nb[WHY]=nb[WHY_MORE]=0;nb[0x4404]=0;if(breaks==1)nb[0x4404]=0x80000312;if(breaks==2)nb[WHY]=0x80000029;if(breaks==3)nb[0x4404]=0x80000202;if(!breaks)nb[WHY]=52;return 0;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);B[19]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;said=take(SAID_ROOM+8);dice=77;watch_start();
 int w=atoi(v[1]); u64 bad=0; may_default(); if(w==3)cr4_may_=0x1ff7fff; if(!attack_make(0)){puts("not made");return 2;}
 if(w==1){ // 32 bits, two floors: the program's page 7ff000 is named by the last line of the room's last page
  u64 last=room_size-4096; nb[R_CR0]=0x80010031;nb[0x2806]=0;nb[R_CR3]=0x10000;nb[R_CR4]=0;nb[0x4818]=0xc093; put32(ram(0x10004),last|7); put32(ram(last+1023*4),0x30007);
  if(room_place(0x7ff010)!=0x30010){puts("room_place doesn't find it");bad=1;} if(decode_find(0x7ff010,1)!=0x30010){puts("decode_find doesn't find it");bad=1;}
  put32(ram(0x10004),room_size|7); if(room_place(0x7ff010)!=nowhere()||decode_find(0x7ff010,0)!=not_there()){puts("a table outside the room was read");bad=1;}
  puts(bad?"a page that is there counts as not there":"the last line of the last page counts"); return bad; }
 if(w==2){ // 1: broken while it rests. 2: broken just when going in. 3: only the PC's own call (NMI). 0: the timer
  for(breaks=0;breaks<4;breaks++){ ended=E_NONE; can_rest=1; nb[0x4818]=0xc093;nb[NOT_NOW]=0;nb[PUT_IN]=0; num[num_at(0x17a)]=4; if(!rest_inside()){puts("it didn't rest");return 2;}
   u64 want=breaks==1||breaks==2; if((ended==E_BROKEN)!=want||(want&&num[num_at(0x17a)])){bad=1;printf("%llu: %s\n",breaks,want?"a part of the PC broke while the room rested, and nobody was told":"it wasn't broken");} }
  puts(bad?"broken parts get lost":"a part that breaks while the room rests is said"); return bad; }
 if(w==3){ // 12 longer places, 19 and 22 and 23 and 24: boxes with keys and rights of their own
  for(int b=0;b<25;b++){ u64 bit=1<<b; int may=b<12||b==16||b==17||b==18||b==20||b==21; if(b==6||b==17)continue; nb[R_CR0]=0x31;nb[0x2806]=0;nb[R_CR4]=0x2040;nb[0x6006]=0; put64(boxes,bit);
   int alone=!(nb[0x6002]&bit); int told=switch_told(4)==1; nb[R_CR4]=bit;nb[0x6006]=bit;book_careful(); int saved=(nb[R_CR4]&~cr4_ours()&bit)!=0||(nb[0x6006]&bit)!=0;
   if(!may&&(alone||told||saved)){bad=1;printf("switch %d: %s%s%s\n",b,alone?"the room turns it alone; ":"",told?"Mantle turns it for the room; ":"",saved?"a save turns it on":"");} if(may&&(!told||!saved)){bad=1;printf("switch %d belongs to the room, and it can't turn it\n",b);} }
  puts(bad?"the third row isn't guarded":"the room only has the switches that it's told of"); return bad; }
 if(w==4){ // 402000 lies at 32000, 403000 at 40000 (k=1: it's the system's; k=2: only for reading). At 33000 lies the system's secret
  for(int k=0;k<3;k++)for(int back=0;back<2;back++)for(int size=2;size<9;size*=2)for(int in=1;in<size;in++){
   nb[R_CR0]=0x80010031;nb[R_LONG]=0xd00;nb[R_CR3]=0x10000;nb[R_CR4]=0x20;nb[0x4818]=0xc0f3;nb[0x4816]=0xa0fb;nb[0x6808]=0;nb[HALF_TOLD]=0;nb[PUT_IN]=0;nb[NOT_NOW]=0;nb[R_FLAGS]=2;
   put64(ram(0x10000),0x11007);put64(ram(0x11000),0x12007);put64(ram(0x12000),0x13007);put64(ram(0x12010),0x14007);put64(ram(0x13000+0xa0*8),0xa0007);
   put64(ram(0x14000),0x30007);put64(ram(0x14010),0x32007);put64(ram(0x14018),0x40000|(k==0?7:k==1?3:5));
   u8*o=(u8*)ram(0x30000); int m=0; if(size==2)o[m++]=0x66; if(size==8)o[m++]=0x48; o[m]=0xa5; nb[R_RIP]=0x400000;
   u64 edge=0x403000-in; put64(boxes+48,back?0xa0000:edge);put64(boxes+56,back?edge:0xa0000);put64(boxes+128,0); memset((void*)ram(0x32ff8),0x11,8);memset((void*)ram(0x33000),0x99,8);memset((void*)ram(0x40000),0x22,8);
   u64 known=decode(0xa0000,0xb0000); u64 may=k==0||(k==2&&!back); u64 want=0; for(int i=0;i<size;i++)want|=(u64)(i<in?0x11:0x22)<<i*8;
   if(!may)want=0; u64 got=want; if(known&&(decode_reads||decode_writes)){ if(back){decode_got(0x7777777777777777);got=0;for(int i=0;i<in;i++)got|=((u8*)ram(0x33000-in))[i]!=0x77;for(int i=in;i<size;i++)got|=((u8*)ram(0x40000))[i-in]!=0x77;want=0;}else got=decode_value; if(!may)got=~want; decode_next(); }
   u64 told=nb[PUT_IN]==0x80000b0e&&get64(boxes+128)==0x403000&&nb[0x4018]==5+back*2; u64 near=*(u64*)ram(0x33000)!=0x9999999999999999;
   if(!known||got!=want||told==may||near){if(++bad<7)printf("%d bytes, %d before the edge, %s, next page %s: %s\n",size,in,back?"from the screen":"onto the screen",k==0?"its own":k==1?"the system's":"only for reading",near?"THE SYSTEM'S MEMORY WAS WRITTEN ON":!may?"it went through":"wrong bytes");} }
  puts(bad?"a piece on the edge goes to a neighbour":"a piece on the edge stays in the program's own pages"); return bad!=0; }
 return 9; }
