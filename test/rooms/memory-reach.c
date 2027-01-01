// memory-reach.c: copying into and out of a room whose memory lies in pieces, against a plain copy beside it, with crooked places and lengths. Built by memory-seniors.sh.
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
static u64 book_[65536];
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;}
#ifdef DO_NOTED
 if(w==DO_NOTED)return book_[a&65535];
#endif
 return 0;}
static u64 rr(u64 n){return (((u64)rand()<<31)^rand())%n;}
int main(int n,char**v){ u64 B[64]; for(int i=0;i<64;i++)B[i]=(u64)yes_; B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;boot=(u64)B; if(!note_new())return 2;
 // rooms of 1 to 6 pieces, each in its own malloc with guards around it; beside them a plain copy of what the room should hold
 u64 bad=0,tries=0; for(int t=0;t<atoi(v[1]);t++){ srand(t+1); ram_many=1+rr(6); u64 from=0; u8*blk[6];
  for(u64 i=0;i<ram_many;i++){ u64 s=(1+rr(3))*4096; blk[i]=malloc(s); ram_at[i]=(u64)blk[i]; ram_from[i]=from; if(!i){room_at=(u64)blk[0];room_first=s;} from+=s; } room_size=from; rubbish=(u64)nothing_;
  u8*is=malloc(from); for(u64 i=0;i<from;i++){is[i]=rand(); *(u8*)ram(i)=is[i];}
  for(int k=0;k<300;k++){ tries++; u64 p=rr(4)?rr(from+64):rr(2)?0-rr(64):((u64)rr(1<<30)<<33), l=rr(3)?rr(9000):rr(2)?0-rr(9000):rr(64); u8 b[9000]; int fits=p<=from&&l<=from-p;
   if(l>9000&&fits){bad++;continue;} if(rr(2)){ for(u64 i=0;i<9000;i++)b[i]=rand(); if(ram_in(p,b,l)!=fits)bad++; else if(fits)memcpy(is+p,b,l); } else { u8 g[9001]; g[l<9000?l:9000]=0x5a; if(ram_out(p,g,l)!=fits)bad++; else if(fits&&(memcmp(g,is+p,l)||g[l]!=0x5a))bad++; } }
  for(u64 i=0;i<from;i++)if(*(u8*)ram(i)!=is[i]){bad++;break;} for(u64 i=0;i<ram_many;i++)free(blk[i]); free(is); }
 printf("%llu copies in and out, rooms of 1 to 6 pieces: wrong %llu\n",tries,bad); return bad!=0; }
