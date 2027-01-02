// fault-seniors.c: two faults that some processors have (mantle/keeping/fresh.c), built by fault-seniors.sh. For each pretend processor: is there a line of 2 MB in the wall that may be run? And is the first fast store emptied at EACH way into the room? A processor without the faults must get exactly what it got before.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static unsigned long long ins,cured,says_7,says_1,says_a; static void way_in(void);
#define main native_main
#include "native.c"
#undef main
static void way_in(void)      // the processor goes in: does its list say "empty it", or was all of the 64 KB read since the last time?
{ ins++; u64 at=nb[0x200a]; if(nb[0x4014]==1&&!(at&15)&&get64(at)==0x10b&&get64(at+8)==1){cured++;return;} extern u64 reads_; if(reads_>=1024)cured++; reads_=0; }
int main(int n,char**v){
 begin_(); int bad=0; static struct{char*name;u64 one,seven,a;int pages,store;}P[]={
  {"the Dell (Celeron N3350), which says nothing",0x506c9,0,0,0,0},{"the Dell, with a newer BIOS",0x506c9,1<<29,0,0,0},{"the Asus (Core, 10th generation)",0xa0652,1<<28|1<<29,0x2b,1,0},{"Skylake, newest BIOS",0x506e3,1<<28|1<<29,0,1,1},{"Haswell, old BIOS",0x306c3,0,0,1,1},{"Ice Lake, a server",0x606a6,1<<28|1<<29,0x6b,0,0},{"Skylake, below somebody who empties it already",0x506e3,1<<28|1<<29,8|64,0,0}};
 for(int i=0;i<7;i++){ says_1=P[i].one;says_7=P[i].seven;says_a=P[i].a; num[num_at(0x10a)]=says_a; ins=cured=0; may_default(); if(!room_make(16<<20,m_sum,0)){puts("not made");return 2;}
  u64 big=0,small=0; u64*t3=(u64*)wall_top; for(int a=0;a<512;a++)if(t3[a]&7){u64*t2=(u64*)(t3[a]&0xffffffffff000);for(int b=0;b<512;b++)if(t2[b]&7){u64*t1=(u64*)(t2[b]&0xffffffffff000);for(int c=0;c<512;c++)if(t1[c]&7){if(t1[c]&128){if(t1[c]&4)big++;}else small++;}}}
  for(int q=0;q<50;q++){chip_put(C_RESTS,q&1);room_run(5);} int right=wall_right(); int good=right&&ins>20&&(P[i].pages?!big:big>0)&&cured==(P[i].store?ins:0); bad|=!good;
  printf("%s %s: lines of 2 MB that may be run %llu, tables %llu; ways in %llu, emptied %llu\n",good?"ok ":"NO ",P[i].name,big,small,ins,cured); room_end(); }
 return bad; }
