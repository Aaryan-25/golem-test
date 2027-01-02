// row-seniors.c: a row of bytes to a port, or from one (ins, outs): does each byte go where a real processor would put it (mantle/chips/row.c)? Built by row-seniors.sh.  0: the processor SAYS that it writes down which place was meant, but both lines of its notebook hold rubbish, as on some of GitHub's computers.  1: it really does; but where the memory part isn't there, the place is a leftover.  2: bytes that don't fit to the stop: the room ends, and nothing is touched.
// Dice throw the order (all prefixes, all three widths, both directions, back and forth), seven ways a room can run in, memory parts of every kind, and pages that are there, only to be read, the system's, or missing. Beside it stands the same order, done here in the plainest way, byte by byte. Memory, the disk's box, the room's boxes and what it was told must be the same.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define main native_main
#include "native.c"
#undef main
enum{REAL,P32,P32PAGES,LONG64,LONG32,P16,V86,WAYS}; static char*mode_[]={"16 bits, as in 1981","32 bits","32 bits with pages","64 bits","32 bits under a system of 64","16 bits inside a system of 32","an old program inside a newer system"};
enum{ZONE=0x50000,ZN=0x10000,LIN=0x400000,CODE=0x20000};      // the data lies in 16 pages from 50000 on; with pages on, the program finds them at 400000, mixed up
static u8 want[ZN]; static u64 base_[6],most_[6],kind_[6];
static u64 mixed(u64 n){return ZONE/4096+n*7%16;} static u64 kind_of(u64 n){return n==3?0:n==6?1:n==9?5:n==12?3:7;}      // (page 3 is missing, 6 the system's for reading, 9 only for reading, 12 the system's)
static u64 paged(int m){return m==P32PAGES||m==LONG64||m==LONG32||m==V86;}
static void trees(void){ // at 10000 the tree with two floors, at 12000 the one with four. The first 2 MB are where they are
 for(u64 i=0;i<1024;i++)put32(ram(0x11000+i*4),i<512?i*4096|7:0); for(u64 i=0;i<1024;i++)put32(ram(0x16000+i*4),i<16?mixed(i)*4096|kind_of(i):0); put32(ram(0x10000),0x11007);put32(ram(0x10004),0x16007);
 put64(ram(0x12000),0x13007);put64(ram(0x13000),0x14007);put64(ram(0x14000),0x15007);put64(ram(0x14010),0x17007); for(u64 i=0;i<512;i++){put64(ram(0x15000+i*8),i*4096|7);put64(ram(0x17000+i*8),i<16?mixed(i)*4096|kind_of(i):0);} }
