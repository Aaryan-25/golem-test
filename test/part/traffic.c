// traffic.c: the table of the internet's traffic (golem/traffic.c, golem/online/count.c), with Golem's own scripts, a pretend phone, a pretend Wi-Fi chip, and a second counter that was written separately. Built by traffic.sh.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#define signal g_signal
#define abs g_abs
#include GOLEM_ALL
#define A u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j
static int bad, held, held_most; static void want_(int is,char*what){ printf("  %s %s\n",is?"ok  ":"NO  ",what); if(!is)bad=1; }
static u64 yes_(A){return 0;} static u64 hold(A){held++; if(held>held_most)held_most=held; return 4;} static u64 letgo(A){held--; return 0;}
static u64 pool(A){ if(b==128)*(u64*)c=(u64)mmap(0,4096,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); else *(u64*)c=(u64)malloc(b); return 0; }
static u64 pfree(A){free((void*)a);return 0;}
static u64 who_has(A){ *(u64*)c=a; return 0; }                       // (phone_there asks whether both faces are still there)
// the pretend phone: what it was given, and what it gives
static u64 cable_out,cable_out_many,cable_in,cable_in_many; static int phone_says_no; static u8 came[20000]; static u64 came_n;
static u64 phone(A){ u64*n=(u64*)d;
 if(b==2){ if(phone_says_no)return 7; u8*p=(u8*)c; u64 l=get32((u64)p+12); if(get32((u64)p)!=1||l+44>*n){printf("a packet with a wrong top\n");bad=1;} cable_out+=l; cable_out_many++; return 0; }
 if(!came_n)return 1; memcpy((u8*)c,came,came_n); *n=came_n; came_n=0; return 0; }
// the pretend Wi-Fi chip: 24 bytes of its own on top of what we hand over, without the 6 it leaves out
static u64 radio_out; static int chip_says_no; u64 air_put(u8*h,u8*p,u64 n,u64 quick){ if(chip_says_no)return 0; radio_out+=n+6-(air_has&1)*24; cable_out_many++; return 1; }
static u64 dice=88172645463325252ull; static u64 die(u64 n){ dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return (dice>>11)%n; }

// ---- the second counter: as many rows as it likes, found by going through all of them
typedef struct { char who[24]; int shelf; u64 kind,ip,port,ours,out,in,calls; int seen; } row_t; static row_t M[40000]; static int m; static u64 left_out,left_in;
static row_t*model(int shelf,char*who,u64 kind,u64 ip,u64 port,int make){ for(int q=0;q<m;q++)if(M[q].shelf==shelf&&!strcmp(M[q].who,who)&&M[q].kind==kind&&M[q].ip==ip&&M[q].port==port)return M+q; if(!make)return 0; row_t*r=M+m++; memset(r,0,sizeof*r); strcpy(r->who,who); r->shelf=shelf; r->kind=kind; r->ip=ip; r->port=port; return r; }
static void be16(u8*p,u64 v){p[0]=v>>8;p[1]=v;} static void be32(u8*p,u64 v){be16(p,v>>16);be16(p+2,v);}
// make: an honest packet. way 0 = from us
static u64 make(u8*e,int way,u64 kind,u64 ip,u64 port,u64 ours,u64 flags,u64 body){ memset(e,0,14+20+20+body); be16(e+12,0x800); u8*p=e+14; p[0]=0x45; p[9]=kind; be32(p+(way?16:12),0xc0a80007); be32(p+(way?12:16),ip); u64 top=kind==6?20:kind==17?8:0; be16(p+2,20+top+body); if(top){ be16(p+20,way?port:ours); be16(p+22,way?ours:port);} if(kind==6){p[32]=0x50;p[33]=flags;} for(u64 q=0;q<body;q++)p[20+top+q]=die(256); return 34+top+body; }
static char*now_who="golem"; static void as(char*who,int guest){ now_who=who; if(guest){strcpy((char*)ears+EAR_GUEST,who); count_guest=1;} else {count_guest=0; ear_as((u8*)who);} }
static void out_goes(u8*e,u64 n){ memcpy(out+44,e,n); send_ethernet(n); }
static int in_comes(u8*e,u64 n){ if(air){ if(!air_pile)air_pile=take(PILE_MOST*PILE_EACH); u8*to=air_pile+((pile_first+pile_many)&(PILE_MOST-1))*PILE_EACH; put16((u64)to,n); memcpy(to+2,e,n); pile_many++; only_look=1; int r=next_packet(); only_look=0; cable_in+=n; cable_in_many++; return r; }
 memset(came,0,44); put32((u64)came,1); put32((u64)came+4,n+44); put32((u64)came+8,36); put32((u64)came+12,n); memcpy(came+44,e,n); came_n=n+44; pile_at=pile_size=0; int r=next_packet(); if(r){cable_in+=n;cable_in_many++;} return r&&packet_size==n&&!memcmp(packet,e,n); }
