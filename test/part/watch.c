// watch.c: WATCH (mantle/watch/) on Linux, with Mantle's own scripts for disks (watch.sh builds it). The pendrive is a folder; ask() plays the firmware.
//   watch FOLDER NOW.img [big] [dice N]   FOLDER/mantle/disks/x.img is the disk before; what is different in NOW.img, the "room" writes. Then the look, and every row in a line of its own.
//   "big": the disk counts as a big one, so it goes piece by piece with few boxes. "dice N": before the look N places of the disk are spoiled at random (a stranger's disk): then only the sums must fit, and nothing may break.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <time.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#define signal g_signal
#define abs g_abs
#define exp g_exp
#define raise g_raise
#define select g_select
#include MANTLE_ALL
#undef open
#undef close
#undef rename
#undef time
static char*pen; static struct{int fd;u64 at;char p[500];int dir;}H[300]; static int opens,bad_; static u64 written_disk;
static void name_(u64 w,char*to){int i=0;for(;((unsigned short*)w)[i];i++){int c=((unsigned short*)w)[i];to[i]=c=='\\'?'/':c;}to[i]=0;}
u64 ask(u64 t,u64 off,u64 a,u64 b,u64 c,u64 d,u64 e,u64 f){
 if(t==1){ if(off==40){*(u64*)d=(u64)calloc(c,4096);return *(u64*)d?0:9;} if(off==48||off==72){free((void*)a);return 0;} if(off==64){if(b>3000000000ull)return 9;*(u64*)c=(u64)malloc(b);return *(u64*)c?0:9;} return 0; }
 if(t==2){ if(off==24){memset((void*)a,0,16);*(unsigned short*)a=2027;((u8*)a)[2]=1;((u8*)a)[3]=2;((u8*)a)[4]=18;} return 0; }
 if(t>=16&&t<316){ int h=t-16;
  if(off==8){ char n[400],p[900]; name_(c,n); snprintf(p,900,"%s/%s",pen,n); struct stat s; if(stat(p,&s)){ if(!(d>>63))return 14; if(e&16)mkdir(p,0755); else{int q=open(p,O_CREAT|O_RDWR,0644);if(q<0)return 14;close(q);} stat(p,&s); }
   int k=1; while(k<300&&H[k].p[0])k++; if(k==300){printf("NO  files are left open\n");exit(1);} H[k].at=0;H[k].dir=S_ISDIR(s.st_mode);H[k].fd=H[k].dir?-1:open(p,d&2?O_RDWR:O_RDONLY);strcpy(H[k].p,p);*(u64*)b=16+k;opens++;return 0; }
  if(h&&!H[h].p[0]){printf("NO  a closed file is used\n");exit(1);}
  if(off==16){if(!h)return 0;if(!H[h].dir)close(H[h].fd);H[h].p[0]=0;opens--;return 0;}
  if(off==24){unlink(H[h].p);close(H[h].fd);H[h].p[0]=0;opens--;return 0;}
  if(off==32){ if(H[h].dir){*(u64*)b=0;return 0;} ssize_t r=pread(H[h].fd,(void*)c,*(u64*)b,H[h].at); if(r<0)return 7; H[h].at+=r;*(u64*)b=r;return 0;}
  if(off==40){ if(strstr(H[h].p,"/disks/"))written_disk++; ssize_t r=pwrite(H[h].fd,(void*)c,*(u64*)b,H[h].at); if(r<0)return 7; H[h].at+=r;*(u64*)b=r;return 0;}
  if(off==56){H[h].at=b;return 0;}
  if(off==64){struct stat s;stat(H[h].p,&s);memset((void*)d,0,82);*(u64*)(d+8)=H[h].dir?0:s.st_size;*(u64*)(d+72)=H[h].dir?16:0;*(u64*)(d+56)=s.st_mtim.tv_sec;return 0;}
  return 0; }
 return 1; }
