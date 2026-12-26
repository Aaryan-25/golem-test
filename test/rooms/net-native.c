// net-native.c: the card and the door on the build computer itself, with gcc's memory guards on: every step outside a piece of memory stops it. Nothing here is part of Mantle.
//   python3 builder/pack.py . mantle.c /tmp/m_all.c /tmp/m_tree
//   gcc -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift -fno-sanitize-recover=undefined -DMANTLE='"/tmp/m_all.c"' test/rooms/net-native.c -o /tmp/native
//   ASAN_OPTIONS=detect_leaks=0 /tmp/native 1 500000 6        (first seed, how many steps, how many seeds)
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define open g_open
#define close g_close
#define read g_read
#define write g_write
#define rename g_rename
#define pause g_pause
#define alarm g_alarm
#define time g_time
#include MANTLE
typedef u64 F(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
#define A u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j
static u64 yes_(A){return 0;}
static u64 out_(A){for(u8*t=(u8*)b;t[0]||t[1];t+=2)if(t[0]!=13)putchar(t[0]);return 0;}
static u64 pages(A){*(u64*)d=(u64)aligned_alloc(4096,c*4096);return 0;}
static u64 pfree(A){free((void*)a);return 0;}
static u64 pool(A){*(u64*)c=(u64)malloc(b);return 0;}
static u64 stall_(A){struct timespec{long s,n;};extern int usleep(unsigned);usleep(a);return 0;}
static u64 no_(A){return 1;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16];
int main(int n,char**v){
 for(int i=0;i<64;i++)B[i]=(u64)yes_; B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)yes_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)no_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;
 orders=(u64)mmap(0,4096,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); memcpy((void*)(orders+DO_TICKS),o_ticks,10);
 u64 s=atoi(v[1]),m=atoi(v[2]),ok=1; for(int k=0;k<atoi(v[3]);k++) ok&=net_attack(s+k,m);
 printf("NATIVE %llu\n",ok); return !ok; }