static u64 tab(){return traffic_table();} static u64 rowof(u64 i){return traffic_row(tab(),i);}
static int sums_fit(){ u64 t=tab(); return traffic_fits(t)&&get64(t+T_OUT)==cable_out+radio_out&&get64(t+T_IN)==cable_in&&get64(t+T_OUT_MANY)==cable_out_many&&get64(t+T_IN_MANY)==cable_in_many; }
static void fresh(){ u64 t=tab(); if(t){ fill((u8*)t,0,T_ALL); put64(t+T_MARK,T_MARK_IS); put64(t+T_ON,1);} cable_out=cable_out_many=cable_in=cable_in_many=radio_out=0; m=0; count_last=0; }
static char full[32]; static char*name_for(){ if(!count_guest)return now_who; snprintf(full,32,"room %.18s",now_who); return full; }
// rows_right: is every row of this shelf exactly as in the second counter, and is none missing? (-1 = all shelves)
static int rows_right(int only,int tell){ int wrong=0,rows_=0,should=0; for(int q=0;q<m;q++){M[q].seen=0; if(only<0||M[q].shelf==only)should++;}
 for(u64 i=0;i<T_MOST;i++){ u64 r=rowof(i); u64 f=get64(r+TR_FLAGS); int s=shelf_of(i); if(!f||(only>=0&&s!=only))continue; rows_++; if(f&TF_OTHERS){wrong++; if(tell&&wrong<5)printf("     a row \"others\" that shouldn't be there\n"); continue;}
  row_t*x=model(s,(char*)r+TR_WHO,get64(r+TR_KIND),get64(r+TR_IP),get64(r+TR_PORT),0); if(!x||x->seen||x->out!=get64(r+TR_OUT)||x->in!=get64(r+TR_IN)||x->calls!=get64(r+TR_CALLS)){ wrong++; if(tell&&wrong<5)printf("     row %llu (%s, kind %llu, %llx/%llu): out %llu in %llu calls %llu, the second counter says %lld %lld %lld\n",i,(char*)r+TR_WHO,get64(r+TR_KIND),get64(r+TR_IP),get64(r+TR_PORT),get64(r+TR_OUT),get64(r+TR_IN),get64(r+TR_CALLS),x?x->out:-1,x?x->in:-1,x?x->calls:-1);} if(x)x->seen=1; }
 if(rows_!=should){wrong++; if(tell)printf("     %d rows, and the second counter has %d\n",rows_,should);} return !wrong&&should>0; }
// an answer about a name: as a name server writes it. cname: with another name in front. Returns how long it is
static u64 answer_to(u8*d,char*name,u64*ips,int many,int cname){ memset(d,0,12); be16(d,die(65536)); d[2]=0x81; d[3]=0x80; be16(d+4,1); be16(d+6,many+cname); u64 n=12; char*p=name; while(*p){ char*q=strchr(p,'.'); u64 l=q?q-p:strlen(p); d[n++]=l; memcpy(d+n,p,l); n+=l; p+=l+(q!=0); } d[n++]=0; be16(d+n,1); be16(d+n+2,1); n+=4;
 if(cname){ be16(d+n,0xc00c); be16(d+n+2,5); be16(d+n+4,1); be32(d+n+6,60); be16(d+n+10,6); d[n+12]=3; memcpy(d+n+13,"cdn",3); be16(d+n+16,0xc00c); n+=18; }
 for(int q=0;q<many;q++){ be16(d+n,0xc00c); be16(d+n+2,1); be16(d+n+4,1); be32(d+n+6,60); be16(d+n+10,4); be32(d+n+12,ips[q]); n+=16; } return n; }
