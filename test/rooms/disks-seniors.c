// disks-seniors.c: nasty wishes to the room's disk chip and to the BIOS's disk calls, against Mantle's own scripts, built by disks-seniors.sh.  1: the quick way's list lies across two pieces of the room's memory.  2: dice on the chip in a room that may only read: its disks must stay as they are.  3: a room is saved while its shared folder is unplugged: it must stay unplugged.  4: a room of 2 GB: its last bytes aren't "nowhere".  5: an ordinary program lets the disk write into its own system's pages (INS).  6: the power goes at each single step while a disk that stays is written back: afterwards it's all old or all new. ("6 1": a big disk, in boxes)  7: the CD is big, the pendrive slow, and the room wants 8 MB in one go: how long is Mantle deaf?  8: nasty things in the middle of such a wish
int fork(void); void _exit(int);
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
// (native.c brings Mantle and a pretend processor along; only its own beginning is left out)
#define main native_main
#include "native.c"
#undef main
#include <setjmp.h>
#include <sys/wait.h>
// the power goes at step "cut" of all that changes the pendrive: half of that write still arrives, and nothing after it
static u64 steps,cut; static jmp_buf dark;
static u64 it_goes(void){if(!cut)return 0;return ++steps>=cut;}
static u64 write2(A){if(it_goes()){u8 half[8];put64((u64)half,get64(b)/2);fwrite_(a,(u64)half,c,d,e,f,g,h,i,j);longjmp(dark,1);}return fwrite_(a,b,c,d,e,f,g,h,i,j);}
static u64 del2(A){if(it_goes())longjmp(dark,1);return fdel(a,b,c,d,e,f,g,h,i,j);}
static u64 name2(A){if(it_goes())longjmp(dark,1);return fset(a,b,c,d,e,f,g,h,i,j);}
static u64 open2(A){if(d>>63&&it_goes())longjmp(dark,1);u64 r=fopen_(a,b,c,d,e,f,g,h,i,j);if(!r){u64*x=(u64*)get64(b);x[3]=(u64)del2;x[5]=(u64)write2;x[9]=(u64)name2;}return r;}
// the firmware has only two pieces of 70 MB; behind each lies "Golem"
static u8 *arena; static u64 r1,r2; enum{REG=70<<20,GAP=2<<20};
static u64 pages2(A){u64 n=c*4096;if(a==2)return 14;if(n>(40<<20)){if(n<=REG&&!r1){r1=1;*(u64*)d=(u64)arena;return 0;}if(n<=REG&&!r2){r2=1;*(u64*)d=(u64)arena+REG+GAP;return 0;}return 9;}return pages(a,b,c,d,e,f,g,h,i,j);}
static u64 pfree2(A){if(a==(u64)arena){r1=0;return 0;}if(a==(u64)arena+REG+GAP){r2=0;return 0;}free((void*)a);return 0;}
static u64 base_; static u8 disk[2][65536];
static void quick(u64 list,u64 go){ide_out(base_+4,list,4);ide_out(base_+2,6,1);ide_out(base_,go,1);}
static void asks(u64 drive,u64 first,u64 n,u64 what){ide_out(base_,0,1);ide_out(0x1f6,0xe0|drive<<4,1);ide_out(0x1f2,n,1);ide_out(0x1f3,first,1);ide_out(0x1f4,first>>8,1);ide_out(0x1f5,0,1);ide_out(0x1f7,what,1);}
static void quick2(u64 list,u64 go){if(list)ide_out(base_+12,list,4);ide_out(base_+10,6,1);ide_out(base_+8,go,1);}
static void put8x(u64 at,u8 v){*(u8*)at=v;}
// the slow pendrive: each byte that is read costs a ten thousandth of a thousandth of a second
static u64 (*fast_)(A); static u64 readslow(A){u64 r=fast_(a,b,c,d,e,f,g,h,i,j);clock_+=get64(b)*ticks_ms/10000;return r;}
static u64 openslow(A){u64 r=fopen_(a,b,c,d,e,f,g,h,i,j);if(!r){u64*x=(u64*)get64(b);if(x[4]!=(u64)readslow){fast_=(void*)x[4];x[4]=(u64)readslow;}}return r;}
// the order itself, in 32 bits with pages: "fetch 1 or 2 bytes from the port" (many: again and again). It lies at 20000, and that page is there. (Mantle reads it since 2 January 2027, and believes nothing that the processor writes about it: mantle/chips/row.c)
static void order_at(u64 m,int many,int bytes){u8*c=(u8*)m+0x20000;int n=0;if(many)c[n++]=0xf3;if(bytes==2)c[n++]=0x66;c[n++]=0x6c+(bytes==2);put32(m+0x10000,0x12007);put32(m+0x12000+0x20*4,0x20007);nb[R_RIP]=0x20000;nb[0x6808]=0;nb[ORDER_LENGTH]=n;nb[HALF_TOLD]=0;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);B[19]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;said=take(SAID_ROOM+8);dice=77;watch_start();loud=getenv("LOUD")!=0;
 int w=atoi(v[1]);
 if(w==3){ // another room changed the folder since. So it's unplugged; and after a save made like that it must still be
  static u8 small[65536]; for(int i=0;i<65536;i++)small[i]=1+i%250; write_file((u8*)"mantle\\disks\\small.img",small,65536); shared_new((u8*)"box",9); char*t="shared box\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));
  may_default();may_read((u8*)"r"); if(!attack_make(0)||!disk_put((u8*)"small.img")||!shared_put((u8*)"box",0)){puts("not made");return 2;} put64(room_note+NOTE_KIND,KIND_PC);plugs_start();may_default();room_pause();
  if(!save_room()||!load_room()||!drive_(DRIVE_SHARED,D_AT)){puts("the folder didn't come back, though nobody had changed it");return 1;}
  u8*f=read_file(shared_path((u8*)"box"));u64 size=file_size;f[70000]^=0x55;write_file(shared_path((u8*)"box"),f,size);
  for(int i=0;i<3;i++){ put64(room_note+NOTE_KEPT,0); if(i&&!save_room()){puts("not saved");return 2;} if(!load_room()){puts("not loaded");return 2;}
   if(drive_(DRIVE_SHARED,D_AT)){printf("after %d saves without the folder it's plugged in again, under a system that remembers the old one\n",i);return 1;} }
  shared_again(); if(!drive_(DRIVE_SHARED,D_AT)){puts("and after a restart it doesn't come back");return 1;} puts("the folder stays unplugged until the room restarts"); return 0; }
 if(w==4){ // pages are on, and the tree is empty: nothing is anywhere. One byte from the disk to such a place may go nowhere, and it isn't lost
  disk_big("mantle\\disks\\small.img",65536); may_default(); if(!attack_make(0)||!disk_put((u8*)"small.img")){puts("not made");return 2;} plugs_start(); for(int i=0;i<512;i++)disk_sector(3)[i]=0xa0+i%16;
  room_size=(u64)2<<30; u8*big=mmap(0,room_size,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0); if(big==MAP_FAILED){puts("no memory");return 2;} ram_many=1;ram_at[0]=room_at=(u64)big;ram_from[0]=0;room_first=room_size;
  u8*last=big+room_size-1; last[0]=0x11; nb[R_CR0]=0x80000031;nb[0x2806]=0;nb[R_CR3]=0x10000;nb[R_CR4]=0;nb[0x440e]=1<<7;nb[R_FLAGS]=2;nb[0x4816]=0xc09b;nb[0x4800]=0xffffffff;nb[0x4814]=0xc093;nb[0x6806]=0;put64(boxes+8,1);put64(boxes+56,0x400000);
  ide_out(0x1f6,0xe0,1);ide_out(0x1f2,1,1);ide_out(0x1f3,3,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f7,0x20,1);
  order_at(room_at,0,1); u64 went=many_bytes(0x1f0,1,1<<3|1<<4); u64 next=ide_in(0x1f0,2)&255; printf("the order: %s; the room's last byte is %02x (it was 11); the disk's next byte is %02x (a0 is the first)\n",went?"over, or the room was told":"no such memory",last[0],(int)next);
  // the same with pages for the last piece: the decoder must find every byte there
  put32((u64)big+0x10000+511*4,0x11007); put32((u64)big+0x11000+1023*4,0x7ffff007); u64 lost=0; for(u64 i=0;i<4096;i++)if(decode_find(0x7ffff000+i,0)==not_there())lost++; printf("bytes of the room's last page that count as not there: %d\n",(int)lost);
  return last[0]!=0x11||next!=0xa0||lost; }
 if(w==5){ // pages on (32 bits), and all four belong to the room. 400000: only for the system; 401000: may only be read; 402000: the program's own; 403000: isn't there
  disk_big("mantle\\disks\\small.img",65536); may_default(); if(!attack_make(0)||!disk_put((u8*)"small.img")){puts("not made");return 2;} plugs_start(); for(int i=0;i<1024;i++)disk_sector(3)[i]=0xa0;
  put32(room_at+0x10004,0x11007); put32(room_at+0x11000,0x30003); put32(room_at+0x11004,0x31005); put32(room_at+0x11008,0x32007); u64 bad=0;
  for(int many=0;many<2;many++)for(int k=0;k<8;k++){ u64 user=k<4; u64 page=0x400000+k%4*0x1000; u8*to=(u8*)room_at+0x30000+k%4*0x1000; to[0]=0x11;
   nb[R_CR0]=0x80010031;nb[0x2806]=0;nb[R_CR3]=0x10000;nb[R_CR4]=0;nb[0x440e]=1<<7;nb[R_FLAGS]=2|3<<12;nb[0x4818]=user?0xc0f3:0xc093;nb[0x4816]=user?0xc0fb:0xc09b;nb[0x4800]=0xffffffff;nb[0x4814]=0xc093;nb[0x6806]=0;nb[PUT_IN]=0;put64(boxes+8,4);put64(boxes+56,page);put64(boxes+128,0);
   ide_out(0x1f6,0xe0,1);ide_out(0x1f2,1,1);ide_out(0x1f3,3,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f7,0x20,1);
   u64 may=k==2||k==4||k==6; order_at(room_at,many,2); many_bytes(0x1f0,2,1|1<<3|1<<4|many<<5); u64 wrote=to[0]==0xa0; u64 told=(nb[PUT_IN]&0xffffffff)==0x80000b0e&&get64(boxes+128)==page&&nb[0x4018]==(k%4!=3)+2+user*4;
   if(wrote!=may||(!may&&!told)){bad=1;printf("%s, %s: %s\n",user?"an ordinary program":"the system",k%4==0?"the system's page":k%4==1?"a page only for reading":k%4==2?"an ordinary page":"a page that isn't there",wrote?"WRITTEN":told?"refused":"not told why");} }
  puts(bad?"the room's own walls don't hold":"the room's own walls hold"); return bad; }
 if(w==6){ // 1 MB, and every third piece written on. One child for each step
  u64 big=n>2&&atoi(v[2]); enum{LONG=1<<20}; static u8 was[LONG],is[LONG],got[LONG]; int olds=0,news=0,bad=0; loud=0;
  for(u64 at=1;at<3000;at++){ fflush(stdout); int kid=fork(); if(!kid){
    if(big){big_from=65536;big_many=16;} RT[1]=(u64)open2; for(int i=0;i<LONG;i++)was[i]=is[i]=i*7+i/4096; write_file((u8*)"mantle\\disks\\stay.img",was,LONG); char*t="disk stays yes\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));
    may_default();may_read((u8*)"r"); if(!attack_make(0)||!disk_put((u8*)"stay.img")||!may_stays()||drive_big(0)!=big)_exit(9); put64(room_note+NOTE_KIND,KIND_PC);plugs_start();may_default();room_pause();
    for(int k=0;k<256;k+=3){for(int i=0;i<4096;i++)is[k*4096+i]=k+i/9;if(!drive_in(0,k*4096,is+k*4096,4096))_exit(9);}
    cut=at; int off=setjmp(dark); if(!off)disk_goes_back(); u64 over=!off; cut=0; big_waits=0;
    // the next day: everything in memory is gone. Somebody wants this disk
    room_note=0; ram_many=0; room_size=0; pipe_memory=0; if(!note_new()||!disk_put((u8*)"stay.img"))_exit(5);
    if(drive_(0,D_SIZE)!=LONG||!drive_out(0,0,got,LONG))_exit(6); int a=!memcmp(got,was,LONG),b=!memcmp(got,is,LONG); if(over)_exit(b?3:7); _exit(a?1:b?2:8); }
   int how; waitpid(kid,&how,0); how=WIFEXITED(how)?WEXITSTATUS(how):99; if(how==1)olds++; else if(how==2)news++; else if(how==3){printf("the power went at %d steps: %d times it's the old disk, %d times the new one\n",(int)at-1,olds,news);return bad||!olds||!news;} else {printf("step %d: %s (%d)\n",(int)at,how==8?"HALF OLD, HALF NEW":how==5?"the disk doesn't start any more":"wrong",how);if(++bad>8)return 1;} }
  puts("it never ended"); return 1; }
 if(w==7||w==8){ // a pendrive that gives 10 MB in a second, and a CD of 8 MB that lies there in pieces. ticks_ms: 1000 ticks are a thousandth of a second
  enum{CD=8<<20}; static u8 cd[CD],small[65536]; for(int i=0;i<CD;i++)cd[i]=i*7+i/4096+1; for(int i=0;i<65536;i++)small[i]=1+i%250; ticks_ms=100000; loud=0; clock_=1;
  write_file((u8*)"mantle\\disks\\long.iso",cd,CD); write_file((u8*)"mantle\\disks\\small.img",small,65536); big_from=65536; big_many=16; RT[1]=(u64)openslow;
  may_default(); if(!attack_make(0)||!disk_put((u8*)"small.img")||!disk_put((u8*)"long.iso")||!drive_big(DRIVE_CD)){puts("not made");return 2;} put64(room_note+NOTE_KIND,KIND_PC); plugs_start(); put32(extra(X_PCI)+PCI_DISK*1024+4,7); base_=pci_place(2,4);
  int bad=0; u64 worst=0,turns=0; u64 to=0x100000; // 128 lines of 64 KB, two places in turn; so at the end the last two pieces lie there
  #define LIST for(int i=0;i<128;i++){put32(ram(0x1000+i*8),to+(i%2)*65536);put32(ram(0x1004+i*8),i==127?0x80000000:0);}
  #define WISH {u8 pk[12]={0xa8,0,0,0,0,0,0,0,16,0,0,0}; quick2(0,0); ide_out(0x376,0,1); ide_out(0x176,0xa0,1);ide_out(0x171,1,1);ide_out(0x177,0xa0,1);for(int i=0;i<12;i+=2)ide_out(0x170,pk[i]|pk[i+1]<<8,2);}
  #define WORKS (ide_in(base_+10,1)&1)
  #define TIMED(x) {u64 was=clock_;x;u64 took=clock_-was;if(took>worst)worst=took;}
  LIST WISH ide_in(0x177,1); LIST WISH // (the first one only hears that the CD is new)
  TIMED(quick2(0x1000,9)) while(WORKS&&turns<100000){TIMED(ide_beat())turns++;}
  int same=!memcmp((u8*)ram(to),cd+CD-131072,65536)&&!memcmp((u8*)ram(to+65536),cd+CD-65536,65536);
  printf("8 MB in %d goes, the longest took %d thousandths of a second; the chip says %s; what arrived is %s\n",(int)turns+1,(int)(worst/ticks_ms),ide_in(base_+10,1)&2?"wrong":"good",same?"right":"WRONG");
  if(w==7)return worst/ticks_ms>50||!same||ide_in(base_+10,1)!=4;
  #define HALF {LIST WISH quick2(0x1000,9); for(int i=0;i<5;i++)ide_beat(); if(!WORKS){puts("it isn't in the middle");return 2;}}
  #define REST {int i=0;while(WORKS&&i++<100000)ide_beat();}
  #define SAY(ok,what) {int o=(ok);printf("%s  %s\n",o?"ok":"NO",what);if(!o)bad=1;}
  #define RIGHT (!memcmp((u8*)ram(to),cd+CD-131072,65536)&&!memcmp((u8*)ram(to+65536),cd+CD-65536,65536)&&ide_in(base_+10,1)==4)
  HALF ide_out(0x176,0xb0,1);ide_out(0x177,0xec,1);ide_out(0x172,3,1); quick2(0x9000,9); REST SAY(RIGHT,"another drive, another order, another list and another go in the middle: nothing of it counts")
  HALF quick2(0x1000,0); SAY(!WORKS&&ide_in(0x376,1)==0x51,"go is taken back: broken off, and the drive says so") memset((void*)ram(to),0x33,131072); for(int i=0;i<50;i++)ide_beat(); quick2(0x1000,9); int quiet=1;for(int i=0;i<131072;i++)if(*(u8*)ram(to+i)!=0x33)quiet=0; SAY(quiet,"  and nothing more arrives afterwards, not even after a new go")
  LIST WISH quick2(0x1000,9); REST SAY(RIGHT,"  and the next wish works")
  HALF ide_out(0x376,4,1); SAY(!WORKS,"the restart button in the middle") ide_out(0x376,0,1); LIST WISH quick2(0x1000,9); REST SAY(RIGHT,"  and the next wish works")
  HALF ide_out(0x177,8,1); SAY(!WORKS,"begin anew, just you") LIST WISH quick2(0x1000,9); REST SAY(RIGHT,"  and the next wish works")
  HALF for(int i=0;i<128;i++)put32(ram(0x1000+i*8),room_size-4096); REST SAY(ide_in(base_+10,1)==6,"the list leads out of the room in the middle: refused")
  HALF put8x(pci_page(PCI_DISK)+4,1); for(int i=0;i<20;i++)ide_beat(); SAY(WORKS,"the chip may not reach into the memory any more: it waits") put8x(pci_page(PCI_DISK)+4,7); REST SAY(RIGHT,"  and when it may again, it goes on")
  HALF u64 eaten=ide(1,I_MOVED); room_pause(); drives_rest(); if(!save_room()||!load_room()){puts("not saved, or not loaded");return 2;} SAY(WORKS&&ide(1,I_MOVED)==eaten,"saved and loaded in the middle: it's still at it") REST SAY(RIGHT,"  and gets to its end")
  // writing: in the middle the room loses its right to write (as a save written by hand could claim)
  ticks_ms=1; u8 was[65536]; for(int i=0;i<16;i++){put32(ram(0x1000+i*8),0x8000);put32(ram(0x1004+i*8),4096|(u64)(i==15)<<31);} memset((void*)ram(0x8000),0x5a,4096);
  asks(0,0,128,0xca); quick(0x1000,1); if(!(ide_in(base_+2,1)&1)){puts("the writing isn't in the middle");return 2;} put64(extra(X_MAY)+MA_NO_WRITE,1); drive_out(0,0,was,65536); for(int i=0;i<100;i++)ide_beat(); u8 now[65536]; drive_out(0,0,now,65536);
  SAY(!memcmp(was,now,65536)&&was[0]==0x5a&&now[65535]!=0x5a&&!(ide_in(base_+2,1)&1),"the right to write is gone in the middle: not one byte more") put64(extra(X_MAY)+MA_NO_WRITE,0);
  // dice: notes as a hostile save could have them
  srand(5); u64 ends=0; u64 odd[]={0,1,7,4095,4096,8191,8192,65535,65536,0xfffffffc,0xffffffffffffffff,0x8000000000000000,room_size-4,room_size-8,room_size,CD,CD-1,CD+1};
  for(int i=0;i<300000;i++){ u64 c=rand()%2; for(u64 a=I_FLIES;a<=I_MOVED;a+=8)ide_put(c,a,rand()%2?odd[rand()%18]:rand()%70000); ide_put(c,I_FLIES,1);ide_put(c,I_DOES,QUICK_READ+rand()%2);ide_put(c,I_GO,rand()%4?9:1);ide_put(c,I_FIRST,rand()%2?odd[rand()%18]:rand()%200);ide_put(c,I_LEFT,rand()%2?odd[rand()%18]:rand()%200);ide_put(c,I_FROM,rand()%2);ide_put(c,I_DRIVE,rand()%2<<4);
   u8 ln[8];put32((u64)ln,rand()%2?odd[rand()%18]:rand()%0x100000);put32((u64)ln+4,rand());ram_in(rand()%70000&~3,ln,8); ide_beat(); if(!ide(c,I_FLIES))ends++; ide_put(c,I_FLIES,0); }
  printf("ok  300000 crooked notes, as from a save by hand: nothing outside its memory (%d of them came to an end)\n",(int)ends); return bad; }
 B[5]=(u64)pages2;B[6]=(u64)pfree2; if(!nettest_begin()){puts("no begin");return 2;}
 arena=mmap(0,2*(REG+GAP)+(4<<20),3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);arena=(u8*)(((u64)arena+PAGE_BIG-1)/PAGE_BIG*PAGE_BIG);
 if(!memory_take(128<<20)||ram_many<2){puts("no memory in pieces");return 2;}
 for(u64 d=0;d<2;d++){if(!drive_take(d,65536,0))return 2;for(int i=0;i<65536;i++)disk[d][i]=1+d+i%250;memcpy((void*)drive_(d,D_AT),disk[d],65536);}
 ide_start(); pci_start(); put32(extra(X_PCI)+PCI_DISK*1024+4,7); base_=pci_place(2,4); if(!base_)return 2;
 u8*behind=(u8*)room_at+room_first;                        // what lies behind the first piece belongs to Golem
 if(w==1){ // the list's one line begins 4 bytes before the end of the first piece. Its second half (how many bytes, and "the last one") is on the next piece
  u64 bad=0; for(u64 golem=16;golem<=512;golem=golem*2){
   put32((u64)behind,golem|0x80000000); put32(ram(room_first-4),0x8000); put32(ram(room_first),512|0x80000000); memset((void*)ram(0x8000),0,512);
   asks(0,3,1,0xc8); quick(room_first-4,9); int got=0; while(got<512&&((u8*)ram(0x8000))[got])got++;
   printf("the room's list says 512; behind the piece Golem has the number %3llu; carried: %d bytes, the chip says %s\n",golem,got,ide_in(base_+2,1)&2?"wrong":"good"); if(got!=512||memcmp((void*)ram(0x8000),disk[0]+3*512,512))bad=1; }
  // and a list whose second half would lie outside the room is refused
  put32(ram(room_size-4),0x8000); memset((void*)ram(0x8000),0,512); asks(0,3,1,0xc8); quick(room_size-4,9); if(!(ide_in(base_+2,1)&2)||*(u8*)ram(0x8000)){puts("a list half outside was taken");bad=1;}
  puts(bad?"what lies behind the piece was taken for the room's list":"the list comes from the room alone"); return bad; }
 if(w==2){ // a room that may only read: a million nasty things to the chip, and to the BIOS's own way
  put64(extra(X_MAY)+MA_NO_WRITE,1); if(!may_not_write()){puts("it isn't read only");return 2;} memset(behind,0x77,4096); srand(atoi(v[2])); u64 reads=0;
  static u8 orders_[]={0x20,0x24,0xc4,0x29,0x30,0x34,0xc5,0x39,0xc8,0x25,0xca,0x35,0xca,0x35,0xec,0xc6,0x91,0x90,0xa0,0x08,0xef,0x40,0x27};
  for(int i=0;i<1000000;i++){ int k=rand()%12; u64 c=rand()%8==0; u64 p=c?0x170:0x1f0;
   if(k<2)ide_out(p+6,(rand()%2?0xe0:0xa0)|(rand()%2)<<4|rand()%2,1); else if(k<4)ide_out(p+1+rand()%5,rand()%3?rand()%5:rand(),1);
   else if(k<6)ide_out(p+7,orders_[rand()%sizeof orders_],1); else if(k==6){u64 at=rand()%4?0x1000+rand()%64*4:room_first-4*(rand()%4); u8 line[8]; put32((u64)line,rand()%3?rand()%0x100000:room_first-rand()%2048); put32((u64)line+4,(rand()%2048)|(u64)(rand()%2)<<31); ram_in(at,line,8); ide_out(base_+c*8+4,at,4);}
   else if(k==7)ide_out(base_+c*8,rand()%2?1:9,1); else if(k==8)ide_out(p+0x206,rand()%6?0:4,1); else if(k<11){for(int j=rand()%600;j>=0;j--){if(rand()%2)ide_out(p,rand(),2);else ide_in(p,2);if(j%64==0&&rand()%9==0)ide_out(p+6,0xe0|(rand()%2)<<4,1);}}
   else disk_moves(rand()%2,3,rand()%200,rand()%4,rand()%0x100000);
   if(ide(c,I_STANDS)&4&&!(ide(c,I_STANDS)&2))reads++;
   if(ide(c,I_END)>I_BOX_SIZE&&ide(c,I_DOES)&&ide(c,I_DOES)<QUICK_READ){puts("the box is too small");return 1;}
   if(i%1000==0)for(u64 d=0;d<2;d++)if(memcmp((void*)drive_(d,D_AT),disk[d],65536)){printf("drive %llu was written on (after %d things)\n",d,i);return 1;} }
  for(int i=0;i<4096;i++)if(behind[i]!=0x77){puts("Golem's memory was written on");return 1;}
  for(u64 d=0;d<2;d++)if(memcmp((void*)drive_(d,D_AT),disk[d],65536)){puts("written on");return 1;}
  printf("read only holds (the quick way went well %llu times)\n",reads); return !reads; }
 return 9; }
