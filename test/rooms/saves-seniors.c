// saves-seniors.c: saves written by hand, against Mantle's own scripts, built by saves-seniors.sh.  1: a list of saves with the longest names.  2: a disk chip that says it's doing "9", in a room that may only read.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include MANTLE
#include "test/rooms/pen.c"
u64 order(u64 which,u64 a,u64 b,u64 c){if(which==DO_TICKS){clock_+=700;return clock_;}return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16];
static u8 save[PAGE+8*SAVE_LINE+8]; static u64 long_;
static void piece(u64 number,u8*p){put64((u64)save+long_,number);memcpy(save+long_+8,p,PAGE);long_+=SAVE_LINE;}
static void begin(u64 size){memset(save,0,sizeof save);strcpy((char*)save,"GOLEMROOM-2");put64((u64)save+NOTE_SIZE,size);put64((u64)save+NOTE_KIND,2);long_=PAGE;}
static u8*drive(u64 d){return save+NOTE_DISK+d*D_STEP;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;loud=1;dice=77;ticks_ms=1000000;
 int w=atoi(v[1]);
 if(w==1){ // three names of 59 letters each. Nobody loads it: somebody only looks at the list
  begin(2<<20);for(u64 d=0;d<3;d++)memset(drive(d)+D_NAME,'a'+d,59);
  write_file((u8*)"mantle\\saves\\hand.room",save,long_+8);
  if(saves_count()!=1||!save_look(0)){puts("the list doesn't see it");return 2;}
  printf("in words: %d letters, the box has %d\n",(int)strlen((char*)save_kind),(int)sizeof save_kind);
  return strlen((char*)save_kind)>=sizeof save_kind; }
 if(w==2){ // the room's settings: only reading. The save says the disk chip is in the middle of a "9" (6 reads, 7 writes)
  u64 bad=0; char*t="shared box\ndisk read only yes\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));
  static u8 disk[65536]; for(int i=0;i<65536;i++)disk[i]=i*7; write_file((u8*)"mantle\\disks\\small.img",disk,65536); shared_new((u8*)"box",9);
  for(u64 second=0;second<2;second++)for(u64 does=QUICK_READ;does<12;does++){
   begin(2<<20); static u8 p[PAGE];
   strcpy((char*)drive(0)+D_NAME,"small.img");put64((u64)drive(0)+D_SIZE,65536);put64((u64)drive(0)+D_MARK,disk_marks(disk,65536));strcpy((char*)drive(1)+D_NAME,"box");
   memset(p,0,PAGE);put64((u64)p,0x2000|(u64)0x80000200<<32);piece(0x1000,p);                       // the chip's list: 512 bytes at 2000
   memset(p,'X',PAGE);piece(0x2000,p);
   memset(p,0,PAGE);put64((u64)p+MA_KNOWN,1);strcpy((char*)p+MA_NAME,"r");strcpy((char*)p+MA_SHARED,"box");put64((u64)p+MA_NO_WRITE,1);piece(of_extra()+X_MAY,p);
   memset(p,0,PAGE);put64((u64)p+I_DOES,does);put64((u64)p+I_LEFT,1);put64((u64)p+I_FIRST,5);put64((u64)p+I_LIST,0x1000);put64((u64)p+I_DRIVE,second<<4);piece(of_extra()+X_IDE,p);
   memset(p,0,PAGE);u64 at=(u64)p+PCI_DISK*1024;put32(at,0x71118086);put32(at+4,7);put32(at+32,0xc001);piece(of_extra()+X_PCI,p);
   memset(p,0,PAGE);put64((u64)p+PCI_SIZES-8192+PCI_DISK*48+32,16);piece(of_extra()+X_PCI+8192,p);
   put64((u64)save+long_,all_marks(save,long_)); pipe_memory=save;pipe_long=long_+8; loud=0;
   if(!load_from(0)){puts("it wasn't loaded");return 2;} if(!may_not_write()||!drive_(second,D_AT)){puts("the room isn't as it should be");return 2;}
   pipe_memory=0; u8 was[512],is[512]; drive_out(second,5*512,was,512);
   plugs_out(0xc000,does==QUICK_READ?9:1,1); drive_out(second,5*512,is,512); int hurt=memcmp(was,is,512)!=0; loud=1;
   if(hurt){printf("%s, doing %d: WRITTEN, though it may only read\n",second?"the shared folder":"the disk",(int)does);bad=1;}
   if(does==QUICK_READ&&memcmp((u8*)ram(0x2000),was,512)){puts("and honest reading doesn't work");bad=1;}
   memory_wipe();note_wipe(); }
  if(!bad)puts("nothing was written, and reading works"); return bad; }
 return 9; }
