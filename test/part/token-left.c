// token-left.c: what of the token, its password and the keys stays in Golem's memory? Golem's own scripts, a made-up token, and a stand-in for the internet. Built by token-left.sh.
// Golem works on a pile of its own here (a row of bytes), and every piece of memory it takes and gives back lies in one big box. So afterwards all of it can be looked through: its numbers, its pile, and what it gave back.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
typedef unsigned short u16;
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
static u8 given_[24<<20]; static u64 given_n; static u8 pile_[1<<20];
static u64 yes_(A){return 0;} static u64 pfree(A){return 0;}
static u64 pool(A){ b=(b+79)/16*16; if(given_n+b>sizeof given_)return 9; *(u64*)c=(u64)given_+given_n; given_n+=b; return 0; }     // (nothing is used twice, so nothing that was given back is hidden)
static u64 T[64],B[64],R[64],C[64],M[16];
static u64 wire_n,byes;
u64 tcp_write(u8*w,u64 n){ wire_n+=n; if(n==24)byes++; return 1; }
static int asked_,cut;                                     // cut: 1 = the connection breaks while GitHub answers
void tcp_close(){tcp_open=0;}
// SECRETS: remembered upside down, or this list itself would be found
enum { SECRETS=16 }; static u8 secret_[SECRETS][32]; static int secret_n[SECRETS],secrets; static char*secret_is[SECRETS];
static void keep_(char*is,u8*p,int n){ for(int q=0;q<secrets;q++)if(secret_is[q]==is){for(int z=0;z<n;z++)secret_[q][z]=~p[z];return;} for(int q=0;q<n;q++)secret_[secrets][q]=~p[q]; secret_n[secrets]=n; secret_is[secrets++]=is; }
static u64 seed_=77; static void dice_(u8*p,int n){ while(n--){ seed_=seed_*0x5851f42d4c957f2d+1; *p++=seed_>>33; } }
// the keys are really made here, with Golem's own steps, one below the other on the pile as in tls_talk
u64 tls_open(u8*name){ u8 mine[32],half[32],shared[32],zero[32],hand[32],master[32],print[32],t[32];
 dice_(mine,32); dice_(half,32); half[31]&=127; x25519(shared,mine,half); memset(zero,0,32); dice_(print,32); hmac(hand,zero,shared,32); hmac(master,hand,zero,32);
 label(t,32,master,(u8*)"c ap traffic",print,32); keys_from(t,key_out,once_out); label(secret_in,32,master,(u8*)"s ap traffic",print,32); keys_from(secret_in,key_in,once_in);
 keep_("my half-key",mine,32); keep_("the shared key",shared,32); keep_("the hand key",hand,32); keep_("the master key",master,32); keep_("the secret out",t,32); keep_("the secret in",secret_in,32); keep_("the key out",key_out,32); keep_("the key in",key_in,32); keep_("the number out",once_out,12);
 count_out=0; count_in=0; tcp_open=1; sealed=1; asked_=0; return 1; }
u64 tls_read(){ if(asked_++||cut){trouble=(u8*)"the connection stopped";return 0;} strcpy((char*)piece,"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}"); piece_size=strlen((char*)piece); return 1; }
static char TOK[101]; static char pw[40]; static u64 went;
static u8 locked_[1064]; static u64 locked_n;
// WHAT IS LOOKED FOR: each eight bytes of something secret, as they are, or mixed as the fingerprints do it with their keys (36 and 5c). Kept upside down too. want_first: could a row that begins with these two bytes be one of them? (So one way through the memory is enough.)
static struct { u64 w; int who; } want_[4000]; static int wants; static u8 want_first[65536]; static int hits_[SECRETS+2];
static void want(u8*not_p,int n,int who){ static u8 mix[3]={0,0x36,0x5c}; for(int m=0;m<3;m++)for(int q=0;q+8<=n;q+=4){ u64 w=0; for(int z=0;z<8;z++)w|=(u64)(u8)(not_p[q+z]^mix[m])<<z*8; want_[wants].w=w; want_[wants++].who=who; want_first[(u16)~w]=1; } }
static void seen_(u8*p,u8*to){ for(;p+8<=to;p++)if(want_first[*(u16*)p]){ u64 w=~*(u64*)p; for(int q=0;q<wants;q++)if(want_[q].w==w){hits_[want_[q].who]++;break;} } }
static int looked_(char*when,int loud){ int all=0; static u8 not_tok[101],not_pw[40]; int l=strlen(TOK)-11; for(int q=0;q<l;q++)not_tok[q]=~TOK[11+q]; int k=strlen(pw); for(int q=0;q<k;q++)not_pw[q]=~pw[q];
 memset(TOK,0,101); memset(pw,0,40);                       // (our own two aren't Golem's)
 wants=0; memset(want_first,0,65536); memset(hits_,0,sizeof hits_); want(not_tok,l,0); want(not_pw,k,1); for(int q=0;q<secrets;q++)want(secret_[q],secret_n[q],q+2);
 seen_((u8*)__data_start,(u8*)_end);                       // (the pile, and the box with everything it took, lie in there too)
 for(int q=0;q<secrets+2;q++){ if(hits_[q]&&loud)printf("  %s: %s lies there, %d pieces\n",when,q==0?"THE TOKEN":q==1?"THE PASSWORD":secret_is[q-2],hits_[q]); all+=hits_[q]; }
 // and can the last question be opened again? With what lies in Golem's own boxes
 int back=0; for(u64 c=0;c<3&&!back;c++){ static u8 once[12],t[17000]; once_for(once,once_out,c); memcpy(t,going+5,2000); scramble(t,2000,key_out,once); for(int q=0;q+30<2000;q++)if(!memcmp(t+q,"Bearer ",7))back=1; memset(t,0,sizeof t); }
 if(back&&loud)printf("  %s: the last question to GitHub can be opened again, WITH THE TOKEN\n",when);
 strcpy(TOK,"github_pat_"); for(int q=0;q<l;q++)TOK[11+q]=~not_tok[q]; for(int q=0;q<k;q++)pw[q]=~not_pw[q]; return all+back; }
