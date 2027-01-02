// lists-seniors.c: what a stranger wrote must not look like a line of ours. Built by lists-seniors.sh.
// 1: names and dates with line ends in a save and in a last moment: "mantle saves" (S5).  2: a save that brings its own lines for the list of the internet (S6).  3: the permission UEFI in a room's settings.  4: a changed file in mantle\net.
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
static char*shown(void(*what)(void)){page_begin();what();page_text[page_length]=0;char*t=(char*)page_text;page_text=0;return t;}
static int odd(char*t){for(;*t;t++)if(*t!='\n'&&(*t<32||*t>126))return 1;return 0;}
static int lines(char*t){int n=0;for(;*t;t++)n+=*t=='\n';return n;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;loud=1;dice=77;ticks_ms=1000000;
 int w=atoi(v[1]),bad=0;
 if(w==1){
  begin(2<<20);strcpy((char*)drive(0)+D_NAME,"a.img\n    mine   2026-01-01\b\b\x1b[2J  9 KB");strcpy((char*)save+NOTE_DATE,"2026\nDone.\r\t");
  write_file((u8*)"mantle\\saves\\hand.room",save,long_+8);
  write_file((u8*)"mantle\\rooms\\r.txt",(u8*)"disk a.img\n",11); static u8 h[3*PAGE];strcpy((char*)h,"GOLEMLAST-1");strcpy((char*)h+L_DATE,"2026\n    false one"); write_file((u8*)"mantle\\saves\\r.last",h,2*PAGE+8);
  char*t=shown(saves_show);puts(t); // three lines: a headline, and the save. With a last moment that can be read: five at most
  if(lines(t)>4||odd(t)||strstr(t,"\nDone")||strstr(t,"\n    mine")||strstr(t,"\n    false")){puts("A FALSE LINE");bad=1;}
  if(!strstr(t,"hand")||!strstr(t,"a.img")){puts("and the true one is missing");bad=1;}
  return bad; }
 if(w==2){
  char*t="disk small.img\ninternet yes\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));
  static u8 disk[65536]; write_file((u8*)"mantle\\disks\\small.img",disk,65536);
  begin(2<<20); static u8 p[PAGE]; strcpy((char*)drive(0)+D_NAME,"small.img");put64((u64)drive(0)+D_SIZE,65536);put64((u64)drive(0)+D_MARK,disk_marks(disk,65536));
  put64((u64)p+MA_KNOWN,1);strcpy((char*)p+MA_NAME,"r");strcpy((char*)p+MA_DISK,"small.img");put64((u64)p+MA_INTERNET,1);piece(of_extra()+X_MAY,p);
  char*fake="2026-01-01_10-00  FALSE LINE nobody saw\r\n"; u64 page=0;
  // find the page: make an honest room first, and ask where L_SIZE_ and L_TEXT are
  if(!may_read((u8*)"r")){puts("no settings");return 2;} if(!note_new()||!extra_take()){puts("no note");return 2;} may_put();
  net_put(N_MAY,1);net_put(L_SIZE_,0x1234567);u64 at=0;while(get64(extra(at))!=0x1234567)at+=8;page=at/PAGE*PAGE; u64 text=0; { strcpy((char*)extra(L_TEXT),"HERE"); while(memcmp((void*)extra(text),"HERE",5))text++; }
  memset((void*)extra(L_TEXT),0,8);net_put(L_SIZE_,0);
  { static u8 q[PAGE];memcpy(q,(void*)extra(page),PAGE);put64((u64)q+at-page,strlen(fake));put64((u64)q+at-page+8,0);strcpy((char*)q+at-page+32,"2026-01-01_10-00-00");
    if(text/PAGE*PAGE!=page){puts("the text lies on another page");return 2;} memcpy(q+text-page,fake,strlen(fake));piece(of_extra()+page,q); }
  note_wipe(); put64((u64)save+long_,all_marks(save,long_)); pipe_memory=save;pipe_long=long_+8;
  if(!load_from(0)){puts("it wasn't loaded");return 2;} pipe_memory=0; printf("lines that came along: %d letters\n",(int)log_size()); log_writes(); pipe_memory=0;
  u8*f=read_file((u8*)"mantle\\net\\2026-01-01_10-00-00.txt"); if(f&&strstr((char*)f,"FALSE")){puts("THE SAVE WROTE INTO OUR LIST");bad=1;}
  // and a true line behind it is still written
  log_new();log_add((u8*)"true line");log_end();log_writes(); f=read_file((u8*)"mantle\\net\\2026-01-01_10-00-00.txt"); if(!f||!strstr((char*)f,"true line")||strstr((char*)f,"FALSE")){puts("the true line isn't there, or the false one is");bad=1;} else printf("the list: %s",f);
  return bad; }
#ifndef NO_UEFI
 if(w==3){
  char*t="disk win.img cd.iso\nuefi yes\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));
  if(!may_read((u8*)"r")||next_is(MA_UEFI)!=1||next_is(MA_MEMORY)!=128){printf("uefi %d, memory %d\n",(int)next_is(MA_UEFI),(int)next_is(MA_MEMORY));bad=1;}
  u8 out[1000];out[0]=0;may_text(out,(u64)may_next); if(!strstr((char*)out,"uefi yes")||!strstr((char*)out,"memory 128")){puts("it isn't written again");bad=1;}
  if(!may_set((u8*)"r",(u8*)"uefi",(u8*)"no")||!may_read((u8*)"r")||next_is(MA_UEFI)||next_is(MA_MEMORY)!=64){puts("it can't be switched off");bad=1;}
  if(!may_set((u8*)"r",(u8*)"uefi",(u8*)"maybe")||!may_read((u8*)"r")||next_is(MA_UEFI)){puts("maybe counts as a yes");bad=1;}
  // a room of 128 MB, as the UEFI makes it: may its save be loaded, though its settings said 64?
  may_set((u8*)"r",(u8*)"uefi",(u8*)"yes"); static u8 m[PAGE];strcpy((char*)m+MA_NAME,"r"); if(!may_fits(m,128<<20)){puts("ITS OWN SAVE WOULD BE REFUSED");bad=1;}
  t="disk golem\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\g.txt",(u8*)t,strlen(t)); strcpy((char*)m+MA_NAME,"g"); if(!may_fits(m,128<<20)){puts("the save of a room with Golem in it would be refused");bad=1;}
  t="disk linux\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\l.txt",(u8*)t,strlen(t)); strcpy((char*)m+MA_NAME,"l"); if(may_fits(m,128<<20)){puts("an ordinary room gets more than it may");bad=1;}
  if(!bad)puts("yes, no, maybe, and how much memory: right"); return bad; }
#else
 if(w==3){char*t="disk golem\nmemory 64\n"; write_file((u8*)"mantle\\rooms\\g.txt",(u8*)t,strlen(t)); static u8 m[PAGE];strcpy((char*)m+MA_NAME,"g"); if(!may_fits(m,128<<20)){puts("the save of a room with Golem in it would be refused");return 1;} return 0;}
#endif
 if(w==4){ char*t="2026-01-01  name  a.b\r\n\x1b[2J\b\b\tx\x80\r\n"; write_file((u8*)"mantle\\net\\2026-01-01_10-00-00.txt",(u8*)t,strlen(t)); t=shown(door_show);puts(t); if(odd(t)||lines(t)!=3){puts("odd letters came through");bad=1;} return bad; }
 return 9; }
