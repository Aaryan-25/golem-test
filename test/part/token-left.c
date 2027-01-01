// token-left.c: what of the token and its password stays in Golem's memory after token_room? Golem's own scripts, a made-up token, and a stand-in for the internet. Built by token-left.sh.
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
extern char __data_start[], _end[];
typedef u64 F(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
#define A u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j
static u64 yes_(A){return 0;} static u64 pool(A){*(u64*)c=(u64)calloc(1,b+64);return 0;} static u64 pfree(A){return 0;}
static u64 T[64],B[64],R[64],C[64],M[16];
static u8 wire[65536]; static u64 wire_n;
u64 tcp_write(u8*w,u64 n){ if(wire_n+n<sizeof wire){memcpy(wire+wire_n,w,n);wire_n+=n;} return 1; }
static int asked_;
void tcp_close(){tcp_open=0;}
u64 tls_open(u8*n){ tcp_open=1; for(int q=0;q<32;q++)key_out[q]=rand(); for(int q=0;q<12;q++)once_out[q]=rand(); count_out=0; sealed=1; asked_=0; return 1; }
u64 tls_read(){ if(asked_++)return 0; strcpy((char*)piece,"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}"); piece_size=strlen((char*)piece); return 1; }
static char TOK[]="github_pat_TESTtestTESTtest0123456789abcdefghijABCDEFGHIJ0123456789abcdefghijABCDEFGHIJ0123456789abc";
static int find_(char*from,char*to,char*w,int n,char*skip){ int c=0; for(char*q=from;q+n<to;q++)if(!memcmp(q,w,n)&&!(q>=skip&&q<skip+200))c++; return c; }
static u8 locked_[1064]; static u64 locked_n;
__attribute__((noinline)) static void make_(char*pw){ u8 w[32]; memset(w,0,32); copy(locked_,lock_mark(),8); put64((u64)locked_+8,2000); for(int q=0;q<32;q++)locked_[16+q]=rand(); lock_key(w,(u8*)pw,locked_+16,2000); copy(locked_+64,(u8*)TOK,strlen(TOK)); scramble(locked_+64,strlen(TOK),w,locked_+16); seal(locked_+48,w,locked_+16,lock_mark(),locked_+64,strlen(TOK)); locked_n=64+strlen(TOK); }
__attribute__((noinline)) static u64 open_like_golem(char*pw){ u8 word[128]; memset(word,0,128); strcpy((char*)word,pw); u64 g=unlock(token,locked_,locked_n,word); fill(word,0,128); return g; }
__attribute__((noinline)) static void clean_stack(void){ volatile char x[200000]; for(int q=0;q<200000;q++)x[q]=0; }
__attribute__((noinline)) static void look_stack(char*pw){ volatile char here; char*top=(char*)&here; static char copy_[150000]; for(int q=0;q<150000;q++)copy_[149999-q]=((volatile char*)top)[-q-200]; 
 char big[64]; int l=strlen(pw); int p1=find_(copy_,copy_+150000,pw,l,0),p2=find_(copy_,copy_+150000,TOK+11,16,0); printf("on the stack below: the password %d times, the token %d times\n",p1,p2); memset(copy_,0,sizeof copy_); }
__attribute__((noinline)) static void leave_(char*pw){ volatile char w[600]; for(int q=0;pw[q];q++)w[300+q]=pw[q]; }
int main(int n,char**v){ for(int q=0;q<64;q++)B[q]=(u64)yes_; B[8]=(u64)pool;B[9]=(u64)pfree; for(int q=0;q<9;q++)C[q]=(u64)yes_;C[9]=(u64)M; T[8]=(u64)C;T[12]=(u64)B;T[11]=(u64)R; for(int q=0;q<64;q++)R[q]=(u64)yes_;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;root_pc=1; char pw[40]; strcpy(pw,v[1]); srand(3);
 make_(pw); clean_stack(); u64 g=open_like_golem(pw); printf("opened: %llu letters\n",g); look_stack(pw);
 clean_stack(); u64 r=github_once((u8*)"GET",golem_repo(),(u8*)"golem.c?ref=ready",(u8*)".raw",0,0); printf("asked GitHub: %llu, status %llu, on the wire %llu bytes\n",r,status,wire_n); look_stack(pw);
 printf("before the room: the token lies open in %d places of Golem's own memory\n",find_(__data_start,_end,TOK+11,24,TOK));
 token_room();
 printf("after token_room: open in %d places\n",find_(__data_start,_end,TOK+11,24,TOK));
 int back=0; for(u64 c=0;c<count_out&&!back;c++){ u8 once[12],t[17000]; once_for(once,once_out,c); memcpy(t,going+5,2000); scramble(t,2000,key_out,once); for(int q=0;q+30<2000;q++)if(!memcmp(t+q,"Bearer ",7)){ if(!memcmp(t+q+7,TOK,strlen(TOK)))back=1; } }
 printf("with the sealed message and its key, both still there: the token comes back: %s\n",back?"YES, whole":"no");
 token_shut=1; u64 o=token_open(); printf("with the room's door shut, opening it is refused: %d\n",!o); printf("goodbye was said: %d\n",wire[wire_n-24]==23);
 // does the finder on the stack find anything at all? The same without wiping
 printf("and the finder itself, with a password left there on purpose (1 is right): "); clean_stack(); leave_(pw); look_stack(pw); return back; }
