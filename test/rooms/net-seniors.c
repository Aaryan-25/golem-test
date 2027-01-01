// net-seniors.c: the internet side of a room, against Mantle's own scripts, built by net-seniors.sh.  1: a name that is a thing at home, one without an address and one that doesn't exist: the room must hear the same three times; an ordinary name still gets its address.  2: a save says that the newer card's packet has a wild length, and the room sends a piece of no bytes: nothing may be counted outside the packet.  3: bytes from the world in a wild order, twice, too early, too far away, over the end of the numbers (4 billion) and of the ring: the room must get exactly what was sent.  4: places that no room may reach, by address, as a connection and as a loose message.
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#define main native_main
#include "native.c"
#undef main
static u64 sends(u64 kind,u64 to,u64 port){ u8 f[80]; fill(f,0,80); f[0]=2;f[6]=2;net_two_put(f+12,0x800); u8*p=f+14,*t=f+34; u64 size=kind==6?20:8; p[0]=0x45;net_two_put(p+2,20+size);p[8]=64;p[9]=kind;net_four_put(p+12,HOME_ROOM);net_four_put(p+16,to);net_two_put(p+10,door_sum_end(door_sum(p,20,0)));
 net_two_put(t,1000+port);net_two_put(t+2,port); if(kind==6){t[12]=80;t[13]=T_SYN;net_two_put(t+14,8000);net_two_put(t+16,inner_sum(6,HOME_ROOM,to,t,20));}else net_two_put(t+4,8); u64 was=c_many+u_many; pace_many=0; door_hears(f,34+size); return c_many+u_many-was; }
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);B[19]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;said=take(SAID_ROOM+8);dice=77;
 int w=atoi(v[1]); u64 bad=0; if(!nettest_begin()){puts("no begin");return 2;} outer_on=1;our_ip_=0xc0a80132;way_ip=names_ip=0xc0a80101;door_cut=1;
 if(w==1){ u8 q[]={0,7,1,0,0,1,0,0,0,0,0,0,3,'n','a','s',3,'l','a','n',0,0,1,0,1}; char*what[]={"a thing at home","a name without an address","no such name","an ordinary name"}; u64 says[4],many[4];
  for(int k=0;k<4;k++){ ask_heard(HOME_ROOM,1000+k,HOME_DOOR,q,25); u8 a[60]; memcpy(a,q,25); int i=0;while(i<16&&!q_on[i])i++; if(i==16){puts("not asked");return 2;} net_two_put(a,q_our[i]); a[2]=0x81; a[3]=k==2?0x83:0x80; int has=k==0||k==3; a[7]=has; memcpy(a+25,"\xc0\x0c\0\1\0\1\0\0\0\x3c\0\4\xc0\xa8\1\7",16); if(k==3)memcpy(a+37,"\x5d\xb8\xd8\x22",4); ask_came(i,a,has?41:25); says[k]=door_f[45]; many[k]=door_f[49]; printf("%s: code %llu, %llu addresses\n",what[k],says[k]&15,many[k]); }
  return says[0]!=says[2]||says[1]!=says[2]||many[0]||many[1]||many[2]||says[3]&15||many[3]!=1; }
 if(w==2){ if(!memory_take(32<<20)){puts("no memory");return 2;} pci_start();card_start();nasty_ready(); net_put(K_HAS,(u64)1<<40); net_put(K_BEGUN,1); alarm(20);
  put64(ram(0x1000),0x5000); put64(ram(0x1008),0x0d000000|40<<16|(u64)14<<40); card_put(G_RING_OUT+G_TAIL,1); card_works(); puts("the wild length was thrown away"); return net_is(K_HAS)!=0; }
 if(w==3){ enum{ALL=700000}; static u8 real_[ALL]; for(int i=0;i<ALL;i++)real_[i]=rand()>>7; u64 begins=0xffffffff-200000; u64 got=0,steps=0;
  u64 c=outer_connect(0x5db8d822,80,HOME_ROOM,1001)-1,a=c*2,b=a+1; e_is[a]=e_is[b]=E_OPEN; e_heard[b]=begins; e_room[b]=1000; e_room[a]=0;
  while(got<ALL&&steps++<200000&&!bad){ u8 t[1500]; fill(t,0,20); u64 at=got+e_have[a]; u64 k=rand()%8; int wild=k==7; u64 from=k<3?at:k<5?at+rand()%6000:k==5?(at>9000?at-rand()%9000:0):at+rand()%(RING*2); u64 m=1+rand()%1400; if(from>=ALL)from=ALL-1; if(from+m>ALL)m=ALL-from; memcpy(t+20,real_+from,m);
   u64 number=begins+from; if(wild){ number=begins+at+RING+rand()%1000000000; memset(t+20,0xee,m); } net_four_put(t+4,number); net_four_put(t+8,e_done[b]); t[12]=80; t[13]=T_ACK; net_two_put(t+14,1000); end_hears(b,t,20+m); if(e_is[b]!=E_OPEN){puts("it ended by itself");return 1;}
   if(e_have[a]>RING){puts("more than the ring holds");bad=1;} if(rand()%60==0||e_have[a]==RING){ u64 take_=e_have[a]; for(u64 i=0;i<take_;i++)if(door_memory[a*RING+(e_first[a]+i)%RING]!=real_[got+i]){printf("byte %llu is wrong\n",got+i);bad=1;break;} e_first[a]=(e_first[a]+take_)%RING; e_have[a]=0; got+=take_; } }
  printf("%llu of %d bytes, %llu pieces, the numbers went on at %llx\n",got,(int)ALL,steps,e_heard[b]); return bad||got<ALL||e_heard[b]!=((begins+ALL)&0xffffffff); }
 if(w==4){ our_ip_=0x82380532;way_ip=0x82380501; u64 no[]={0,1,0x0a000001,0x0a000202,0x0afffffe,0x7f000001,0x7fffffff,0x64400001,0x647fffff,0xa9fea9fe,0xac100001,0xac1fffff,0xc0000001,0xc0a80001,0xc0a80101,0xc6120001,0xe0000001,0xefffffff,0xf0000001,0xffffffff,0x82380532,0x82380501,0x82380577}; u64 may[]={0x01010101,0x08080808,0x5db8d822,0xac0f0001,0xac200001,0x643f0001,0x64800001,0xc0a90001};
  for(int i=0;i<sizeof no/8;i++)for(int k=6;k<18;k+=11)if(sends(k,no[i],100+i)){printf("%llx went through (%d)\n",no[i],k);bad=1;} for(int i=0;i<sizeof may/8;i++)for(int k=6;k<18;k+=11)if(!sends(k,may[i],200+i)){printf("%llx was refused (%d)\n",may[i],k);bad=1;} puts(bad?"the list has a hole":"the list holds"); return bad; }
 return 9; }