static u64 names_=0x08080808; static u64 ask_name(char*name,u64*ips,int many,int cname){ u8 e[2000],d[1400]; u64 ours=50000+die(9000); u64 n=make(e,0,17,names_,53,ours,0,30); out_goes(e,n); u64 l=answer_to(d,name,ips,many,cname); n=make(e,1,17,names_,53,ours,0,l); memcpy(e+42,d,l); in_comes(e,n); return l; }
static u64 row_for(int shelf,u64 ip,u64 port){ for(u64 i=shelf_first(shelf)+1;i<shelf_end(shelf);i++){ u64 r=rowof(i); if(get64(r+TR_FLAGS)&&get64(r+TR_IP)==ip&&get64(r+TR_PORT)==port)return r; } return 0; }
static char said_[200000]; static u64 out_(A){ int n=strlen(said_); for(u8*t=(u8*)b;(t[0]||t[1])&&n<199990;t+=2)if(t[0]!=13)said_[n++]=t[0]; said_[n]=0; return 0; }

int main(int argc,char**v){ if(argc>1)dice^=strtoull(v[1],0,10)*0x9e3779b97f4a7c15ull; if(!dice)dice=1;
 static u64 T[64],B[64],R[64],C[64],MO[16],P[8]; for(int q=0;q<64;q++)B[q]=C[q]=R[q]=(u64)yes_; B[3]=(u64)hold;B[4]=(u64)letgo;B[8]=(u64)pool;B[9]=(u64)pfree;B[19]=(u64)who_has;C[1]=(u64)out_;C[9]=(u64)MO;T[8]=(u64)C;T[12]=(u64)B;T[11]=(u64)R; P[1]=(u64)phone;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;root_pc=1;columns=170;rows=all_rows=40; data=(u64)P; control=(u64)P; control_handle=(u64)P; data_handle=(u64)P; pipe_out=2; pipe_in=1; pipe_size=512;
 ears=(u64)calloc(1,EAR_FIRST+EAR_MOST*EAR_SIZE); air_on=1; u8 e[2000];
 puts("off, as it comes"); traffic_wish(0); u64 n=make(e,0,6,0x01020304,443,40001,2,0); out_goes(e,n); want_(!tab()&&!get64(ears+EAR_TRAFFIC),"nothing is counted, and no memory is taken"); traffic(); want_(strstr(said_,"it isn't counted")!=0,"the command says so"); said_[0]=0; traffic_wish(1); want_(tab()!=0,"switched on: there's a table"); fresh();
 for(int over=0;over<2;over++){ air=over; for(int k=0;k<8;k++)wf_address[k]=k; wf_block=(u64)calloc(1,4096); puts(over?"over the Wi-Fi":"over the phone"); fresh();
  // few places: every row must be exactly as the second counter says
  static struct{char*who;int guest;u64 kind,ip,port,ours;} L[70]; char*whos[]={"net","update","a task","ubuntu","xp"}; for(int q=0;q<70;q++){ int w=die(5); L[q].who=whos[w]; L[q].guest=w>2; L[q].kind=(u64[]){6,6,6,17,1}[die(5)]; L[q].ip=0x10000000+die(12)*0x01010101; L[q].port=L[q].kind==1?0:(u64[]){443,80,53,123,8080}[die(5)]; L[q].ours=L[q].kind==1?0:40000+q; for(int z=0;z<q;z++)if(L[z].kind==1&&L[q].kind==1&&L[z].ip==L[q].ip){L[q].kind=6;L[q].ours=40000+q;L[q].port=7;} }
  int same_=1; for(int z=0;z<12000;z++){ int q=die(70); u64 w=die(100); u64 fl=die(4)?16:2; u64 body=die(3)?die(1400):die(30); if(L[q].kind==17&&body>1400)body=1400;
   if(w<45){ as(L[q].who,L[q].guest); n=make(e,0,L[q].kind,L[q].ip,L[q].port,L[q].ours,fl,body); if(die(50)==0){ phone_says_no=chip_says_no=1; out_goes(e,n); phone_says_no=chip_says_no=0; continue; } out_goes(e,n); row_t*r=model(L[q].guest?1:0,name_for(),L[q].kind,L[q].ip,L[q].port,1); r->ours=L[q].ours; r->out+=n; if(L[q].kind==6&&fl==2)r->calls++; }
   else if(w<92){ // an answer. Whoever works just now needn't be the one who asked
    int y=die(5); as(whos[y],y>2); n=make(e,1,L[q].kind,L[q].ip,L[q].port,L[q].ours,16,body); if(L[q].kind==17&&L[q].port==53)e[44]=0; row_t*r=0; for(int x=0;x<m;x++)if(M[x].shelf<2&&M[x].kind==L[q].kind&&M[x].ip==L[q].ip&&M[x].port==L[q].port&&M[x].ours==L[q].ours)r=M+x; if(!r)continue;   // (nobody asked yet: tried below)
    same_&=in_comes(e,n); r->in+=n; }
   else { as("net",0); u64 at=die(6)*1000+5; n=make(e,1,6,0x50000000+die(5),33000+die(9),at,2,die(20)); same_&=in_comes(e,n); model(2,"",6,big32(e+26),at,1)->in+=n; } }
  want_(same_,"every packet arrives as it was"); want_(rows_right(-1,1),"12000 packets: each row is what the second counter says, and none is missing"); want_(sums_fit(),"all rows together are what the driver had, to the byte"); want_(get64(tab()+T_UNSENT)>30,"what the driver didn't take isn't counted, and it's said");
  // a script that says nothing
  fresh(); as("quiet",0); u64 before=get64(ears+EAR_COUNT); n=make(e,0,6,0x2d2d2d2d,4444,40500,2,0); for(int q=0;q<3;q++)out_goes(e,n); u64 r=row_for(0,0x2d2d2d2d,4444); want_(get64(ears+EAR_COUNT)==before&&r&&get64(r+TR_OUT)==n*3&&get64(r+TR_CALLS)==3&&!get64(r+TR_IN),"a script that tells the ears nothing, and gets no answer, is there: 3 calls");
  n=make(e,1,6,0x2d2d2d2d,4444,40500,20,0); in_comes(e,n); want_(get64(r+TR_FLAGS)&TF_REFUSED,"\"go away\" is seen");
  // names
  fresh(); u64 ips[3]={0x11111111,0x22222222,0x33333333}; as("net",0); ask_name("Example.com",ips,3,1); n=make(e,0,6,ips[1],443,40600,2,0); out_goes(e,n); r=row_for(0,ips[1],443); want_(r&&!strcmp((char*)r+TR_NAME,"example.com"),"the name of a place comes out of the answer, also behind another name"); as("ubuntu",1); out_goes(e,n); u64 r2=row_for(1,ips[1],443); want_(r2&&!*(char*)(r2+TR_NAME),"a name that Golem asked for isn't said of a room"); ask_name("lies.example.org",ips+1,1,0); want_(!strcmp((char*)r+TR_NAME,"example.com")&&!strcmp((char*)r2+TR_NAME,"lies.example.org"),"and a room can't rename a place for Golem"); ask_name("other.example.org",ips+1,1,0); want_(get64(r2+TR_FLAGS)&TF_NAMES,"two names for one address: that's said");
  char long_[300]=""; for(int q=0;q<20;q++)strcat(long_,"github.com."); strcat(long_,"evil.com"); u64 ip4=0x44444444; ask_name(long_,&ip4,1,0); n=make(e,0,6,ip4,443,40700,2,0); out_goes(e,n); r=row_for(1,ip4,443); want_(r&&strlen((char*)r+TR_NAME)==63&&!strcmp((char*)r+TR_NAME+55,"evil.com")&&*((char*)r+TR_NAME)=='.',"a very long name: its end stays, for that says whose it is"); char huge[1200]=""; for(int q=0;q<20;q++)strcat(huge,"fifty-letters-in-one-piece-of-a-name-and-some-more.");  strcat(huge,"com"); u64 ip6=0x66666666; ask_name(huge,&ip6,1,0); n=make(e,0,6,ip6,443,40702,2,0); out_goes(e,n); r=row_for(1,ip6,443); want_(r&&!*(char*)(r+TR_NAME),"a name of a thousand letters, longer than names may be: left alone"); u64 ip5=0x55555555; ask_name("a|b\\c/d\n\x1b\xff",&ip5,1,0); n=make(e,0,6,ip5,443,40701,2,0); out_goes(e,n); r=row_for(1,ip5,443); want_(r&&!strcmp((char*)r+TR_NAME,"a?b?c?d???"),"wild letters in a name can't do anything"); strcpy((char*)ears+EAR_GUEST,"a|b c\x1b"); out_goes(e,n); int ok_=0; for(u64 q=129;q<448;q++)if(!strcmp((char*)rowof(q),"room a?b?c?"))ok_=1; want_(ok_,"nor in the name of a room"); want_(sums_fit(),"the sums are right");
  // noise
  fresh(); as("update",0); u64 gold[20]; for(int q=0;q<20;q++){ n=make(e,0,6,0x60000000+q,443,41000+q,2,die(500)); out_goes(e,n); row_t*x=model(0,"update",6,0x60000000+q,443,1); x->out+=n; x->calls=1; } as("noisy",1); u64 big=0; n=make(e,0,6,0x77777777,443,42000,2,1000); out_goes(e,n); big+=n; n=make(e,1,6,0x77777777,443,42000,16,1400); for(int q=0;q<100;q++){in_comes(e,n); big+=n;}
  for(int q=0;q<4000;q++){ n=make(e,0,die(2)?6:17,0x80000000+q,1+die(60000),43000,2,die(200)); out_goes(e,n); if(!die(3)){ n=make(e,1,6,0x90000000+die(99999),5,die(60000),2,die(99)); in_comes(e,n);} }
  want_(rows_right(0,1),"a room that calls 4000 places can't push out or change one row of Golem's"); r=row_for(1,0x77777777,443); want_(r&&get64(r+TR_OUT)+get64(r+TR_IN)==big,"nor hide its own place that carried much"); want_(get64(rowof(128)+TR_FLAGS)==(TF_USED|TF_OTHERS)&&get64(rowof(128)+TR_CALLS)>1000,"the small ones are added up under \"others\""); want_(sums_fit(),"and not one byte is lost from the sum");
  as("net",0); said_[0]=0; traffic(); want_(strstr(said_,"agree, to the byte")&&strstr(said_,"others")&&strstr(said_,"room noisy"),"the command shows it, and says that it fits"); put64(rowof(5)+TR_OUT,get64(rowof(5)+TR_OUT)+1); said_[0]=0; traffic(); want_(strstr(said_,"DON'T AGREE")!=0,"one byte changed by hand: it says so"); said_[0]=0;
  record=calloc(1,RECORD_SIZE+8); traffic(); int leak=strstr(said_,"96.0.0")||strstr((char*)record,"96.0.0")||strstr((char*)record,"room noisy"); free(record); record=0; want_(!leak,"in a task's report only the sums stand"); said_[0]=0; }
 // wild packets, each in a piece of memory of exactly its own size
 puts("wild packets"); air=0; fresh(); u64 o=0,in=0; for(int z=0;z<40000;z++){ int way=die(2); u64 l=die(3)?14+die(90):die(1600); u8*w=malloc(l+!l); int how=die(6); if(how==0||l<60)for(u64 q=0;q<l;q++)w[q]=die(256); else { u8 d[700]; u64 ip=die(1ull<<32); u64 k=answer_to(d,(char*[]){"a.b","www.example.com","x"}[die(3)],&ip,1,die(2)); u64 full_=make(e,way,die(3)?17:die(256),names_,53,50001,die(256),k); memcpy(e+42,d,k); memset(w,0,l); memcpy(w,e,l<full_?l:full_); for(int q=die(6);q;q--)w[die(l)]=die(256); if(!die(3)&&l>50)w[42+die(l-42)]=0xff; }
  if(l>14&&die(2)){ be16(w+12,0x800); if(die(2))w[14]=0x40|die(16); if(l>23&&die(2))w[23]=die(2)?17:6; if(l>38&&die(2)){ be16(w+34,53); be16(w+36,50001);} }
  as(die(2)?"net":"wild",die(2)); count_packet(w,l,way); if(l>=14){ if(way)in+=l; else o+=l; } free(w); }
 u64 t=tab(); want_(get64(t+T_OUT)==o&&get64(t+T_IN)==in&&traffic_fits(t),"40000 of them, cut off and lying: nothing outside is read, and the sum is right"); int clean=1; for(u64 i=0;i<T_MOST;i++)for(u8*p=(u8*)rowof(i)+TR_NAME;*p;p++)if(*p<=' '||*p>126||p>=(u8*)rowof(i)+TR_IP)clean=0; want_(clean,"every name is clean and ends in time");
 want_(!held&&held_most==1,"the timers are always let go again"); traffic_wish(0); want_(!tab(),"switched off again: nothing is counted"); return bad; }
