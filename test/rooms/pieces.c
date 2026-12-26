// pieces.c: four attacks on the network side of Mantle, built by pieces.sh.  1: the newer card reaches between the pieces of the room (before 27 Dec 2026 it read and overwrote Golem there).  2: refused things fill the pendrive with lists.  3: names of the home network.  4: how long one go takes.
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
u64 order(u64 which,u64 a,u64 b,u64 c){if(which==DO_TICKS){clock_+=700;return clock_;}return 0;}
static u8 *arena; static u64 r1,r2; enum{REG=70<<20,GAP=2<<20};
static u64 pages2(A){u64 n=c*4096;if(a==2)return 14;if(n>(40<<20)){if(n<=REG&&!r1){r1=1;*(u64*)d=(u64)arena;return 0;}if(n<=REG&&!r2){r2=1;*(u64*)d=(u64)arena+REG+GAP;return 0;}return 9;}return pages(a,b,c,d,e,f,g,h,i,j);}
static u64 pfree2(A){if(a==(u64)arena){r1=0;return 0;}if(a==(u64)arena+REG+GAP){r2=0;return 0;}free((void*)a);return 0;}
static u64 wrote_; static u64 fw2(A){u64 r=fwrite_(a,b,c,d,e,f,g,h,i,j);wrote_+=get64(b);return r;}
static u64 when2(A){u8*t=(u8*)a;u64 s=clock_/ticks_ms/1000;memset(t,0,16);put16(a,2026);t[2]=12;t[3]=1+s/86400;t[4]=s/3600%24;t[5]=s/60%60;t[6]=s%60;return 0;}
static u64 fopen2(A){u64 r=fopen_(a,b,c,d,e,f,g,h,i,j);if(!r)((u64*)get64(b))[5]=(u64)fw2;return r;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16];
static u64 frame(u8*f,u64 kind,u64 to,u64 n){fill(f,0,14);f[0]=2;f[6]=2;net_two_put(f+12,0x800);u8*p=f+14;fill(p,0,20);p[0]=0x45;net_two_put(p+2,20+n);p[8]=64;p[9]=kind;net_four_put(p+12,HOME_ROOM);net_four_put(p+16,to);net_two_put(p+10,door_sum_end(door_sum(p,20,0)));return 34+n;}
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages2;B[6]=(u64)pfree2;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when2;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen2;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;loud=1;dice=77;
 int w=atoi(v[1]); if(!nettest_begin()){puts("no begin");return 2;}
 if(w==1){ // a room of 128 MB, but the firmware only has two pieces of 70 MB; between them lies "Golem"
  arena=mmap(0,2*(REG+GAP)+(2<<20),3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); arena=(u8*)(((u64)arena+PAGE_BIG-1)/PAGE_BIG*PAGE_BIG);
  u8*golem1=arena+REG,*golem2=arena+2*REG+GAP; strcpy((char*)golem1+100,"GOLEM'S SECRET one"); strcpy((char*)golem2+100,"GOLEM'S SECRET two");
  if(!memory_take(128<<20)){puts("no memory");return 2;}
  printf("room 128 MB in %llu pieces, first %llu MB\n",ram_many,room_first>>20);
  u8*secret=room_at<(u64)golem1?golem1:golem2; u64 at=(u64)secret-room_at; printf("for the card Golem's memory lies at the room's place %llx (inside the room's 128 MB: %d)\n",at,(int)(at<room_size));
  outer_on=1;door_cut=1;pci_start();card_start();
  nasty_ready(); card_writes(G_RCTL,0x801a|0xc0);
  nasty_line(at+80,64|0x2b100000,0); card_works();
  u8*got=(u8*)ram(0x8000); int leak=!memcmp(got+20,"GOLEM'S SECRET",14); printf("READ : room finds in its own buffer: \"%.18s\" -> %s\n",got+20,leak?"LEAK":"nothing");
  put64(ram(0x2000+16),at+80); u8*mine=(u8*)ram(0x5000); memset(mine,'X',64); nasty_line(0x5000,64|0x2b100000,0); card_works();
  int hurt=secret[100]=='X'; printf("WRITE: Golem's memory now: \"%.18s\" -> %s\n",secret+100,hurt?"OVERWRITTEN":"untouched");
  // and does an honest packet across the border of two pieces still go through?
  u64 b=room_first-30; for(int i=0;i<100;i++)*(u8*)ram(0x5000+i)=i+1; u64 s=0; for(int i=0;i<100;i++)*(u8*)ram(b+i)=i+1; 
  put64(ram(0x2000+32),room_first-50); nasty_line(b,100|0x2b100000,0); card_works(); int ok=1; for(int i=0;i<100;i++)if(*(u8*)ram(room_first-50+i)!=i+1)ok=0; printf("a packet across the border: %s\n",ok?"whole":"broken");
  return leak||hurt||!ok; }
 if(w==2){ // a room that only does things that are refused
  outer_on=1;our_ip_=0xc0a80132;way_ip=names_ip=0xc0a80101; u8 f[600]; u64 day=atoi(v[2]); u64 from=door_ms();
  while(door_ms()-from<day*1000){ for(int k=0;k<200;k++){ u8*u=f+34; if(net_is(L_FILES)<L_MOST||k<1){ fill(u,0,8);net_two_put(u,1000);net_two_put(u+2,9);net_two_put(u+4,8);door_hears(f,frame(f,17,0xc0a80101,8)); } else { fill(u,0,300);net_two_put(u,1000+k);net_two_put(u+2,53);u[8]=k;u[13]=1;u64 q=20;for(int z=0;z<4;z++){u64 m=z<3?63:60;u[q]=m;fill(u+q+1,'a',m);q+=m+1;}u[q+2]=1;u[q+4]=1;q+=5;net_two_put(u+4,q);door_hears(f,frame(f,17,HOME_DOOR,q)); } } clock_+=ticks_ms*10001; door_beat(); }
  u64 all=0,m=0; for(int i=0;i<64;i++)if(F_[i].there){all+=F_[i].size;m++;} printf("after %llu s: %llu lists, %llu KB on the pendrive (allowed: 5 lists of a million letters), %llu MB written in all; L_FILES %llu\n",day,m,all>>10,wrote_>>20,net_is(L_FILES)); return all>(u64)5400000; }
 if(w==3){ outer_on=1;our_ip_=0xc0a80132;way_ip=names_ip=0xc0a80101;door_cut=1; net_out(CARD_PORT,0x21,1);net_out(CARD_PORT+1,0x46,1);net_out(CARD_PORT+2,0x80,1);net_out(CARD_PORT+3,0x46,1);net_out(CARD_PORT+12,0x1c,1);net_out(CARD_PORT,0x61,1);net_out(CARD_PORT+7,0x47,1);net_out(CARD_PORT,0x22,1); N_TAKES; net_put(N_TAKES,16);
  u8 q[]={0,7,1,0,0,1,0,0,0,0,0,0,3,'n','a','s',3,'l','a','n',0,0,1,0,1}; u64 says[2];
  for(int k=0;k<2;k++){ ask_heard(HOME_ROOM,1000+k,HOME_DOOR,q,25); u8 a[60]; memcpy(a,q,25); int i=0;while(i<16&&!q_on[i])i++; net_two_put(a,q_our[i]); a[2]=0x81; a[3]=k?0x83:0x80; a[7]=!k; memcpy(a+25,"\xc0\x0c\0\1\0\1\0\0\0\x3c\0\4\xc0\xa8\1\7",16); ask_came(i,a,k?25:41); says[k]=door_f[45]&15; printf("%s: the room is told code %llu\n",k?"a name that isn't there  ":"a name in the home network",says[k]); }
  return says[0]!=says[1]; }
 if(w==4){ // the dearest single go
  arena=mmap(0,2*(REG+GAP)+(2<<20),3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); memory_take(32<<20); outer_on=1;our_ip_=0xc0a80132;way_ip=names_ip=0xc0a80101;pci_start();card_start();nasty_ready();door_cut=1;
  u8*f=(u8*)ram(0x5000); fill(f,0,16384); u64 l=frame(f,17,0xcb007150,8); net_two_put(f+34,1000);net_two_put(f+36,99);net_two_put(f+38,72);
  for(int i=0;i<6;i++){nasty_line(0x0021180e|(u64)0x00002822<<32,(16384-42)|0x26000000,42<<8|64<<16);nasty_line(0x5000,16384|0x2f100000,0x100);}
  u64 was=card_is(0x40d4);struct timespec a,b;clock_gettime(1,&a);card_writes(G_RING_OUT+G_TAIL,card_is(G_RING_OUT+G_TAIL));clock_gettime(1,&b);printf("one write to the tail: %llu packets out, %ld microseconds here, talk sent %llu bytes\n",card_is(0x40d4)-was,(b.tv_sec-a.tv_sec)*1000000+(b.tv_nsec-a.tv_nsec)/1000,u_out[0]); return 0; }
 return 9; }