static u64 clock_(void){static u64 n;return n+=1000;}
static u64 dice_=88172645463325252ull; static u64 die(u64 n){ dice_^=dice_<<13; dice_^=dice_>>7; dice_^=dice_<<17; return (dice_>>11)%n; }
static void fail(char*t){printf("NO  %s\n",t);bad_=1;}
// the edges, asked directly: a spoiled disk only seldom hits them
static void edges(u64 size){ u8 b[4200],c[16]; u8*r=(u8*)malloc(1024);                                    // (exactly one record long: one letter further, and the program stops)
 if(!trace_open(0)){fail("it can't be opened again");return;}
 if(trace_get(0,size,b,1)||trace_get(1,size-3,b,4)||trace_get(0,~0ull-1,b,4)||trace_get(1,4,b,~0ull-2)||trace_get(1,~0ull,b,2))fail("it reads behind the end of the disk");
 if(!trace_get(1,size-4,b,4)||!drive_out(0,size-4,c,4)||memcmp(b,c,4))fail("the last four bytes");
 if(trace_owns(size,4096,0)||trace_differs(size+5,~0ull)||trace_owns(~0ull-3,9,0))fail("something behind the end is different");
 #define PIECE(o,kind,len,far,off,in,nl,no) (memset(r,0,1024),put32((u64)r+o,kind),put32((u64)r+o+4,len),r[o+8]=far,r[o+9]=nl,put16((u64)r+o+10,no),put32((u64)r+o+16,in),put16((u64)r+o+20,off),nt_piece(r,1024,o))
 if(PIECE(56,0x80,96,0,24,72,0,24)!=96)fail("a right attribute isn't taken"); if(PIECE(928,0x80,96,0,24,72,0,24)!=96)fail("the last right attribute isn't taken");
 if(PIECE(928,0x80,104,0,24,72,0,24))fail("an attribute longer than its record"); if(PIECE(56,0x80,0xfffffff8,0,24,72,0,24))fail("an attribute of 4 GB"); if(PIECE(56,0x80,0,0,24,0,0,24))fail("an attribute without length: that goes on for ever");
 if(PIECE(56,0x80,96,0,24,73,0,24)||PIECE(56,0x80,96,0,97,0,0,24))fail("what's in an attribute reaches out of it"); if(PIECE(56,0x80,96,0,24,8,40,24))fail("an attribute's name reaches out of it"); if(PIECE(56,0x80,56,1,24,0,0,24))fail("an attribute that lies elsewhere, and has no room to say where");
 free(r); if(trace_work<1000||!trace_step(5)||trace_step(~0ull)||trace_bad!=WS_STRANGE||trace_step(1))fail("the steps aren't counted"); trace_close(); }
