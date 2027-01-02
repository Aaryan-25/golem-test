// sound-seniors.c: the sound card of a room. Built by sound-seniors.sh. (2 January 2027, notes/night/sound.md)
// 1: a long sound in pieces of any length, compared bit by bit   2: how loud   3: stop and go on   4: when it calls   5 FILE: a save from before the card   6: saved in the middle of a sound   7: the right   8: recording   9: the time   10 SEED MANY: dice   11: a slow PC
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include MANTLE
#include "test/rooms/pen.c"
static u64 nb[65536];
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=7;return clock_;} if(w==DO_READ)return nb[a&65535]; if(w==DO_WRITE)nb[a&65535]=b;
 if(w==DO_INSIDE){if(a==N_WALL)return ~(u64)0; if(a>=N_WAKE&&a<=N_ENTER||a>=N_TRUE&&a<=N_TRUE+3||a==N_STOPS2)return 0xffffffff00000000; if(a==N_LOCK)return 5; if(a==N_ROOMS)return (u64)1<<55|0x1234; if(a==N_CR4_MAY)return 0x3727ff;}
 if(w==DO_GET_CR0)return 0x80000033; if(w==DO_GET_CR4)return 0x668; if(w==DO_GET_X)return 7; if(w==DO_LISTS){static u8 gdt[256];memset((void*)a,0,44);put16(a,0x47);put64(a+2,(u64)gdt);} if(w==DO_GET_DEBUG)memset((void*)a,0,40); return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16]; static int wrong;
static void want(int yes,char*what){printf("  %s  %s\n",yes?"ok":"NO",what);if(!yes)wrong=1;}
// GOLEM, as carry_now answers (golem/open/mantle.c): it keeps all that it's given. drift: its clock runs that much quicker, in hundred thousandths
static u8 heard[64<<20]; static u64 heard_n,asked[10],refuses,since_; static double wait_n; static long drift;
static u64 golem_(A){u64 n=b,what=get64(n); if(a!=CARRY||what>9)abort(); asked[what]++; if(refuses)return 0; if(what==8||what==5){wait_n=0;return 1;} if(what!=7)return 0;
 u64 p=get64(n+8),k=get64(n+16); if(k>2048||k&3||!may_real()){printf("GOLEM WAS GIVEN WHAT IT MAY NOT GET: %llu bytes, may %llu\n",k,may_real());abort();}
 double went=(clock_-since_)/1e6*48*(1+drift/1e5);  since_=clock_; if(wait_n<=went)wait_n=k?1920:0; else wait_n-=went; if(heard_n+k<sizeof heard)memcpy(heard+heard_n,(void*)p,k); heard_n+=k; wait_n+=k/4; return 1+wait_n;}
