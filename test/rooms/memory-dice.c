// memory-dice.c: dice instead of a PC's free memory: does every piece of a room lie in what the firmware gave? Numbers only, no real memory. Built by memory-seniors.sh.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include MANTLE
#include "test/rooms/pen.c"
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;}return 0;}
// numbers only: free holes of a pretend PC; the firmware takes from the top of the highest hole that fits, or from the bottom of the lowest
static u64 ha[64],hn[64],hs_,top; static struct{u64 a,n;}L[64]; static int ln;
static u64 pg(A){ if(c==1)return pages(a,b,c,d,e,f,g,h,i,j); int k=-1; for(int q=0;q<hs_;q++)if(hn[q]>=c)if(k<0||(top?ha[q]>ha[k]:ha[q]<ha[k]))k=q; if(k<0)return 9;
 u64 p=top?ha[k]+(hn[k]-c)*4096:ha[k]; if(!top)ha[k]+=c*4096; hn[k]-=c; L[ln].a=p;L[ln++].n=c; *(u64*)d=p; return 0;}
static u64 fr(A){ for(int q=0;q<ln;q++)if(L[q].a==a&&L[q].n==b){ L[q]=L[--ln]; for(int k=0;k<hs_;k++){ if(ha[k]+hn[k]*4096==a){hn[k]+=b;return 0;} if(ha[k]==a+b*4096){ha[k]=a;hn[k]+=b;return 0;} } ha[hs_]=a;hn[hs_++]=b;return 0;} puts("gave back what wasn't taken");exit(3);}
static u64 rr(u64 n){return (((u64)rand()<<31)^rand())%n;}
static u64 B[64];
int main(int n,char**v){ for(int i=0;i<64;i++)B[i]=(u64)yes_; B[5]=(u64)pg;B[6]=(u64)fr;boot=(u64)B; if(!note_new())return 2;
 u64 N=atoll(v[1]),took=0,many=0,bad=0,worst=0,lo=~0ull,hi=0,lost=0; u64 by1=0;
 for(u64 t=0;t<N;t++){ srand(t+1); top=rr(2); hs_=1+rr(8); ln=0; u64 at=1<<20;
  for(int k=0;k<hs_;k++){ at+=(1+rr(900))*4096; ha[k]=at; u64 w=rr(5); u64 mb=w==0?rr(8):w==1?62+rr(8):w==2?30+rr(8):w==3?rr(300):rr(2200); hn[k]=mb*256+rr(256)+1; at+=hn[k]*4096; }
  u64 size=rr(3)==0?(64<<20)+rr(600)*4096:rr(2)?(4+rr(300))<<20:(512+rr(524288-512))*4096; if(!size)continue; u64 sh=hs_; (void)sh;
  if(!pieces_take(size)){ if(ln)lost++; continue; } took++; if(ram_many>1)many++;
  u64 sum=0,b=0; for(u64 i=0;i<ram_many;i++){ u64 s=(i+1<ram_many?ram_from[i+1]:room_size)-ram_from[i]; sum+=s; u64 a=ram_at[i]; if(a%PAGE_BIG||ram_from[i]%PAGE_BIG)b=1; int in=0;
    for(int q=0;q<ln;q++)if(a>=L[q].a&&a<L[q].a+L[q].n*4096){in=1;u64 e=L[q].a+L[q].n*4096; if(a+s>e){b=1;if(a+s-e>worst)worst=a+s-e;}} if(!in)b=1; }
  if(sum!=size)b=1; if(room_first<size&&room_first<(64<<20))b=1; if(b){bad++; if(size<lo)lo=size; if(size>hi)hi=size; if(ram_many==1)by1++;}
  pieces_give(); if(ln)lost++; }
 printf("%llu layouts: rooms made %llu, in pieces %llu, WRONG %llu, memory not given back %llu",N,took,many,bad,lost); if(bad)printf("; sizes of the wrong ones %llu KB to %llu KB, at most %llu KB of somebody else's",lo>>10,hi>>10,worst>>10); puts(""); return bad||lost; }
