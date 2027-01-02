// memory-seniors.c: a room of 64 to 66 MB when memory is nearly full (1), and the picture's window where the room has read before (2), the last line of a table at the room's end (3). Built by memory-seniors.sh. (1 Jan 2027, notes/seniors/7-whole-files.md, file 23)
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include MANTLE
#include "test/rooms/pen.c"
static u64 nb[65536];      // the notebook in which the processor reads how the room is
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;} if(w==DO_READ)return nb[a&65535]; if(w==DO_WRITE)nb[a&65535]=b; return 0;}
// firmware with one hole of HOLE bytes that begins one page behind a round 2 MB; right behind it lies "Golem"
static u8*hole; static u64 HOLE,used;
static u64 pages2(A){u64 n=c*4096;if(a==2)return 14;if(n>(40<<20)){if(n<=HOLE&&!used){used=1;*(u64*)d=(u64)hole;return 0;}return 9;}return pages(a,b,c,d,e,f,g,h,i,j);}
static u64 pfree2(A){if(a==(u64)hole){used=0;return 0;}free((void*)a);return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16];
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages2;B[6]=(u64)pfree2;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;loud=1;
 if(atoi(v[1])==1){
  u64 mb=atoi(v[2]); HOLE=((u64)66<<20)-4096;
  u8*a=mmap(0,80<<20,3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); a=(u8*)(((u64)a+PAGE_BIG-1)/PAGE_BIG*PAGE_BIG); hole=a+4096;
  u8*golem=hole+HOLE; strcpy((char*)golem+100,"GOLEM'S SECRET");
  if(!note_new()||!extra_take()||!memory_take(mb<<20)){printf("%llu MB: no memory\n",mb);return 0;}
  u64 sum=0; printf("room %llu MB: pieces %llu, first %llu KB\n",mb,ram_many,room_first>>10);
  u64 at=(u64)golem-room_at; int in=at<room_first;
  if(!wall_start()){puts("no wall");return 2;}
  u64 l=at<room_size?get64(wall_line(at)):0; int shown=(l&0xffffffffff000)==(u64)golem;
  u8 x[32]={0}; if(at+132<=room_size)ram_out(at+100,x,20);
  printf("  counted as the room's: %d, shown in the wall: %d, a part reads there: \"%.14s\"\n",in,shown,x);
  wall_stop(); memory_wipe(); printf("  after the room is thrown away Golem's memory says: \"%.14s\"\n",golem+100);
  return in||shown||strcmp((char*)golem+100,"GOLEM'S SECRET"); }
 if(atoi(v[1])==2){ // the picture's window comes to a place where the room has read before
  if(!note_new()||!extra_take()||!memory_take(16<<20)||!wall_start())return 2; plugs_start();
  u64 p=0xd0000000; printf("window now at %llx\n",pci_place(PCI_PICTURE_,0));
  outside(p,1); u64 l=wall_line(p); printf("read before: line is ones %d\n",(get64(l)&0xffffffffff000)==rubbish);
  u64 d=0x80000000|pci_spot(PCI_PICTURE_)<<8; pci_out(0xcf8,d|4,4); pci_out(0xcfc,3,2); pci_out(0xcf8,d|16,4); pci_out(0xcfc,p,4);
  printf("window now at %llx\n",pci_place(PCI_PICTURE_,0)); u64 is=get64(wall_line(p));
  int stays=(is&0xffffffffff000)==rubbish&&is&1; printf("the page of ones still lies there for reads: %d\n",stays);
  picture_outside(p,2); is=get64(wall_line(p)); printf("after one write the picture is there: %d\n",(is&0xffffffffff000)==extra(0));
  return stays; }
 if(atoi(v[1])==3){ // the old tree of pages (32 bits), its last table in the room's very last page: what does the BIOS say about the place its last line leads to?
  if(!note_new()||!extra_take()||!memory_take(16<<20)||!wall_start())return 2; plugs_start();
  u64 table=room_size-4096; put32(ram(0x10000+5*4),table|7); put32(ram(table+1023*4),0x30007); put32(ram(table+1022*4),0x31007);
  note_(R_CR0,0x80000011);note_(R_CR4,0);note_(R_CR3,0x10000); u64 last=page_says(5<<22|1023<<12,1)&7,before=page_says(5<<22|1022<<12,1)&7;
  note_(R_CR3,room_size); u64 out=page_says(1<<22,0); // and a tree that lies outside
  printf("the last line of the last page says %llu, the one before it %llu (7 = there); a line outside the room: %llu\n",last,before,out); return last!=7||before!=7||out; }
 return 9; }