static void firmware(void){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=36;orders=1;dice=77;ticks_ms=1000000;loud=0;said=take(SAID_ROOM+8);watch_start();ticks_ms=1000000;door_golem=(u64)golem_;}
static u8 prog[16];
static void rights_(char*t){write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));may_read((u8*)"r");}
static int room_(char*t){rights_(t);int y=room_make(0x400000,prog,16);may_default();if(!y)return 0;put64(room_note+NOTE_KIND,KIND_PC);plugs_start();tune_opens();return 1;}
#define YES "memory 64\nreal sound yes\n"
// what a driver does
static void w_(u64 p,u64 v,u64 b){plugs_out(p,v,b);} static u64 r_(u64 p,u64 b){u64 v=0xffffffff;plugs_in(p,b,&v);return v;}
static u64 list(u64 at,u64 n){w_(0xcf8,0x80002800|at&252,4);return r_(0xcfc+(at&3),n);} static void list_put(u64 at,u64 v,u64 n){w_(0xcf8,0x80002800|at&252,4);w_(0xcfc+(at&3),v,n);}
#define BOX 0xc800
#define OUT 0xc810
static void driver_(u64 loud_){list_put(4,5,2);w_(BOX+0x2c,2,4);w_(0xc402,loud_,2);w_(0xc418,loud_?0x0808:0x0808,2);w_(OUT+11,2,1);}
static void line_(u64 lst,u64 i,u64 at,u64 n,u64 how){u8 l[8];put32((u64)l,at);put16((u64)l+4,n);put16((u64)l+6,how);ram_in(lst+(i&31)*8,l,8);}
static void some(double ms){clock_+=ms*1e6;plugs_beat();}
static u8 in_[64<<20]; static u64 in_n;
// play n numbers out of a row of any numbers, in pieces as the dice say, with a system that fills its list in time
static u64 fed,now_,ready; static u64 ends[32];
static void feed(u64 n,u64 from,u64 room_){while(fed<n&&((ready+1)&31)!=(r_(OUT+4,1)&31)&&((ready+2)&31)!=(r_(OUT+4,1)&31)){u64 k=roll(6)?1+roll(3000):roll(3)?roll(4):65534;if(k>n-fed)k=n-fed;u64 i=(ready+1)&31;u64 at=from+(fed*2)%room_;if(at+k*2>from+room_)k=(from+room_-at)/2;ram_in(at,in_+fed*2,k*2);line_(0x10000,i,at,k,0x8000);fed+=k;ready=i;}}
static int plays_(u64 n,int stops,int saves){
 in_n=n*2;for(u64 i=0;i<n;i++)put16((u64)in_+i*2,strange());heard_n=0;fed=0;ready=31; w_(OUT,0x10000,4); feed(n,0x100000,0x200000); w_(OUT+5,ready,1); w_(OUT+11,0x15,1); u64 turns=0;
 while(heard_n<in_n&&turns<2000000){turns++;some(roll(20)/4.0);if(roll(2)){r_(OUT+8,2);r_(OUT+4,1);}if(r_(OUT+6,2)&0x1c)w_(OUT+6,0x1c,2);u64 was=ready;feed(n,0x100000,0x200000);if(was!=ready)w_(OUT+5,ready,1);
  if(stops&&roll(300)==0){w_(OUT+11,0x14,1);u64 h=heard_n;some(1);h=heard_n;for(int i=0;i<20;i++)some(3);if(heard_n!=h)return 0;w_(OUT+11,0x15,1);}
  if(saves&&roll(700)==0){room_pause();if(!save_room()||!load_from((u8*)save_path(save_name)))return 0;delete(save_path(save_name));clock_+=roll(5000)*1000000ull;if(!room_wake())return 0;tune_opens();}
  if(r_(OUT+6,2)&1&&fed>=n)break;}
 return heard_n==((in_n+3)&~3ull)&&!memcmp(heard,in_,in_n);}
