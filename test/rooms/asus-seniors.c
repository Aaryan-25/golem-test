// asus-seniors.c: other processors than the Dell's (job 8: W1 and W6). A pretend processor says who it is; then a room is made with 2 MB lines in its wall, and it wants to run something. asus-seniors.sh says how to start it.
#include <stdio.h>
#include "native.c"
#undef printf
static struct{char*who;u64 name,leaf,says;u64 runs,flush;}P_[]={{"the Dell's Goldmont, says nothing about itself",0x506ca,1<<28,0,1,0},{"a Comet Lake: no L1TF, but multihit",0xa0652,1<<28|1<<29,1|8,0,0},{"an old Core: both, and says nothing",0x906ea,1<<28,0,0,1},{"an old Core without the order for the store",0x306a9,0,0,0,1},{"a new one: neither",0xc06f2,1<<28|1<<29,1|8|64,1,0}};
static u64 now_,emptied;
u64 pretend(u64 which,u64 a,u64 b,u64 c){if(which==DO_TELL&&a==1){put32(c,P_[now_].name);return 1;}if(which==DO_TELL&&a==0){put32(c,22);return 1;}if(which==DO_TELL&&a==7){put32(c+12,P_[now_].leaf);return 1;}if(which==DO_INSIDE&&a==0x10a){num[num_at(0x10a)]=P_[now_].says;return 0;}if(which==DO_SET_INSIDE&&a==0x10b)emptied++;return 0;}
static u64 line2(u64 p){return get64(wall_down(p,1));}
int main(void)
{
 int bad=0; begin_();
 for(now_=0;now_<5;now_++){
  may_default();memset(nb,0,sizeof nb);wall_cuts=0;if(!room_make(0x1000000,bad_orders,0)){puts("no room");return 1;} u64 p=0x600000,l=line2(p),runs=!!(l&MAY_RUN),one=!!(l&IN_ONE);
  // it runs something there; afterwards all 512 pages may be run, and each leads to the same place as before
  nb[WHY]=48;nb[WHY_MORE]=4|3<<3;nb[WHY_PLACE]=p+0x5123;ended=E_NONE;u64 on=runs?1:answer_room(),right=1;if(!runs)for(u64 i=0;i<512;i++){u64 q=get64(wall_line(p+i*PAGE));if((q&0xffffffffff000)!=ram(p+i*PAGE)||(q&7)!=7||(q&112)!=ORDINARY||q&IN_ONE)right=0;}
  // the neighbour stays as it was. A page cut out for another reason may be run too, and the same place a second time is no crash
  u64 next=!runs&&line2(p+PAGE_BIG)&MAY_RUN; u64 cut=get64(wall_line(0x800000)); if(!(cut&MAY_RUN))right=0; nb[WHY_PLACE]=0x800000; if(!runs&&!answer_room())right=0;
  // outside its memory, and on the picture's window, nothing may be run
  nb[WHY_PLACE]=0x1000000;u64 out=answer_room(); ended=E_NONE; u64 was=emptied,ins=fresh_ins; for(int i=0;i<3;i++)fresh_in(); u64 each=fresh_ins-ins;
  u64 fine=one&&runs==P_[now_].runs&&on&&right&&!next&&!out&&wall_right()&&each==3*P_[now_].flush&&emptied-was==(P_[now_].leaf>>28&1?each:0)&&wall_cuts==(runs?0:2);
  printf("%s  %s: big lines may be run %llu, emptied at 3 ways in %llu times, cut %llu\n",fine?"ok":"NO",P_[now_].who,runs,each,wall_cuts); if(!fine)bad=1; room_end();
 }
 puts(bad?"SENIORS9 0":"SENIORS9 1"); return bad;
}
