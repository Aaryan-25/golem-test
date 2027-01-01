// decode.c: is mantle/chips/steps.c right? Random orders are done twice: by the real processor of this computer, and by decode; everything must come out the same. For test/rooms/decode.sh.
#include "mantle_all.c"
#include <sys/mman.h>
extern int printf(const char*,...); extern void *memcpy(void*,const void*,unsigned long); extern int memcmp(const void*,const void*,unsigned long); extern int rand(void); extern void srand(unsigned);
enum{BASE=0x10000,SIZE=0x200000,CODE=0x20000,DEV=0xa0000,DEVE=0xc0000}; static u64 book[0x7000];
static u64 rd(u64 l){return book[l];} static u64 wr(u64 l,u64 v){book[l]=v;return 0;}
static u8 page_[8192], shadow[SIZE], before[SIZE]; static u64 R0[17],R1[17];
__attribute__((naked,sysv_abi)) static void native(u64*r,u64 code){__asm__("push %rbx;push %rbp;push %r12;push %r13;push %r14;push %r15;push %rdi;mov %rsi,keep(%rip);pushq 128(%rdi);popfq;mov 0(%rdi),%rax;mov 8(%rdi),%rcx;mov 16(%rdi),%rdx;mov 24(%rdi),%rbx;mov 40(%rdi),%rbp;mov 48(%rdi),%rsi;mov 64(%rdi),%r8;mov 72(%rdi),%r9;mov 80(%rdi),%r10;mov 88(%rdi),%r11;mov 96(%rdi),%r12;mov 104(%rdi),%r13;mov 112(%rdi),%r14;mov 120(%rdi),%r15;mov 56(%rdi),%rdi;call *keep(%rip);mov %rdi,keep(%rip);pushfq;cld;mov 8(%rsp),%rdi;popq 128(%rdi);mov %rax,0(%rdi);mov %rcx,8(%rdi);mov %rdx,16(%rdi);mov %rbx,24(%rdi);mov %rbp,40(%rdi);mov %rsi,48(%rdi);mov keep(%rip),%rax;mov %rax,56(%rdi);mov %r8,64(%rdi);mov %r9,72(%rdi);mov %r10,80(%rdi);mov %r11,88(%rdi);mov %r12,96(%rdi);mov %r13,104(%rdi);mov %r14,112(%rdi);mov %r15,120(%rdi);pop %rdi;pop %r15;pop %r14;pop %r13;pop %r12;pop %rbp;pop %rbx;ret");}
u64 keep;
static u64 dev(u64 p,u64 n){u64 v=0;for(u64 i=0;i<n;i++)v|=(u64)((u8*)room_at)[p+i]<<i*8;return v;}
static void jump(u8*at,void*f){at[0]=0x48;at[1]=0xb8;*(u64*)(at+2)=(u64)f;at[10]=0xff;at[11]=0xe0;}
int main(int c,char**v){
 u8*o=mmap(0,4096,7,0x22,-1,0); orders=(u64)o; jump(o+DO_READ,(void*)rd); jump(o+DO_WRITE,(void*)wr);
 u8*m=mmap((void*)BASE,SIZE-BASE,7,0x32,-1,0); if(m!=(u8*)BASE){printf("no low memory\n");return 1;}
 room_at=(u64)shadow; room_size=SIZE; room_first=SIZE; ram_many=1; ram_at[0]=room_at; ram_from[0]=0; boxes=(u64)page_; book[0x4816]=0x2000; book[R_LONG]=1024; srand(5); int bad_=0,done_=0,no=0;
 static u8 ops[]={0x88,0x89,0x8a,0x8b,0xc6,0xc7,0x63,0x80,0x81,0x83,0x84,0x85,0x86,0x87,0xf6,0xf7,0xfe,0xff,0xa4,0xa5,0xaa,0xab,0xac,0xad,0xae,0xaf,0xa0,0xa1,0xa2,0xa3,0xf0,0xf1,0xf2,0xf3,0xf4};
 for(int t=0;t<400000&&bad_<8;t++){
  u8 code[24]; int n=0,rep=0; for(int i=0;i<17;i++)R0[i]=((u64)rand()<<40)^((u64)rand()<<20)^rand(); if(t%512==0){for(int i=DEV-4096;i<DEVE+4096;i++)before[i]=rand();for(int i=0x30000;i<0x40000;i++)before[i]=rand()>>3;}
  u8 op=ops[rand()%sizeof ops]; if(rand()%3==0)op=(rand()%8)*8+rand()%4; int str=op==0xa4||op==0xa5||(op>=0xaa&&op<=0xaf);
  if(rand()%4==0)code[n++]=0x66; int a32=rand()%5==0; if(a32)code[n++]=0x67; if(str&&rand()%2){rep=1;code[n++]=rand()%2?0xf3:0xf2;}
  int rex=rand()%2; if(op==0x63)rex=1; u8 rx=0x40|rand()%16; rx&=~3; if(rand()%2)rx|=2; if(str)rx&=~7; if(rex)code[n++]=rx; int at=0;
  if(op>=0xf0&&op<=0xf4&&rand()%2){static u8 two[]={0xb6,0xb7,0xbe,0xbf,0xc3};op=two[rand()%5];if(op==0xc3&&code[0]==0x66)continue;code[n++]=0x0f;code[n++]=op;at=2;}
  else if(op>=0xf0&&op<=0xf5&&op<0xf6)continue; else code[n++]=op;
  u64 target=DEV+8+rand()%0x1fe00; if(rand()%4==0)target=(target&~4095)+4090+rand()%6; int fl=(rand()&0x8d5)|2; if(rand()%4==0)fl|=1024; R0[16]=fl;
  if(str){int k=rand()%3; if(op>0xa5)k=2; R0[7]=k==1?0x31000+rand()%0x4000:DEV+8192+rand()%0x1b000; R0[6]=k==0?0x31000+rand()%0x4000:DEV+8192+rand()%0x1b000; R0[1]=1+rand()%300;}
  else if(op>=0xa0&&op<=0xa3&&!at){if(a32){*(unsigned*)(code+n)=target;n+=4;}else{*(u64*)(code+n)=target;n+=8;}}
  else{int reg=rand()%8; int f=op; if(!at){if(f==0xc6||f==0xc7)reg=0; if(f==0xf6||f==0xf7){static int g[]={0,2,3};reg=g[rand()%3];} if(f==0xfe||f==0xff)reg=rand()%2;}
   if(!rex||!(rx&4)){if(reg==4&&!( (f&1)==0))reg=5; if(reg==4&&rex)reg=5; } if((at||f==0x63)&&reg==4&&!(rex&&rx&4))reg=5; 
   int mod=rand()%3, rm=rand()%8; if(rm==4){int b=rand()%8; if(b==4)b=3; int ix=rand()%8; if(ix==4&&(rex&&rx&2))ix=6; int sc=rand()%4; 
     code[n++]=mod<<6|reg<<3|4; code[n++]=sc<<6|ix<<3|b; int xi=ix|((rex&&(rx&2))?8:0); if(xi!=4)R0[xi]=rand()%64; if(xi==b&&!(b==5&&!mod)){continue;}
     u64 s=xi==4?0:R0[xi]<<sc; int d=(mod==1)?rand()%256-128:rand()%0x8000; if(!mod&&b!=5)d=0; if(!mod&&b==5)d=target-s; else R0[b]=target-s-d; if(mod==1)code[n++]=d; if(mod==2||(!mod&&b==5)){*(int*)(code+n)=d;n+=4;}}
   else{code[n++]=mod<<6|reg<<3|rm; int d=(mod==1)?rand()%256-128:rand()%0x8000; if(!mod)d=0; if(!mod&&rm==5){int*p=(int*)(code+n);n+=4;int im=0;if(!at){if(op==0x80||op==0x83||op==0xc6||(op==0xf6&&reg==0))im=1;if(op==0x81||op==0xc7||(op==0xf7&&reg==0))im=code[0]==0x66&&!(rex&&rx&8)?2:4;}*p=target-(a32?0:0)-(CODE+n+im);}
     else{R0[rm]=target-d; if(mod==1)code[n++]=d; if(mod==2){*(int*)(code+n)=d;n+=4;}}}
   if(!at){int im=0;if(op==0x80||op==0x83||op==0xc6||(op==0xf6&&reg==0))im=1;if(op==0x81||op==0xc7||(op==0xf7&&reg==0))im=code[0]==0x66&&!(rex&&rx&8)?2:4;while(im--)code[n++]=rand();}
  }
  int len=n; code[n++]=0xc3; memcpy(before+CODE,code,24);
  if(t%64==0||1){memcpy((void*)(u64)CODE,code,24);memcpy((void*)0x30000UL,before+0x30000,0x10000);memcpy((void*)(u64)(DEV-4096),before+DEV-4096,DEVE-DEV+8192);memcpy(shadow+CODE,code,24);memcpy(shadow+0x30000,before+0x30000,0x10000);memcpy(shadow+DEV-4096,before+DEV-4096,DEVE-DEV+8192);}
  R0[4]=0; memcpy(page_,R0,128); book[R_FLAGS]=R0[16]; book[R_RIP]=CODE; book[PUT_IN]=0; memcpy(R1,R0,sizeof R0);
  int ok=1; for(int r=0;r<400&&book[R_RIP]==CODE;r++){ if(!decode(DEV,DEVE)){ok=0;break;} while(1){ if(decode_reads)decode_got(dev(decode_from,decode_size)); if(decode_writes)for(u64 i=0;i<decode_size;i++)shadow[decode_to+i]=decode_value>>i*8; if(!decode_next())break; } }
  if(!ok){no++;if(no<4){printf("unknown:");for(int i=0;i<len;i++)printf(" %02x",code[i]);printf("\n");}continue;}
  native(R1,CODE); u64 mask=0x8d5; if(op<0x40?((op>>3)==1||(op>>3)==4||(op>>3)==6):(op>=0x80&&op<=0x83)||op==0xf6||op==0xf7||op==0x84||op==0x85)mask=0x8c5;
  int b=0; for(int i=0;i<16;i++)if(i!=4&&get64((u64)page_+i*8)!=R1[i])b|=1<<i; if((book[R_FLAGS]^R1[16])&mask)b|=1<<16; if(book[R_RIP]!=(u64)CODE+len)b|=1<<17; if(memcmp((void*)0x30000UL,shadow+0x30000,0x10000))b|=1<<18; if(memcmp((void*)(u64)(DEV-4096),shadow+DEV-4096,DEVE-DEV+8192))b|=1<<19;
  done_++; if(b){bad_++;printf("WRONG %x:",b);for(int i=0;i<len;i++)printf(" %02x",code[i]);printf("  flags in %llx, %llx not %llx\n",R0[16],book[R_FLAGS],R1[16]);}
 }
 printf("%d orders the same, %d wrong, %d not understood\n",done_-bad_,bad_,no); if(!bad_&&!no&&done_>1000)printf("OK: decode\n"); return bad_!=0; }