static u8 f_[64<<20]; static u64 fn; static u64 load_(void){pipe_memory=f_;pipe_long=fn;u64 y=load_from(0);pipe_memory=0;pipe_long=0;return y;}
static void saved_out(void){u8*s=read_file(save_path(save_name));fn=file_size;memcpy(f_,s,fn);give(s);delete(save_path(save_name));}
static u64 ram_marks(void){u64 h=marks_first();for(u64 i=0;i<ram_many;i++){u64*p=(u64*)ram_at[i];for(u64 k=0;k<ram_run(ram_from[i])/8;k++)h=(h^p[k])*0x100000001b3;}return h;}
int main(int n,char**v){
 firmware(); int w=atoi(v[1]);
 if(w==1){ want(room_(YES),"a room with a sound card"); if(wrong)return 1; want(list(0,4)==0x24158086&&list(8,4)>>8==0x040100&&list(0x3c,1)==5,"it stands in the list of parts, with line 5"); list_put(0x3c,10,1); want(list(0x3c,1)==5,"and the line can't be changed");
  driver_(0); want(r_(BOX+0x30,4)==0x100&&r_(0xc47c,2)==0x8384&&r_(0xc47e,2)==0x7600,"its mixer is awake and says who made it"); want(plays_(3000000,0,0),"3000000 numbers in pieces from 0 to 65534, also odd ones: all came out, in order, to the last bit"); printf("       (Golem was asked %llu times)\n",asked[7]);
  for(int i=0;i<200;i++)some(1); u64 a=asked[7]; for(int i=0;i<2000;i++)some(1); want(asked[7]==a,"when the sound is over, Golem is left in peace"); room_end(); want(asked[5]>0,"and the chip may sleep when the room ends"); return wrong; }
 if(w==2){ if(!room_(YES))return 1; driver_(0); for(int s=0;s<33;s++){ u64 l=s<32?s:0; w_(0xc402,s==32?0x8000:l<<8|(31-l),2); w_(0xc418,s%3==0?0x0808:s%3==1?0x0c08:0x0003,2); u64 k=4000; for(u64 i=0;i<k;i++)put16((u64)in_+i*2,strange()); ram_in(0x100000,in_,k*2); w_(OUT+11,2,1); w_(OUT,0x10000,4); line_(0x10000,0,0x100000,k,0); w_(OUT+5,0,1); heard_n=0; w_(OUT+11,1,1); for(int i=0;i<60;i++)some(1);
   int good=heard_n==k*2; for(u64 i=0;good&&i<k;i++){ double steps=(i&1)?31-l:l+(s%3==1?4:0); double x=(short)get16((u64)in_+i*2)*(s==32?0:pow(10,-steps*1.5/20)); if(fabs(x-(short)get16((u64)heard+i*2))>6)good=0; } if(!good||s==0||s==32){char z[90];sprintf(z,s==32?"switched off: silence":"the mixer at %d and %d: each ear as loud as it should be",s,31-s);want(good,z);} }
  want(!wrong,"all 32 steps"); room_end(); return wrong; }
 if(w==3){ if(!room_(YES))return 1; driver_(0); want(plays_(2000000,1,0),"stopped and started again and again: nothing is played meanwhile, nothing is lost, nothing twice"); room_end(); return wrong; }
 if(w==4){ if(!room_(YES))return 1; driver_(0); w_(OUT,0x10000,4); for(int i=0;i<4;i++)line_(0x10000,i,0x100000,960,i==1?0x8000:0); w_(OUT+5,3,1); w_(OUT+11,0x15,1); int y=1; for(int i=0;i<19;i++){some(1);y=y&&!(chip(C_HELD)>>5&1);} want(y,"a piece that doesn't want to call: silent"); some(2); want(chip(C_HELD)>>5&1&&r_(OUT+6,2)==8&&r_(OUT+4,1)==2&&r_(BOX+0x30,1)==0x40,"the second one calls when it's done, after 20 thousandths of a second"); w_(OUT+6,8,2); want(!(chip(C_HELD)>>5&1),"and is quiet once it was heard"); for(int i=0;i<25;i++)some(1); want(r_(OUT+6,2)==7&&chip(C_HELD)>>5&1&&r_(OUT+4,1)==3,"at the end of the list it stands still, and calls"); w_(OUT+6,0x1c,2); want(r_(OUT+6,2)==3&&!(chip(C_HELD)>>5&1),"that it stands still can't be wiped away"); heard_n=0; line_(0x10000,4,0x100000,960,0); w_(OUT+5,4,1); some(11); want(heard_n==1920,"one more line is ready: it goes on by itself"); list_put(4,0x405,2); for(int i=0;i<30;i++)some(1); want(!(chip(C_HELD)>>5&1),"with its plug switched off in the list of parts it never calls"); list_put(4,1,2); heard_n=0; w_(OUT+5,20,1); for(int i=0;i<30;i++)some(1); want(!heard_n,"and if it may not reach into the memory, it fetches nothing");
  w_(OUT+11,2,1); want(!r_(OUT,4)&&r_(OUT+4,4)==0x10000&&r_(OUT+11,1)==0x14,"begun anew: everything wiped, but for what it shall call"); want(r_(BOX+0x34,1)==0&&r_(BOX+0x34,1)==1,"the lock for the mixer"); r_(0xc402,2); want(r_(BOX+0x34,1)==0,"is open again after the mixer was asked"); room_end(); return wrong; }
 if(w==5){ FILE*q=fopen(v[2],"rb");fn=fread(f_,1,sizeof f_,q);fclose(q); rights_(YES); may_default(); want(load_()&&room_wake(),"a save from before the card goes on, also if its file now says real sound yes"); if(wrong)return 1; tune_opens(); want(list(0,4)==0xffffffff&&r_(0xc402,2)==0xffffffff&&!voice_has(0xc402),"it has no card: the system in it doesn't know one"); for(int i=0;i<50;i++)some(1); want(!asked[7]&&!asked[8],"and Golem isn't asked for anything"); room_pause(); want(save_room(),"it's saved again"); saved_out(); want(load_()&&room_wake(),"and loaded"); room_end();
  // (the other way round: an older Mantle that never heard of number 6 just carries its page along)
  return wrong; }
 if(w==6){ if(!room_(YES))return 1; driver_(0); want(plays_(2000000,0,1),"saved and loaded in the middle of it, again and again: the sound goes on at the very next number"); room_end(); return wrong; }
 if(w==7){ struct{char*s;int yes;}q[]={{"real sound yes\n",1},{"real sound no\n",0},{"memory 64\n",0},{"sound yes\n",0},{"real sound\n",0},{"real sound YES\n",0},{"real sound yes please\n",0},{"  real sound yes  \n",1},{"real sound yes\nreal sound no\n",0},{"real sound no\nreal sound yes\n",0},{"real sound yes\nvirus room yes\n",0}};
  for(int i=0;i<11;i++){rights_(q[i].s);char z[200];sprintf(z,"\"%.40s\" is %s",q[i].s,q[i].yes?"yes":"no");for(char*c=z;*c;c++)if(*c==10)*c='/';want(may_real()==q[i].yes,z);}
  rights_("real sound yes\n"); want(!may_sound(),"and the beeps of the old loudspeaker are another right"); rights_("sound yes # mine\nreal sound no\n"); want(may_set((u8*)"r",(u8*)"real sound",(u8*)"yes")&&may_read((u8*)"r")&&may_real(),"Lantern's word changes its line"); may_set((u8*)"r",(u8*)"sound",(u8*)"yes"); may_read((u8*)"r"); want(may_sound()&&may_real(),"and the one for the beeps leaves it alone");
  want(room_("memory 64\n"),"a room without the line"); want(list(0,4)==0xffffffff&&r_(0xc402,2)==0xffffffff,"finds no card"); tune_opens(); want(!asked[8],"and the PC's sound chip isn't woken"); room_end();
  if(!room_(YES))return 1; driver_(0); room_pause(); want(save_room(),"a save with a card in it"); saved_out(); rights_("memory 64\n"); may_default(); want(load_()&&room_wake(),"is loaded after the right was taken away"); u64 a8=asked[8]; heard_n=0; tune_opens(); w_(OUT,0x10000,4); for(int i=0;i<32;i++)line_(0x10000,i,0x100000,960,0x8000); w_(OUT+5,31,1); w_(OUT+11,0x15,1); for(int i=0;i<100;i++)some(1); want(asked[8]==a8&&!heard_n,"not one byte comes out"); want(r_(OUT+4,1)>5,"but its card goes on, so the system in it doesn't hang"); room_end();
  refuses=1; if(!room_(YES))return 1; driver_(0); u64 a7=asked[7]; w_(OUT,0x10000,4); for(int i=0;i<32;i++)line_(0x10000,i,0x100000,960,0x8000); w_(OUT+5,31,1); w_(OUT+11,0x15,1); for(int i=0;i<100;i++)some(1); want(asked[7]==a7&&r_(OUT+4,1)>5,"Golem can't play: the card goes on all the same, and asks no more"); room_end(); return wrong; }
 if(w==8){ if(!room_(YES))return 1; driver_(0); for(int b=0;b<48;b+=32){w_(BOX+b,0x10000,4);for(int i=0;i<32;i++)line_(0x10000,i,0x100000+i*4096,2000,0x8000);w_(BOX+b+5,31,1);} u64 h=ram_marks(); w_(BOX+11,0x1d,1); w_(BOX+0x2b,0x1d,1); for(int i=0;i<3000;i++)some(1); want(h==ram_marks(),"both boxes that record were switched on for three seconds: not one byte of the room changed"); want(r_(BOX+4,1)==0&&r_(BOX+0x24,1)==0&&!(chip(C_HELD)>>5&1),"they never move, and never call"); want(!r_(0xc40e,2)&&!r_(0xc41a,2),"and the mixer knows no microphone"); w_(0xc40e,0x1234,2); want(!r_(0xc40e,2),"also not if one insists"); room_end(); return wrong; }
 if(w==9){ for(int k=0;k<3;k++){ drift=(long[]){0,300,-300}[k]; if(!room_(YES))return 1; driver_(0); w_(OUT,0x10000,4); for(int i=0;i<32;i++)line_(0x10000,i,0x100000,9600,0); w_(OUT+5,31,1); heard_n=0; since_=clock_; w_(OUT+11,1,1); u64 t=clock_; double low=99999,high=0; while(clock_-t<20000000000ull){some(roll(6)+.3);w_(OUT+5,(r_(OUT+4,1)+30)&31,1);if(clock_-t>3000000000ull){if(wait_n<low)low=wait_n;if(wait_n>high)high=wait_n;}} double s=heard_n/4/((clock_-t)/1e9); char z[160]; sprintf(z,"20 seconds: %.0f moments a second. Golem's clock %+.1f in a hundred: from %.0f to %.0f moments waited there",s,drift/1e3,low,high); want(fabs(s-48000*(1+drift/1e5))<200&&low>600&&high<4000,z); room_end(); }
  drift=0; if(!room_(YES))return 1; driver_(0); w_(OUT,0x10000,4); for(int i=0;i<32;i++)line_(0x10000,i,0x100000,65534,0); w_(OUT+5,31,1); w_(OUT+11,1,1); some(1); heard_n=0; some(7000); want(heard_n==2048,"seven seconds nobody looked: one turn is over after 512 moments"); for(int i=0;i<60;i++)some(0.01); want(heard_n>=1900*4&&heard_n<2100*4,"and only 40 thousandths of a second are made up for"); room_end(); return wrong; }
 // (as Linux's driver measures the card: the same place twice, or ask again. 1000 times at most; its second start has no such end)
 if(w==11){ double cost[]={0.002,0.03,0.12,0.25,0.4}; for(int c=0;c<5;c++){ if(!room_(YES))return 1; driver_(0); int most=0; double off=0; for(int k=0;k<40;k++){ for(int i=0;i<32;i++)line_(0x10000,i,0x100000+(i&1)*16384,8192,0x8000); w_(OUT+11,2,1); w_(OUT,0x10000,4); w_(OUT+5,31,1); w_(OUT+11,0x11,1); u64 t=clock_; for(int i=0;i<50;i++)some(1); double due_=0; int tries=0;
   while(tries<1000){ u64 a[4]; for(int i=0;i<4;i++){clock_+=cost[c]*1e6; if(roll(8)==0)plugs_beat(); a[i]=i&1?r_(OUT+8,2):r_(OUT+4,1);} tries++; if(a[1]&&a[0]==a[2]&&a[1]==a[3]){due_=(a[0]*8192+8192-a[1])/96.0-(clock_-t)/1e6;break;} } if(tries>most)most=tries; if(fabs(due_)>fabs(off))off=due_; some(3); }
   char z[200]; sprintf(z,"each question takes %.3f thousandths of a second: the same answer twice after %d tries at most, and wrong by %.1f thousandths at most",cost[c],most,off); want(most<20&&fabs(off)<6,z); room_end(); } return wrong; }
 if(w==10){ u64 s=atoi(v[2]),many=atoi(v[3]),played=0,calls=0;
  for(u64 r=0;r<many;r++){ dice=(s+r)*0x9e3779b97f4a7c15|1; for(int i=0;i<8;i++)roll(2); refuses=roll(10)==0; int yes=roll(5)!=0; if(!room_(yes?YES:"memory 64\n")){puts("not made");return 1;} if(roll(3))driver_(roll(3)?0:strange()); u64 had=heard_n;
   for(int q=0;q<400;q++){ u64 k=roll(14); u64 at[]={0x10000,0,room_size-8,room_size-256,room_size-252,room_size,0xfffffff8,0xffffff00,roll(room_size),strange()};
    if(k<3)w_(OUT+(roll(6)?0:roll(3)*16-16),at[roll(10)],4); else if(k<5){u64 l=roll(3)?0x10000:at[roll(8)]; for(int i=0;i<32;i++){u64 p=roll(3)?roll(room_size/2)*2:roll(2)?room_size-roll(300):roll(2)?0xffffffff-roll(70000):strange(); u64 z=roll(4)?roll(40)*roll(40):roll(3)?0:roll(65536); line_(l,i,p,z,strange());}}
    else if(k==5)w_(OUT+5,roll(4)?roll(32):strange(),1); else if(k<8)w_(OUT+11+(roll(8)?0:roll(3)*16-16),roll(3)?0x15:roll(2)?2:strange(),1); else if(k==8)w_(BOX+roll(70),strange(),1<<roll(3)); else if(k==9)w_(0xc400+roll(260),strange(),1<<roll(3)); else if(k==10){r_(BOX+roll(70),1<<roll(3));r_(0xc400+roll(260),1<<roll(3));}
    else if(k==11){if(roll(3)==0)list_put(roll(2)?4:roll(64)&~3,roll(2)?5:strange(),4);if(roll(3)==0){list_put(0x10,0xc401,4);list_put(0x14,0xc801,4);list_put(4,5,2);}}
    else if(k==12){if(roll(6)==0)for(int i=0;i<4;i++)put64(extra(X_VOICE)+roll(AC_SIZE/8)*8,roll(2)?strange():roll(70000));}      // as from a save that somebody wrote by hand
    else if(roll(12)==0){room_pause();u64 y=save_room()&&load_from((u8*)save_path(save_name));delete(save_path(save_name));if(!y||!room_wake()){puts("a save didn't come back");return 1;}tune_opens();}
    u64 h=q%40==0?ram_marks():0; for(u64 i=roll(4);i;i--)some(roll(30)/3.0); if(h&&h!=ram_marks()){printf("THE CARD WROTE INTO THE ROOM: room %llu\n",s+r);return 1;} nap_(roll(2)); calls+=chip(C_HELD)>>5&1; if(!yes&&heard_n!=had){printf("SOUND WITHOUT THE RIGHT: room %llu\n",s+r);return 1;} }
   if(!wall_right()){printf("THE WALL LEADS OUTSIDE: room %llu\n",s+r);return 1;} played+=heard_n-had; if(heard_n>sizeof heard/2)heard_n=0; room_end(); }
  printf("DICE 1: %llu rooms, %llu KB played, called %llu times\n",many,played/1024,calls); return !played; }
 return 9; }
