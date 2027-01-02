// film-seniors.c: FILM (mantle/view/film.c, reel.c), by dice, on the building computer with gcc's memory guards. Built by film-seniors.sh.
// The dice play a room that changes its picture, its size, its paints, and lies about them. Beside it this test keeps a plain copy of every picture, made by rules of its own. Afterwards every picture is made again from the film, and compared byte by byte.
// film SEED MANY SMALL: SMALL=1: a ring of 5 MB, so that many pictures have to go early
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
static u64 nb[65536];
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;} if(w==DO_READ)return nb[a&65535]; if(w==DO_WRITE)nb[a&65535]=b;
 if(w==DO_INSIDE){if(a==N_WALL)return ~(u64)0; if(a>=N_WAKE&&a<=N_ENTER||a>=N_TRUE&&a<=N_TRUE+3||a==N_STOPS2)return 0xffffffff00000000; if(a==N_LOCK)return 5; if(a==N_ROOMS)return (u64)1<<55|0x1234; if(a==N_CR4_MAY)return 0x3727ff;}
 if(w==DO_GET_CR0)return 0x80000033; if(w==DO_GET_CR4)return 0x668; if(w==DO_GET_X)return 7; if(w==DO_LISTS){static u8 gdt[256];memset((void*)a,0,44);put16(a,0x47);put64(a+2,(u64)gdt);} if(w==DO_GET_DEBUG)memset((void*)a,0,40); return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16]; static int wrong;
static u64 pool_(A){clock_+=5000;u64 p=(u64)malloc(b+8);if(!p)return 9;*(u64*)p=b;memset((void*)(p+8),0xa5,b);*(u64*)c=p+8;return 0;} static u64 pfree2(A){free((void*)(a-8));return 0;}
static u64 most_pages; static u64 pages2(A){if(most_pages&&c>most_pages)return 9;return pages(a,b,c,d,e,f,g,h,i,j);}
#define NO(...) do{wrong++;printf("  NO  ");printf(__VA_ARGS__);puts("");if(wrong>8){puts("FILM 0");exit(1);}}while(0)
static u64 rnd(void){static u64 s;if(!s)s=dice;s^=s<<13;s^=s>>7;s^=s<<17;return s>>3;}
static u64 key_(A){return 1;}
static void firmware(void){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages2;B[6]=(u64)pfree;B[8]=(u64)pool_;B[9]=(u64)pfree2;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)key_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=36;orders=1;ticks_ms=1000000;loud=0;said=take(SAID_ROOM+8);watch_start();}
static u8 prog[16];
static int room_(char*n,char*t){char p[99];sprintf(p,"mantle\\rooms\\%s.txt",n);write_file((u8*)p,(u8*)t,strlen(t));may_read((u8*)n);int y=room_make(0x200000,prog,16);may_default();if(!y)return 0;put64(room_note+NOTE_KIND,KIND_PC);put64(room_note+NOTE_UEFI,1);plugs_start();nb[R_CR0]=0x80000011;with_screen=1;return 1;}
static void dot_out(u64 n,u64 v){plugs_out(0x1ce,n,2);plugs_out(0x1cf,v,2);} static u64 dot_in(u64 n){plugs_out(0x1ce,n,2);return plugs_in(0x1cf,2,&n)?n:0;}
static u64 on_(u64 w,u64 h,u64 b){dot_out(4,0);dot_out(1,w);dot_out(2,h);dot_out(3,b);dot_out(4,0x41);return dot_in(4)&1;}
// ---- the plain copy: what each look must have seen
typedef struct{u64 t,k,w,h,n;u8*d;}One; static One seen[4000]; static int seens;
static int grain(int x,int y){int v=0,q=x^y;for(int i=0;i<3;i++)v|=((q>>i&1)<<1|(y>>i&1))<<(2*(2-i));return v;}      // (the 8 by 8 pattern, worked out instead of read)
static u64 colour_(u8*c,u64 bits,u8*p){if(bits==32)return get32((u64)p)&0xffffff;if(bits==16){u64 q=get16((u64)p);return ((q>>11)*527+23)>>6<<16|((q>>5&63)*259+33)>>6<<8|((q&31)*527+23)>>6;}u8*o=c+V_PAINT+(*p&c[V_PAINT_MASK])*3;u64 r=0;for(int i=0;i<3;i++)r=r<<8|(c[V_FINE]?o[i]:((o[i]&63)*259+33)>>6);return r;}
static void must(One*o){ memset(o,0,sizeof*o); u8*c=card();
 if(card_big(V_BIG)&&picture_kind()){ o->k=2;o->w=card_big(V_WIDE);o->h=card_big(V_HIGH);u64 b=card_big(V_BITS),l=card_big(V_LINE),f=card_big(V_FROM),n=(o->w+7)/8; o->n=n*o->h;o->d=calloc(1,o->n+1);
  for(u64 y=0;y<o->h;y++){if(f+y*l+o->w*b/8>picture_memory())continue;for(u64 x=0;x<o->w;x++){u64 q=colour_(c,b,(u8*)picture_mem(f+y*l+x*b/8));u64 g=((q>>16)*77+(q>>8&255)*150+(q&255)*29)>>8;if(g>(u64)grain(x&7,y&7)*4)o->d[y*n+x/8]|=1<<(x&7);}}}
 else{o->k=1;o->w=80;o->h=25;o->n=4000;o->d=malloc(4000);memcpy(o->d,screen_letters(),4000);} }
