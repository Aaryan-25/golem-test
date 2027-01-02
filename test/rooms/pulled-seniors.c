// pulled-seniors.c: a pretend Golem with its timer (golem/keeps/pulled.c): a 1 on the desk, and if it isn't a 2 after 5 seconds, the PC is off. Each step on the disk takes a hundredth of a second here, and half a second more for each MB. Built by pulled-seniors.sh.
// 1: the last moment of a room (keep_room)   2: a save with F5 (save_room). The pendrive is pulled out at step 1, then at step 2, and so on to the last one.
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
static u64 step_,pull_at,half,off,longest;                 // half: so many thousandths of a second ago it was pulled out, and nobody has answered
static void timer(u64 n){ step_++; if(step_==pull_at)put64((u64)desk+DESK_HURRY,1); if(get64((u64)desk+DESK_HURRY)==1){half+=10+n/2048; if(half>longest)longest=half; if(half>5000)off=1;} else half=0; }
static u64 read2(A){typeof(H_[0])*x=(void*)a;timer(x->dir?0:get64(b));return fread_(a,b,c,d,e,f,g,h,i,j);} static u64 write2(A){timer(get64(b));return fwrite_(a,b,c,d,e,f,g,h,i,j);}
static u64 open2(A){u64 r=fopen_(a,b,c,d,e,f,g,h,i,j);if(!r){typeof(H_[0])*x=(void*)get64(b);x->slot[4]=(u64)read2;x->slot[5]=(u64)write2;}return r;}
static u64 work(int w){ return w==1?keep_room(0)==1:save_room(); }
static void dirt(u64 k){ for(u64 p=0;p<room_size;p+=PAGE)put64(ram(p)+8,(p+k)*0x9e3779b97f4a7c15|1); }   // (every page is another one than the last time)
int main(int n,char**v){ int w=atoi(v[1]);
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)open2;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;loud=0;ticks_ms=1000000;
 desk=take(8192); if(!note_new()||!extra_take()||!memory_take(24<<20))return 2;
 strcpy((char*)extra(X_MAY)+MA_NAME,"big"); put64(extra(X_MAY)+MA_KNOWN,1); if(strcmp((char*)may_name(),"big")){puts("the room has no name");return 2;}
 dirt(0); pull_at=0; step_=0; if(!work(w)){puts("it can't even be saved in peace");return 2;} u64 all=step_; printf("%s: %llu steps in peace\n",w==1?"its last moment":"a save with F5",all);
 u64 dead=0,lost=0,played=0,first=0;
 for(u64 k=1;k<=all;k++){ clock_+=(u64)3<<37; for(u64 q=0;q<64;q++)if(F_[q].there&&strstr(F_[q].n,".room"))F_[q].there=0;
  put64((u64)desk+DESK_HURRY,0); half=0;off=0; dirt(k); step_=0; pull_at=k; if(!work(w))lost++; pull_at=0;
  if(off){dead++;if(!first)first=k;} if(get64((u64)desk+DESK_HURRY)){room_key=0; if(!screen_keys_only()||room_key!=HURRY)played++;} }
 printf("pulled out at each of them: the PC was switched off in the middle %llu times (first at step %llu), not saved %llu times; the room played on afterwards %llu times; the longest wait for an answer: %llu thousandths of a second\n",dead,first,lost,played,longest);
 return dead||lost||played; }