int main(int argc,char**argv){
 pen=argv[1]; int big=0,odd=0; u64 spoil=0; for(int i=3;i<argc;i++){ if(!strcmp(argv[i],"big"))big=1; if(!strcmp(argv[i],"odd"))odd=1; if(!strcmp(argv[i],"dice")){ spoil=strtoull(argv[i+1],0,0); dice_^=spoil*0x9e3779b97f4a7c15ull; } }
 orders=(u64)clock_-DO_TICKS; ticks_ms=1000; boot=1; runtime=2; system_table=3; root=16; root_two=0; two_looked=1; me=0; may_default();
 ears=(u64)calloc(1,1024+4096*128); if(big){big_from=1<<20;big_many=16;}
 strcpy((char*)trying_what,"room go w"); if(!note_new()||!extra_take()||!disk_put((u8*)"x.img")){fail("the disk can't be plugged in");return 1;} if(big&&!drive_big(0)){fail("it isn't a big one");return 1;}
 int f=open(argv[2],O_RDONLY); u64 size=drive_(0,D_SIZE); static u8 n[4096],o[4096]; u64 differ=0; char bp[900]; sprintf(bp,"%s/mantle/disks/x.img",pen); int fb=open(bp,O_RDONLY);
 // the "room" writes what is different; here and there also something that is the same as before: that mustn't count
 for(u64 at=0;at<size;at+=4096){ u64 k=size-at>4096?4096:size-at; memset(n,0,4096); memset(o,0,4096); pread(f,n,k,at); pread(fb,o,k,at); if(!memcmp(n,o,4096)&&die(97))continue; if(!drive_in(0,at,n,k)){fail("the room can't write");return 1;} }
 if(spoil){ int many=1+die(40); for(int i=0;i<many;i++){ u64 pg=die(3)?0:die(size/4096); if(pg==0){ u64 t=0; do{pg=die(size/4096);t++; if(!drive_out(0,pg*4096,n,4096))fail("read");}while(t<400&&!(memmem(n,4096,"FILE0",5)||memmem(n,4096,"INDX",4)||pg<40||memmem(n,4096,"\377\377\377\017",4)||memmem(n,4096,"\x0a\xf3",2))); }
   drive_out(0,pg*4096,n,4096); int how=die(4); u64 x=die(4096); if(how==0)n[x]=die(256); if(how==1)*(u64*)(n+(x&~7))=die(2)?die(1<<20):~die(1<<20); if(how==2)*(unsigned*)(n+(x&~3))=die(size/512); if(how==3)memcpy(n+(x&~15),n+(die(4096)&~15),16); if(!drive_in(0,pg*4096,n,4096))fail("write"); } }
 for(u64 at=0;at<size;at+=4096){ u64 k=size-at>4096?4096:size-at; memset(n,0,4096); memset(o,0,4096); if(!drive_out(0,at,n,k))fail("the disk can't be read"); pread(fb,o,k,at); for(int i=0;i<8;i++)if(memcmp(n+i*512,o+i*512,512))differ++; }
 int had=opens; struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a); watch_ends(); clock_gettime(CLOCK_MONOTONIC,&b);
 u64 t=watch_table(); if(!t){fail("there's no table");return 1;} if(opens!=had&&!big)fail("a file was left open");
 static char*did[9]={"?","new","gone","changed","renamed","dates","ran","start","rights"};
 for(int s=0;s<3;s++)for(u64 i=0;i<watch_many(t,s);i++){ u64 r=watch_row(t,s,i); u64 k=get64(r); printf("ROW|%d|%s|%llu|%llu|%llu|%llu|%s|%s\n",s,k<9?did[k]:"??",get64(r+8),get64(r+16),get64(r+24),get64(r+32),(char*)r+WR_PATH,(char*)r+WR_OLD);
   if(!k||k>8)fail("a row that is nothing"); for(char*c=(char*)r+WR_PATH;*c;c++)if(*c<32||*c>126)fail("a wild letter"); }
 printf("LOST|%llu|%llu|%llu\nSUMS|%llu|%llu|%llu|%llu|%llu\nODD|%llu\nSTATE|%llu|%llu\nTIME|%.3f\n",get64(t+W_LOST),get64(t+W_LOST+8),get64(t+W_LOST+16),get64(t+W_SUMS),get64(t+W_SUMS+8),get64(t+W_SUMS+16),get64(t+W_SUMS+24),get64(t+W_ALL_),get64(t+W_ODD),get64(t+W_STATE),get64(t+W_KIND),(b.tv_sec-a.tv_sec)+(b.tv_nsec-a.tv_nsec)/1e9);
 if(!watch_fits(t))fail("the sums don't fit"); if(get64(t+W_ALL_)!=differ&&get64(t+W_STATE)!=WS_NO_MEMORY){printf("(%llu are different)\n",differ);fail("another number of pieces is different");}
 if(get64(t+W_STATE)!=WS_DONE&&!((spoil||odd)&&get64(t+W_STATE)==WS_STRANGE))fail("the look didn't come to its end");
 if(written_disk)fail("something was written into the disk's file");
 // the look changed nothing of what the room sees
 u64 h1=0; lseek(f,0,SEEK_SET); if(!spoil)for(u64 at=0;at<size;at+=4096){ u64 k=size-at>4096?4096:size-at; memset(o,0,4096); pread(f,o,k,at); drive_out(0,at,n,k); if(memcmp(n,o,k))h1++; } if(h1)fail("the room's disk isn't as it was");
 if(!spoil)edges(size);
 printf("END %d\n",bad_); return bad_; }