// all: make every picture of the film again, and compare it with the plain copies
static u64 compare(const char*when){ u64 f=reel_table(),n=get64(f+RL_MANY),base=get64(f+RL_BASE)!=0; static u8 d[REEL_OLD_SIZE]; u64 is[3]={0}; u64 k=0;
 if(base){memcpy(d,(u8*)f+REEL_OLD,REEL_OLD_SIZE);memcpy(is,(u8*)f+RL_BASE,24);} else memset(d,0,sizeof d);
 for(u64 i=0;i<n+base;i++){ u64 t; if(base&&!i)t=get64(f+RL_BASE_TIME); else{u64 r=reel_row(f,i-base);t=get64(r+RR_TIME);reel_lay(f,r,d,(u64)is);}
  int j=0;while(j<seens&&seen[j].t!=t)j++; if(j==seens){NO("%s: picture %llu is from a moment when nobody looked",when,i);continue;} One*o=seen+j; if(is[0]!=o->k||is[1]!=o->w||is[2]!=o->h||memcmp(d,o->d,o->n))NO("%s: picture %llu of %llu isn't what stood there (%llu by %llu, must be %llu by %llu)",when,i,n+base,is[1],is[2],o->w,o->h); k++; }
 // every picture that stood there in the last minute, and was different from the one before, must be on it (unless there was no room)
 u64 now=get64(f+RL_CLOCK); if(!get64(f+RL_EARLY)){u64 must_=0,have=n; for(int j=1;j<seens;j++){One*a=seen+j-1,*b=seen+j; if(now-b->t>REEL_MINUTE)continue; if(a->k!=b->k||a->w!=b->w||a->h!=b->h||memcmp(a->d,b->d,a->n))must_++;} if(have<must_)NO("%s: %llu different pictures stood there in the last minute, and the film has %llu",when,must_,have);}
 return k; }