static ucontext_t here_,there_; static void (*does_)(void); static void on_pile(void){ does_(); }
static void go_(void (*f)(void)){ does_=f; getcontext(&there_); there_.uc_stack.ss_sp=pile_; there_.uc_stack.ss_size=sizeof pile_; there_.uc_link=&here_; makecontext(&there_,on_pile,0); swapcontext(&here_,&there_); }
static void f_make(void){ u8 w[32]; copy(locked_,lock_mark(),8); put64((u64)locked_+8,2000); dice_(locked_+16,32); lock_key(w,(u8*)pw,locked_+16,2000); copy(locked_+64,(u8*)TOK,strlen(TOK)); scramble(locked_+64,strlen(TOK),w,locked_+16); seal(locked_+48,w,locked_+16,lock_mark(),locked_+64,strlen(TOK)); locked_n=64+strlen(TOK); keep_("the password's key",w,32); }
static void f_open(void){ u8 word[128]; memset(word,0,128); strcpy((char*)word,pw); went=unlock(token,locked_,locked_n,word); fill(word,0,128); }
static void f_ask(void){ went=github_once((u8*)"GET",golem_repo(),(u8*)"golem.c?ref=ready",(u8*)".raw",0,0); }
static void f_room(void){ token_room(); }
static void f_forget(void){ token_forget(); }
static void f_leave(void){ volatile u8 w[600]; for(int q=0;q<32;q++)w[300+q]=~secret_[6][q]; }                                // (only the key out, left on the pile)
static void clean_(void){ memset(pile_,0,sizeof pile_); memset(given_,0,given_n); }
int main(int n,char**v){ for(int q=0;q<64;q++)B[q]=C[q]=R[q]=(u64)yes_; B[8]=(u64)pool;B[9]=(u64)pfree;C[9]=(u64)M; T[8]=(u64)C;T[12]=(u64)B;T[11]=(u64)R;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;root_pc=1; strcpy(pw,v[1]); strcpy(TOK,"github_pat_"); dice_((u8*)TOK+11,89); for(int q=11;q<100;q++)TOK[q]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_0"[TOK[q]&63]; TOK[100]=0; int bad=0;
 go_(f_make); clean_(); go_(f_open); printf("the password opens it: %llu letters\n",went); if(went!=100)return 9;
 { static u8 is[101]; memcpy(is,token,100); int good=!strcmp((char*)is,TOK); memset(is,0,101); memset(token,0,1000); int c=looked_("after the password",1); bad+=c; strcpy((char*)token,TOK); if(!good)return 9; }
 int c=looked_("while it's open",0); printf("the finder sees the open token: %s\n",c>20?"yes":"NO, SO THIS TEST IS WORTH NOTHING"); if(c<=20)return 9;
 for(cut=0;cut<2;cut++){ go_(f_ask); printf("asked GitHub: %llu (%s), on the wire %llu bytes, goodbye %llu times\n",went,cut?"and the connection broke":"answered",wire_n,byes); if(went!=!cut||byes!=cut+1)return 9;
  memset(token,0,1000); bad+=looked_(cut?"after a broken connection":"after the connection",1); strcpy((char*)token,TOK); }
 cut=0; go_(f_ask); f_room(); bad+=looked_("when a room opens",1); if(root_pc&&!token_shut)return 9; go_(f_open); // (opened by hand once more, for the next one)
 root_pc=0; token_shut=0; go_(f_ask); go_(f_forget); bad+=looked_("without a pendrive of its own, when Mantle opens",1); root_pc=1;
 clean_(); go_(f_leave); c=looked_("",0); printf("a key left there on purpose is found: %s\n",c?"yes":"NO, SO THIS TEST IS WORTH NOTHING"); if(!c)return 9;
 return bad!=0; }
