// doors.c: K3, K5 and K6 of notes/AUDIT-1JAN.md, with Golem's own scripts and made-up tokens. Built by doors.sh.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#define signal g_signal
#define abs g_abs
#include GOLEM_ALL
typedef u64 F(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
#define A u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j
static u64 yes_(A){return 0;} static u64 pool(A){*(u64*)c=(u64)calloc(1,b+64);return 0;} static u64 pfree(A){free((void*)a);return 0;}
static char said_[20000]; static u64 out_(A){ int n=strlen(said_); for(u8*t=(u8*)b;(t[0]||t[1])&&n<19990;t+=2)if(t[0]!=13)said_[n++]=t[0]; said_[n]=0; return 0; }
static char*keys_=""; static int typed_; u64 key_within(u64 ms){ if(!*keys_)return 0; typed_++; return *keys_++; }
static struct {char*name;u8*p;u64 n;} disk_[4]; static int find_(u8*n){ for(int q=0;q<4;q++)if(disk_[q].name&&!strcmp(disk_[q].name,(char*)n))return q; return -1; }
static void put_(char*n,void*p,u64 l){ int q=find_((u8*)n); if(q<0)for(q=0;disk_[q].name;q++); disk_[q].name=n; disk_[q].p=memcpy(malloc(l+1),p,l); disk_[q].n=l; }
u8*read_file(u8*n){ int q=find_(n); if(q<0)return 0; u8*t=take(disk_[q].n); memcpy(t,disk_[q].p,disk_[q].n); file_size=disk_[q].n; return t; }
u64 exists(u8*n){ return find_(n)>=0; } u64 delete(u8*n){ int q=find_(n); if(q>=0)disk_[q].name=0; return q>=0; }
u64 write_file(u8*n,u8*p,u64 l){ put_(strdup((char*)n),p,l); return 1; } u64 stick_locked(){return 0;}
static int net_,asks_; static u8*lin; static u64 lin_n;
u64 go_online(u64 l){ return online=net_; } u64 github(u8*w,u8*r,u8*p,u8*k,u8*s,u64 n){ asks_++; if(!net_)return 0; answer=lin; answer_size=lin_n; return 1; }
static int asked_y,says_yes; u64 page_yes(){ asked_y++; return says_yes; }
static u64 T[64],B[64],R[64],C[64],M[16]; static int bad; static void want_(int is,char*what){ printf("  %s %s\n",is?"ok  ":"NO  ",what); if(!is){bad=1; printf("       it said: %.600s\n",said_);} said_[0]=0; }
static int has(char*t){return strstr(said_,t)!=0;}
#define NEW "github_pat_MADEUPmadeupMADEUP0123456789\r"
int main(int n,char**v){ for(int q=0;q<64;q++)B[q]=C[q]=R[q]=(u64)yes_; B[8]=(u64)pool;B[9]=(u64)pfree;C[1]=(u64)out_;C[9]=(u64)M; T[8]=(u64)C;T[12]=(u64)B;T[11]=(u64)R;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;root_pc=1;columns=170;rows=all_rows=40; 
 puts("K3: a new token after a room"); token_room(); keys_=NEW; typed_=0; token_command((u8*)"new"); want_(!token[0]&&!typed_&&has("because a room was open"),"it isn't taken, and not one letter is asked for"); token_command((u8*)"password"); want_(!token[0]&&has("because a room was open"),"nor with: token password");
 token_shut=0; keys_=NEW "\x1b"; token_command((u8*)"new"); want_(!strcmp((char*)token,"github_pat_MADEUPmadeupMADEUP0123456789"),"and without a room it is"); memset(token,0,1000);
 puts("K6: the locked token"); u8 f[200]; u64 l=164; char*name=(char*)token_file(); char*word="three plain words"; u8 key_[32]; char*tok="github_pat_MADEUPmadeupMADEUP0123456789_________________________________________________________________";
 memcpy(f,lock_mark(),8); put64((u64)f+8,2000); for(int q=16;q<48;q++)f[q]=q*7; lock_key(key_,(u8*)word,f+16,2000); memcpy(f+64,tok,100); scramble(f+64,100,key_,f+16); seal(f+48,key_,f+16,lock_mark(),f+64,100);
 put_(name,f,l); keys_="three plain words\r"; want_(token_open()&&!strncmp((char*)token,tok,100),"whole: the password opens it"); memset(token,0,1000);
 struct {char*is;u64 long_;int at;u8 xor_;} d[]={{"cut off after 20 bytes",20,0,0},{"empty",0,0,0},{"its first letters are wrong",l,3,32},{"only zeros where the rounds stand",l,-1,0},{"too long",5000,0,0}};
 for(int q=0;q<5;q++){ static u8 g[6000]; memset(g,0,6000); memcpy(g,f,l); if(d[q].at>0)g[d[q].at]^=d[q].xor_; if(d[q].at<0)memset(g+8,0,8); put_(name,g,d[q].long_); u64 went=0;
  keys_="\x1b"; went=token_open(); want_(!went&&!token[0]&&has("damaged")&&!has("That wasn't it")&&!has("Password for GitHub")&&has("Your GitHub token"),d[q].is); int z=find_((u8*)name); want_(z>=0&&disk_[z].n==d[q].long_&&!memcmp(disk_[z].p,g,disk_[z].n),"   and with Esc the file stays as it was"); }
 f[100]^=1; put_(name,f,l); keys_="three plain words\rthree plain words\rthree plain words\rthree plain words\rthree plain words\r"; want_(!token_open()&&has("If you're sure of the password, the file is damaged"),"one letter changed further in: after five times it says so"); f[100]^=1; put_(name,f,l); keys_="wrong one\r\x1b"; want_(!token_open()&&has("That wasn't it")&&!has("damaged"),"a wrong password, once: only that");
 puts("K5: the Linux for the rooms"); FILE*h=fopen(v[1],"rb"); lin=malloc(4<<20); lin_n=fread(lin,1,4<<20,h); fclose(h); char*L="mantle\\linux.bin"; token_shut=0;
 #define AGAIN(net,y) linux_seen=0;memset(linux_yes,0,32);net_=net;online=0;asks_=0;asked_y=0;says_yes=y;said_[0]=0;
 put_(L,lin,lin_n); AGAIN(0,0); want_(linux_here()&&!asked_y&&!asks_,"the right one, without internet: no question");
 // another one with the same size
 u8*evil=malloc(lin_n); memcpy(evil,lin,lin_n); memcpy(evil+0x10000,"SOMEBODY ELSE WAS HERE",22);
 put_(L,evil,lin_n); AGAIN(0,0); want_(!linux_here()&&asked_y==1&&has("isn't the Linux that this Golem knows")&&has("somebody else"),"another one, without internet: it asks, and a no is a no");
 AGAIN(0,1); want_(linux_here()&&asked_y==1,"a yes is a yes"); want_(linux_here()&&asked_y==1,"and isn't asked for again until the PC is off"); evil[0x10000]^=1; put_(L,evil,lin_n); want_(linux_here()&&asked_y==2,"but for another file again");
 AGAIN(0,1); record=take(RECORD_SIZE+8); u64 r=linux_here(); free(record); record=0; want_(!r&&!asked_y,"in a task nobody can say yes: it isn't used");
 AGAIN(1,0); want_(linux_here()&&!asked_y&&asks_==1&&disk_[find_((u8*)L)].p[0x10000]==lin[0x10000],"with internet the right one comes, without a question");
 delete((u8*)L); AGAIN(0,1); want_(!linux_here()&&!asked_y&&has("no Linux yet"),"none at all: it says so");
 put_(L,evil,lin_n); put_("mantle\\rooms\\box.txt","disk linux\n",11); want_(room_has_linux((u8*)"start box")&&room_has_linux((u8*)"room go box")&&room_has_linux((u8*)"room go save box")&&!room_has_linux((u8*)"room go other"),"a room that starts from it is known, also by: room go"); delete((u8*)L); want_(!room_has_linux((u8*)"room go box"),"and goes on without it");
 return bad; }