int main(int na,char**v){ dice=atoi(v[1])*0x9e3779b97f4a7c15+1; u64 many=atoi(v[2]); int small_=na>3&&atoi(v[3]); firmware(); ears=(u64)calloc(1,1<<20); put64(ears,0); u64 made=0,looks=0,early=0,lies=0;
 write_file((u8*)"golem\\settings.txt",(u8*)"set film-rooms off\n",19); if(!room_("r","memory 64\n")){puts("no room");return 2;} film_start(0); film_look(); if(reel_table())NO("it's off, and there's a film"); room_end();
 write_file((u8*)"golem\\settings.txt",(u8*)"set film-rooms on\n",18);
 for(u64 s=0;s<many;s++){ int big=rnd()%2; char name[9]; sprintf(name,"r%llu",s%3); if(!room_(name,big?"memory 64\nbig picture yes\n":"memory 64\n")){puts("no room");return 2;}
  if(small_)most_pages=(REEL_LINES+6000000)/4096; film_start(0); most_pages=0; u64 f=reel_table(); if(!f){NO("no film");return 1;} if(get64(f+RL_MANY)||get64(f+RL_BASE))NO("a new room, and its film isn't empty");
  for(int i=0;i<seens;i++)free(seen[i].d); seens=0; u64 steps=100+rnd()%400; u64 W=80,H=25,bits=0;
  for(u64 q=0;q<steps;q++){ u64 what=rnd()%20; u8*c=card();
   if(what==0||(q==3)){u64 m[][2]={{640,480},{800,600},{1024,768},{64,64},{320,200},{1280,800},{1920,1200}};u64 i=rnd()%(big?7:5);u64 b=8<<rnd()%3;if(on_(m[i][0],m[i][1],b)){W=m[i][0];H=m[i][1];bits=b;}}
   else if(what==1){dot_out(4,0);bits=0;}
   else if(what==2&&bits){for(int k=0;k<768;k++)c[V_PAINT+k]=rnd();c[V_FINE]=1;c[V_PAINT_MASK]=255;}
   else if(what==3&&bits&&!small_){ // it lies: numbers that no honest driver writes, straight into the card, as a tricked Mantle could
    lies++; u64 w=card_big(V_WIDE),h=card_big(V_HIGH),l=card_big(V_LINE),o=card_big(V_FROM); u64 which=rnd()%4; if(which==0)card_big_put(V_WIDE,rnd()%3?1921+rnd()%9000:0); if(which==1)card_big_put(V_HIGH,rnd()%2?~(u64)0:5000); if(which==2)card_big_put(V_LINE,rnd()); if(which==3)card_big_put(V_FROM,rnd()%2?picture_memory()-rnd()%99999:rnd()*7);
    clock_+=300000000; film_look(); card_big_put(V_WIDE,w);card_big_put(V_HIGH,h);card_big_put(V_LINE,l);card_big_put(V_FROM,o); One o_;must(&o_); u64 t=get64(f+RL_CLOCK); if(seens<3999){if(which>1){ /* (which lines were there is the card's business; this moment isn't compared, but the next look must be right) */ } free(o_.d);} 
    // the moment of the lie: forget it on both sides
    clock_+=300000000; seens=0; reel_away(); film_start(0); f=reel_table(); if(!f){NO("no film after a lie");return 1;} }
   else if(what<9&&bits){u64 y=rnd()%H,n=1+rnd()%40;for(;n&&y<H;n--,y++)for(u64 x=0;x<W*bits/8;x+=8)put64(picture_mem(y*card_big(V_LINE)+x),rnd()*0x9e3779b97f4a7c15);}
   else if(what==9&&bits){u64 y=rnd()%H,x=rnd()%W;*(u8*)picture_mem(y*card_big(V_LINE)+x*bits/8)^=255;}      // one dot
   else if((what==10||(small_&&what>13&&what!=15))&&bits)for(u64 x=0;x<card_big(V_LINE)*H;x+=8)put64(picture_mem(x),rnd()*0x9e3779b97f4a7c15);
   else if(what<14&&!bits){for(int k=rnd()%200;k;k--)put16((u64)screen_letters()+rnd()%2000*2,rnd());}
   clock_+=(what==15?2500:200+rnd()%300)*(u64)1000000; u64 t0=get64(f+RL_CLOCK); film_next=0; film_look(); u64 t=get64(f+RL_CLOCK); if(t==t0&&seens)NO("the film's clock stands still"); if(t>t0+1000)NO("a long gap counted as film"); One*o=seen+seens; must(o); o->t=t; seens++; looks++; u64 n=get64(f+RL_MANY); if(n>REEL_MOST)NO("too many pictures");
   if(q%60==59)made+=compare("in the middle");
   if(rnd()%60==0){ // it waits, and goes on
    film_stop(); room_pause(); may_default(); may_again(); if(!room_wake()){NO("it can't go on");return 1;} with_screen=1; u64 h=get64(f+RL_MANY); film_start(1); if(reel_table()!=f||get64(f+RL_MANY)!=h)NO("a room went on, and its film didn't"); } }
  made+=compare("at the end"); // a film with wrong numbers in it (the page in Eye must not fall over it): every size, every place. The guards see each byte outside
  {u64 was[6];for(int i=0;i<200&&get64(f+RL_MANY);i++){u64 r=reel_row(f,rnd()%get64(f+RL_MANY));memcpy(was,(void*)r,48);u64 at=RR_KIND+rnd()%5*8;put64(r+at,rnd()%3?rnd()%6000:rnd()%2?~(u64)0:rnd()<<20);if(i%4==0){put64(r+RR_KIND,2);put64(r+RR_WIDE,1+rnd()%9000);put64(r+RR_HIGH,1+rnd()%9000);}u8*d=malloc(REEL_OLD_SIZE);u64 is[3]={was[1],was[2],was[3]};reel_lay(f,r,d,(u64)is);if(!reel_right(is[0],is[1],is[2])||is[1]>1920||is[2]>1200)NO("a picture of %llu by %llu was believed",is[1],is[2]);free(d);memcpy((void*)r,was,48);}} early+=get64(f+RL_EARLY); film_stop(); room_end(); if(reel_table()!=f)NO("the film must stay when the room is gone"); }
 // another room: the old film goes, wiped. Switched off: gone too
 u64 f=reel_table(); room_("other","memory 64\n"); film_start(1); if(!reel_table()||!same((u8*)reel_table()+RL_ROOM,(u8*)"other")||get64(reel_table()+RL_MANY))NO("another room, and it got the film of the one before");
 write_file((u8*)"golem\\settings.txt",(u8*)"set film-rooms off\n",19); film_start(1); if(reel_table())NO("switched off, and the film is still there"); most_pages=100; write_file((u8*)"golem\\settings.txt",(u8*)"set film-rooms on\n",18); film_start(0); if(film_at||reel_table())NO("no memory, and a film"); film_look(); most_pages=0; room_end();
 printf("  %llu looks, %llu pictures made again and compared, %llu lies, %llu went early\n",looks,made,lies,early); if(!made||(small_&&!early))NO("the dice hardly did anything"); puts(wrong?"FILM 0":"FILM 1"); return wrong!=0; }
