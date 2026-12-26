// native-get.c: "mantle get" (carapace/github/get.c) on the building computer itself, with memory guards on, against a GitHub that sends anything: lists with rubbish, numbers at the edges, pieces too long, too short, or damaged, and a
// pendrive that refuses now and then. Good is: it always comes to an end, nothing goes outside its memory, and a disk only ever gets its name if every byte is right. native-get.sh starts it.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#define log g_log
#define yes g_yes
#include "golem_all.c"
#include "pen.c"
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16]; static u8 img[7*1048576]; static u64 img_size,mood; static u8 list_[70000]; static u64 list_n,made_;
static u64 r_(u64 n){return ((u64)rand()<<31^rand())%n;}
static void write_list(void){u8 h[32];u64 n=(img_size+GET_PIECE-1)/GET_PIECE;char*t=(char*)list_;t+=sprintf(t,"x.img\n%llu\n%llu\n",img_size,n);for(u64 i=0;i<n;i++){u64 k=img_size-i*GET_PIECE;if(k>GET_PIECE)k=GET_PIECE;sha256(h,img+i*GET_PIECE,k);for(int j=0;j<32;j++)t+=sprintf(t,"%02x",h[j]);u64 z=1;for(u64 j=0;j<k&&z;j++)z=!img[i*GET_PIECE+j];t+=sprintf(t,z?" zeros\n":"\n");}
 list_n=t-(char*)list_; if(mood&1)for(u64 q=1+r_(4);q;q--){u64 w=r_(6),at=r_(3)?r_(list_n<16?list_n:16):r_(list_n);if(w<3)list_[at]=(u8)r_(256);if(w==3)list_n=at+1;if(w==4&&list_n>30){char*bad[]={"99999999999999999999","0","4294967295","18446744073709551616","-1","4293918720"};char*b=bad[r_(6)];memcpy(list_+6,b,strlen(b));}if(w==5&&list_n>8){char*bad[]={"../../token.txt\n","..\n","a\\b\n",".x\n","NAME-THAT-IS-LONGER-THAN-FORTY-LETTERS-SURELY\n","token.txt\n"};char*b=bad[r_(6)];memmove(list_+strlen(b),list_+6,list_n-6);memcpy(list_,b,strlen(b));list_n+=strlen(b)-6;}}}
u64 github(u8*way,u8*repo,u8*path,u8*kind,u8*send,u64 n){if(!answer)answer=take(ANSWER_ROOM+8);if(mood&2&&r_(4)==0)return 0;
 if(ends_with_((char*)path,"list.txt?ref=disks")){memcpy(answer,list_,list_n);answer_size=list_n;}else{u64 i=0;char*q=strrchr((char*)path,'/');i=q?strtoull(q+1,0,10):0;u64 k=0;if(i*GET_PIECE<img_size){k=img_size-i*GET_PIECE;if(k>GET_PIECE)k=GET_PIECE;memcpy(answer,img+i*GET_PIECE,k);}answer_size=k;if(mood&4&&r_(3)==0){u64 w=r_(3);if(w==0&&k)answer[r_(k)]^=1<<r_(8);if(w==1)answer_size=r_(ANSWER_ROOM);if(w==2)answer_size=k+1;}}
 answer[answer_size]=0;return 1;}
int main(int n,char**v){for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)no_;B[19]=(u64)no_;C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;RT[8]=(u64)volume_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;loud=n>3;u64 good_=0,no=0;
 for(u64 r=0;r<(u64)atoi(v[2]);r++){srand(atoi(v[1])+r);for(int i=0;i<64;i++)F_[i].there=0;img_size=1+r_(3)*GET_PIECE+(r_(3)?r_(1000000):0);if(img_size>sizeof img)img_size=sizeof img;memset(img,0,sizeof img);if(r_(3))for(u64 i=0;i<img_size;i+=97)img[i]=(u8)rand();mood=r_(8);write_list();
  for(int t=0;t<4;t++){bad_pen=r_(3)?0:3+r_(60);free_mb=r_(8)?100:r_(12);if(t==3){bad_pen=0;free_mb=100;mood=0;write_list();}disk_get((u8*)"x");}
  for(int i=0;i<64;i++)if(F_[i].there){char*m=F_[i].n;int l=strlen(m);if(strncmp(m,"mantle\\disks\\",13)||strchr(m+13,'\\')){printf("A FILE SOMEWHERE ELSE: %s\n",m);return 1;}if(l>5&&!strcmp(m+l-5,".part")){no++;continue;}if(F_[i].size!=img_size||memcmp(F_[i].p,img,img_size)){printf("A WRONG DISK HAS A NAME: %s, round %llu\n",m,r);return 1;}good_++;}
  if(!F_[0].there&&!F_[1].there)no++;}
 printf("NATIVE 1: mantle get, whole %llu, left as .part or nothing %llu\n",good_,no);return 0;}