// where does the program's byte lie? -1 = it may not. "why" is what the system is told then
static u64 finds(int m,u64 x,u64 user,u64 write,u64*why){*why=write*2+user*4; if(!paged(m))return x; if(x<0x200000)return x; if(x<LIN||x>=LIN+ZN)return -1; u64 n=(x-LIN)/4096,k=kind_of(n); if(!(k&1))return -1; if((write&&!(k&2))||(user&&!(k&4))){*why|=1;return -1;} return mixed(n)*4096+x%4096;}
static u8 box_sent(u64 i,u64 all){return i/512<all/512?disk_sector(3)[i]:ide_box(0)[i%512];}      // (whole sectors are on the disk already)
int main(int n,char**v){
 begin_(); disk_big("mantle\\disks\\small.img",65536); int w=atoi(v[1]); u64 many=n>2?atoi(v[2]):25000,bad=0,faults[20]={0},done_=0; row_tells=w!=0&&(w!=2); may_default(); if(!attack_make(0)||!disk_put((u8*)"small.img")){puts("not made");return 2;} plugs_start(); trees(); loud=0;
 for(u64 t=0;t<many&&bad<6;t++){ srand(t*7+w); dice=(t+1)*0x9e3779b97f4a7c15|1; for(int i=0;i<4;i++)roll(2);
  int m=roll(WAYS); u64 bits=m==LONG64?64:m==REAL||m==P16||m==V86?16:32,user=m==V86||(m!=REAL&&roll(2)),flags=2|(m==V86)<<17|(roll(4)==0)<<10,zone=paged(m)?LIN:ZONE;
  nb[R_CR0]=m==REAL?0x10:paged(m)?0x80010011:0x11; nb[R_CR4]=m==LONG64||m==LONG32?0x20:0; nb[R_CR3]=nb[R_CR4]?0x12000:0x10000; nb[R_LONG]=m==LONG64||m==LONG32?0x500:0; nb[0x4818]=user?0xc0f3:0xc093; nb[R_FLAGS]=flags; nb[HALF_TOLD]=0;nb[PUT_IN]=0;nb[NOT_NOW]=0;nb[0x4018]=0x77;
  nb[0x4816]=m==LONG64?0xa09b:bits==32?0xc09b:0x9b; nb[0x6808]=m==LONG64?0x12345000:0x10000; nb[R_RIP]=m==LONG64?CODE:CODE-0x10000;
  // the order
  u8 c[16]; u64 k=0,in=roll(2),rep=roll(3)>0,other=0,short_=0,seg=3,op=roll(2); for(u64 q=roll(5);q--;){u64 a=roll(4);if(a==0){c[k++]=0x66;other=1;}if(a==1){c[k++]=0x67;short_=1;}if(a==2){static u8 s[]={0x26,0x2e,0x36,0x3e,0x64,0x65};u64 z=roll(6);c[k++]=s[z];if(m!=LONG64||z>3)seg=z;}if(a==3&&m==LONG64)c[k++]=0x40+roll(16);}
  if(rep)c[k++]=0xf2+roll(2); if(m==LONG64&&roll(3)==0)c[k++]=0x48; c[k++]=0x6c+(in^1)*2+op; u64 b=op?(bits==16)!=other?2:4:1; if(in)seg=0; u64 wide=short_?bits==32?2:4:bits/8; u64 mask=wide==8?~(u64)0:((u64)1<<wide*8)-1;
  for(int i=0;i<15;i++)((u8*)ram(CODE))[i]=i<k?c[i]:roll(256); nb[ORDER_LENGTH]=k;
  // the memory parts. Mostly fitting ones, sometimes short, growing downwards, only to be read, code, or not there
  for(int i=0;i<6;i++)if(i!=1){ u64 a=roll(8); base_[i]=m==REAL||m==V86?0x50000-roll(3)*0x8000:roll(2)?0:roll(0x400)*16; most_[i]=m==REAL||m==V86||roll(2)?0xffff:0xffffffff; kind_[i]=0xc093; if(m==REAL&&roll(4)==0)most_[i]=0xffffffff; if(m!=REAL&&m!=V86){ if(!most_[i]||most_[i]==0xffff)base_[i]=zone+roll(0x200)*16;
     if(a==1)most_[i]=roll(0x3000); if(a==2){kind_[i]=roll(2)?0xc097:0x97;most_[i]=roll(0x3000);} if(a==3)kind_[i]=0xc091; if(a==4)kind_[i]=roll(2)?0xc09b:0xc099; if(a==5)kind_[i]=0x10000|roll(0xffff); } if(m==REAL&&a==5)most_[i]=roll(0x3000); }
  base_[1]=nb[0x6808];most_[1]=0xffffffff;kind_[1]=nb[0x4816]; for(int i=0;i<6;i++)if(i!=1)kind_[i]=(kind_[i]&~0x60)|user*0x60; for(int i=0;i<6;i++){nb[0x6806+i*2]=base_[i];nb[0x4800+i*2]=most_[i];nb[0x4814+i*2]=kind_[i];}
  u64 from=m==LONG64?(seg>3?base_[seg]:0):base_[seg]; u64 goal=zone+roll(16)*4096+(roll(2)?4096-roll(9):roll(4096)),x=goal-from; if(roll(20)==0)x=roll(0x4000); if(m==LONG64&&roll(20)==0)x=0x7ffffffffffe +roll(4); u64 upper=m==LONG64&&wide==8?0:s_()&~mask; x=(x&mask)|upper; u64 count=rep?roll(8)?roll(300):0:s_(); u64 cu=m==LONG64&&wide==8?0:s_()&~mask; if(rep)count=(count&mask)|cu;
  for(int i=0;i<16;i++)if(i!=4)put64(boxes+i*8,s_()); put64(boxes+48+in*8,x); put64(boxes+8,count); put64(boxes+128,0x99);
  // the port: the disk's box for 2 and 4 bytes, letters or nothing for one
  u64 port=b>1?0x1f0:in?0x5000:0x3f8; u8*box=disk_sector(3); for(int i=0;i<1536;i++)box[i]=1+i%251; said_size=0; static u8 sent[4096],got_[4096]; u64 sends=0;
  if(b>1){ide_out(0x3f6,4,1);ide_out(0x3f6,0,1);ide_out(0x1f6,0xe0,1);ide_out(0x1f2,3,1);ide_out(0x1f3,3,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f7,in?0x20:0x30,1);}
  u8*zoned=(u8*)ram(ZONE); for(int i=0;i<ZN;i+=8)put64((u64)zoned+i,s_()); memcpy(want,zoned,ZN);
  // what must come out: one piece after the other, each byte by itself
  u64 told=0,code_=0,cr2=0x99,at=x,left=rep?count&mask:1,put=0,skip=0,pieces=0; while(left&&pieces<(b>1?1536/b:400)){ u64 ea=at&mask,no=0,p[4];
    if(m!=LONG64){ u64 K=kind_[seg],L=most_[seg]; int C=K>>3&1,W=K>>1&1; if(K>>16&1)no=1; else if(in&&(!W||(C&&m!=REAL&&m!=V86)))no=1; else if(!in&&C&&!W)no=1; else if(!C&&K>>2&1){u64 U=K>>14&1?0xffffffff:0xffff; for(u64 i=0;i<b;i++)if(ea+i<=L||ea+i>U)no=1;} else if(L!=0xffffffff){for(u64 i=0;i<b;i++)if(ea+i>L)no=1;} if(ea+b-1>mask&&!no&&wide==2)skip=1; if(no){told=0x80000300|(m==REAL?0:0x800)|(seg==2?12:13);code_=0;break;} }
    else { for(u64 i=0;i<b;i++){u64 a=from+ea+i;if((u64)((long long)(a<<16)>>16)!=a)no=1;} if(no){told=0x80000b0d;code_=0;break;} }
    for(u64 i=0;i<b;i++){u64 a=from+ea+i;if(m!=LONG64)a&=0xffffffff;u64 y; p[i]=finds(m,a,user,in,&y);if(p[i]==-1){told=0x80000b0e;code_=y;cr2=a;no=1;break;}} if(no)break; for(u64 i=0;i<b;i++)if(p[i]<ZONE||p[i]>=ZONE+ZN)skip=1; if(skip)break;
    for(u64 i=0;i<b;i++)if(in)want[p[i]-ZONE]=b>1?1+put++%251:0xff;else sent[sends++]=want[p[i]-ZONE];
    at=(at&~mask)|((flags&1024?ea-b:ea+b)&mask); left--; pieces++; } if(skip)continue;
  u64 over=!told&&!left; nb[0x440e]=s_(); nb[0x640a]=zone+roll(0xf00)*16; if(row_tells){nb[0x440e]=(wide==2?0:wide==4?1:2)<<7|(in?roll(8):seg)<<15;if(m==LONG64||!(kind_[seg]>>16&1))nb[0x640a]=(from+(x&mask))&(m==LONG64?~(u64)0:0xffffffff);} u64 more=(b-1)|in<<3|1<<4|rep<<5|port<<16;
  if(w==2){ u64 a=roll(6); if(a==0)more^=8; if(a==1)more^=32; if(a==2)more=(more&~7)|(b==1?1:0); if(a==3)((u8*)ram(CODE))[k-1]=0x90; if(a==4)nb[ORDER_LENGTH]=k==1?2:k-1; if(a==5)for(int i=0;i<15;i++)((u8*)ram(CODE))[i]=0x66; memcpy(want,zoned,ZN); }
  // and Mantle
  u64 rip=nb[R_RIP],went=0; ended=E_NONE; for(;went<2000&&nb[R_RIP]==rip&&!(nb[PUT_IN]>>31)&&!ended&&(w==2||over||told||went<pieces);went++){ if(row_tells&&went){u64 y=get64(boxes+48+in*8)&mask;if(m==LONG64||!(kind_[seg]>>16&1))nb[0x640a]=(from+y)&(m==LONG64?~(u64)0:0xffffffff);} if(!many_bytes(port,(more&7)+1,more))fault(13); }
  if(!over&&!told)continue;
  if(w==2){ if(!ended||memcmp(want,zoned,ZN)||said_size||nb[PUT_IN]){bad++;printf("bytes that don't fit to the stop (%llu): %s\n",t,ended?"something was touched":"the room went on");} done_++; continue; }
  char*what=0; u64 X=get64(boxes+48+in*8),N=get64(boxes+8); if(ended)what="the room was ended"; else if(memcmp(want,zoned,ZN))what="BYTES WENT TO A WRONG PLACE"; else if(nb[PUT_IN]!=told)what=told?"the room wasn't told what a real processor says":"the room was told of a mistake that isn't one"; else if(told&&(told&0x800)&&nb[0x4018]!=code_)what="a wrong number with it"; else if(get64(boxes+128)!=cr2)what="a wrong place with it"; else if(X!=at)what="the box with the place is wrong"; else if(rep&&N!=((count&~mask)|left))what="the count is wrong"; else if(over!=(nb[R_RIP]==rip+k))what="the order isn't over, or it is and shouldn't be"; else if(!in){ for(u64 i=0;i<sends&&!what;i++)if((b>1?box_sent(i,sends):said[i])!=sent[i])what="WRONG BYTES WERE SENT"; }
  if(what){bad++;printf("%s: %s, %s %llu bytes, part %llu (%llx, %llx, %llx), place %llx, width %llu, %s:",what,mode_[m],in?"from a port":"to a port",b,seg,base_[seg],most_[seg],kind_[seg],x,wide*8,flags&1024?"backwards":"forwards");for(int i=0;i<k;i++)printf(" %02x",c[i]);printf("  (%llu, told %llx, should be %llx)\n",t,nb[PUT_IN],told);} done_++; faults[told&31]++; }
 printf("%llu rows, %llu told \"you may not\", %llu about the stack's part, %llu about a page: %s\n",done_,faults[13],faults[12],faults[14],bad?"NOT as a real processor":"as a real processor"); return bad||done_<many/4; }
