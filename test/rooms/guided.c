// guided.c: native.c again, but the dice are thrown by a program that learns (libFuzzer, part of clang). It sees which lines of Mantle a try reached, keeps each try that reached something new, and changes those a little for the next tries. So it finds its way, step by step, behind doors that blind dice hardly ever open. guided.sh builds it, and says how to start it.
// A TRY is a row of bytes. Each byte takes the place of a throw. When the row is used up the room ends (a row of odd length), or the old dice go on for about 1000 more stops (even). Each try begins with exactly the same Mantle: all its numbers and all its memory are put back. So the same row must do the same twice; that's looked at too (CHECK).
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <link.h>
#include <sanitizer/asan_interface.h>
typedef unsigned long long u64; typedef unsigned char u8;
#define PLAIN_C __attribute__((no_sanitize("address","undefined","coverage"),optnone))
// THE ROW
static const u8*row; static u64 row_left,plain,rand_,g_rounds,stops,sum,check_fill; static u64 seen_[64],seen_many,fetching;
static u64 row_n,says; static u64 row_take(u64 n){u64 v=0;for(u64 i=0;i<n;i++)if(row_left){v=v<<8|*row++;row_left--;}return v;}
static int g_rand(void){rand_=rand_*6364136223846793005+1442695040888963407;return rand_>>33;}
static void g_srand(u64 a){rand_=a;}
// MEMORY: everything that is taken gets noted. What was there before the first try is put back after each one, the rest is thrown away.
static struct {u8*p;u64 n;u8*was;u64 gone;} held[4096]; static u64 held_many,held_first,taken_now;
static void*g_keep(void*p,u64 n){if(!p)return p;if(held_many==4096){fprintf(stderr,"GUIDED: too many pieces of memory\n");abort();}held[held_many].p=p;held[held_many].n=n;held[held_many].was=0;held[held_many++].gone=0;if(check_fill)memset(p,check_fill,n);return p;}
static void*g_malloc(u64 n){return g_keep(malloc(n),n);} 
// (big pieces aren't given back to the PC, only locked, and used again: that's much faster. Not when a try is done the second time: then everything must lie somewhere else, or a place that leaks out would be the same one again)
static struct {u8*p;u64 n;} spare[256]; static u64 spare_many,elsewhere;
static void g_away(u8*p,u64 n){if(!elsewhere&&n>=65536&&!((u64)p&4095)&&spare_many<256){__asan_poison_memory_region(p,n);spare[spare_many].p=p;spare[spare_many++].n=n;}else free(p);}
static void*g_aligned(u64 a,u64 n){if(!elsewhere)for(u64 i=spare_many;i--;)if(spare[i].n==n){u8*p=spare[i].p;spare[i]=spare[--spare_many];__asan_unpoison_memory_region(p,n);return g_keep(p,n);}return g_keep(aligned_alloc(a,n),n);}
static void g_free(void*p){if(!p)return;for(u64 i=held_many;i--;)if(held[i].p==p&&!held[i].gone){if(held[i].was){held[i].gone=1;__asan_poison_memory_region(p,held[i].n);}else{g_away(p,held[i].n);held[i]=held[--held_many];}return;}fprintf(stderr,"GUIDED: given back, but never taken\n");abort();}
static void*g_realloc(void*p,u64 n){u64 i=0;if(p){while(held[i].p!=p||held[i].gone)i++;if(held[i].n>=n)return p;}u8*q=g_malloc(n*2);if(p){memcpy(q,p,held[i].n);g_free(p);}return q;}      // (only the pendrive's files grow)
#define malloc g_malloc
#define aligned_alloc g_aligned
#define free g_free
#define realloc g_realloc
#define rand g_rand
#define srand g_srand
#define printf(...) fprintf(stderr,__VA_ARGS__)
#define main native_main
static u64 bad_said; static void bad_heard(const u8*t){if(strstr((char*)t,"touched"))bad_said=1;}      // (Mantle's own attacks say it like this)
// THE WORDS of native.c
static u64 guided_go(void);
#define GO guided_go
#define ROUNDS (fetching=0,row_left?200:(row_n&1?0:g_rounds++<40)?200:0)
#define BOX (roll(8)==1)
#define PLAIN(x) (plain++,x,plain--)
#define NOISE_ON plain++;
#define NOISE_OFF plain--;
#define S_WIDE 640
#define S_HIGH 400
// (all of Mantle's own numbers, and the pretend firmware's, lie together under these two names, to be put back at once)
#pragma clang section bss=".gbss" data=".gdata"
#include "native.c"
#pragma clang section bss="" data=""
#undef malloc
#undef free
u64 roll(u64 n){if(plain||!row_left)return dice_roll(n);return row_take(n<=256?1:n<=65536?2:4)%n;}
// WHAT MANTLE FETCHES from the room's memory: the first time after each stop, the next bytes of the row are put there just before (every second time). As if the room had written them. Never twice between two stops: a room with one processor couldn't do that either.
u64 ram(u64 p)
{
    u64 at=ram_there(p); if(!fetching||!row_left||p>=room_size)return at;
    for(u64 i=0;i<seen_many;i++)if(seen_[i]==p>>3)return at; if(seen_many==64)return at; seen_[seen_many++]=p>>3;
    if(row_take(1)&1){u64 n=8-(p&7);if(n>ram_run(p))n=ram_run(p);for(u64 i=0;i<n;i++)((u8*)at)[i]=row_take(1);} return at;
}
// THE ROOM STOPS. Half of the time as native.c does it; otherwise it goes straight to a door, with few bytes, so that a row can hold a long talk with a chip.
static u64 guided_go(void)
{
    static const unsigned short doors[]={0x20,0x21,0xa0,0xa1,0x40,0x41,0x42,0x43,0x60,0x61,0x64,0x70,0x71,0x92,0x1ce,0x1cf,0x1f0,0x1f1,0x1f2,0x1f3,0x1f4,0x1f5,0x1f6,0x1f7,0x3f6,0x170,0x171,0x172,0x173,0x174,0x175,0x176,0x177,0x376,0x300,0x304,0x307,0x310,0x31f,0x3b4,0x3b5,0x3c0,0x3c1,0x3c2,0x3c4,0x3c5,0x3c7,0x3c8,0x3c9,0x3cc,0x3ce,0x3cf,0x3d4,0x3d5,0x3da,0x3f8,0x3f9,0x3fd,0x4d0,0x510,0x511,0xcf8,0xcfc,0xcfd,0xcfe,0xcff,0xc000,0xc002,0xc004,0xc008,0xc00a,0xc00c,0xb000,0xb004,0xb008};
    for(int i=0;i<16;i++)if(i!=4)sum=(sum^get64(boxes+i*8))*0x9e3779b97f4a7c15; sum=(sum^clock_^stops++)*0x9e3779b97f4a7c15; seen_many=0; if(says){fprintf(stderr,"%llu %llx clock %llu boxes",stops,sum,clock_);for(int i=0;i<16;i++)fprintf(stderr," %llx",get64(boxes+i*8));fprintf(stderr,"\n");}
    u64 k=row_left?row_take(1):0; if(k<96){
        // (a reason that Mantle doesn't know makes the room start anew. Mostly that's left out: or no talk with a chip would ever get far)
        u64 r=go_(),w=nb[WHY];fetching=1;if(w>55||!(0xd10821d00414b3>>w&1))if(dice_roll(32)){nb[WHY]=1;nb[WHY_MORE]=0;}return r;
    }
    goes++; nb[HALF_TOLD]=0;nb[ORDER_LENGTH]=2;nb[WHY]=30;kinds_[30]++;fetching=1; if(k>=240){clock_+=(u64)1<<(10+(k&15)*2);}
    if(k<130)                                              // a place where a chip answers: read there, or write there, with an order that Mantle knows
    {
        static const u8 q[][4]={{0x8b,0x07},{0x89,0x07},{0x88,0x07},{0x8a,0x07},{0x66,0x89,0x07},{0xc7,0x07}}; u64 p=special_place(); nb[WHY]=48;nb[WHY_MORE]=0x181+(k&1); nb[WHY_PLACE]=p&0xffffffff;
        nb[R_RIP]=0x20000;nb[0x6808]=0;nb[0x4816]=0xc09b;nb[R_CR0]&=0x7fffffff;nb[0x2806]&=~(u64)0x400;for(int i=0;i<6;i++)if(i!=1){nb[0x6806+i*2]=0;nb[0x4814+i*2]=0xc093;} memcpy((u8*)room_at+0x20000,q[k%6],3); put64(boxes+56,p); if(k%6)put64(boxes,row_take(4)); return 0;
    }
    u64 how=row_take(1),b=(u64[]){1,2,4,1}[how&3],p=doors[row_take(1)%(sizeof doors/2)]; if(how>=224)p=row_take(2); if(k&1)put64(boxes,row_take(b));
    nb[WHY_MORE]=(b-1)|(how>>2&1)<<3|p<<16; if((how&0x78)==0x78){nb[WHY_MORE]|=3<<4;put64(boxes+8,row_take(2));nb[0x440e]=1<<7;nb[R_FLAGS]&=~0x400;nb[0x640a]=row_take(2)<<4;plain++;row_order(nb[WHY_MORE]);plain--;} return 0;
}
// PUTTING BACK. Byte by byte and without looking, since the guards' own edges lie in between.
static struct {u8*at;u8*was;u64 n;} parts_[8]; static u64 parts_many;
PLAIN_C static void carry_(u8*to,const u8*from,u64 n){__asm__ volatile("rep movsb":"+D"(to),"+S"(from),"+c"(n)::"memory");}
static void parts_find(void)                               // the program's own file says where the two names lie
{
    FILE*f=fopen("/proc/self/exe","rb");fseek(f,0,SEEK_END);u64 n=ftell(f);u8*e=malloc(n);rewind(f);if(fread(e,1,n,f)!=n)abort();fclose(f);
    ElfW(Ehdr)*h=(void*)e;ElfW(Shdr)*s=(void*)(e+h->e_shoff);char*names=(char*)e+s[h->e_shstrndx].sh_offset;
    for(int i=0;i<h->e_shnum;i++){char*m=names+s[i].sh_name;if(strcmp(m,".gbss")&&strcmp(m,".gdata"))continue;parts_[parts_many].at=(u8*)s[i].sh_addr;parts_[parts_many].n=s[i].sh_size;parts_[parts_many++].was=malloc(s[i].sh_size);}
    free(e); if(parts_many!=2){fprintf(stderr,"GUIDED: Mantle's numbers not found\n");abort();}
}
static void put_back(void)
{
    for(u64 i=held_many;i-->held_first;)g_away(held[i].p,held[i].n); held_many=held_first;
    for(u64 i=0;i<held_first;i++){if(held[i].gone)__asan_unpoison_memory_region(held[i].p,held[i].n);else{u64 q=64;while(q--)if(F_[q].p==held[i].p&&!F_[q].wrote)break;if(q!=~(u64)0)continue;}held[i].gone=0;memcpy(held[i].p,held[i].was,held[i].n);}
    for(u64 i=0;i<parts_many;i++)carry_(parts_[i].at,parts_[i].was,parts_[i].n);
}
int LLVMFuzzerInitialize(int*n,char***v)
{
    parts_find(); plain=1;begin_();disks_();srand(1);if(!attack_save_ready())abort();plain=0; held_first=held_many;
    for(u64 i=0;i<held_many;i++){held[i].was=malloc(held[i].n);memcpy(held[i].was,held[i].p,held[i].n);} for(u64 i=0;i<parts_many;i++)carry_(parts_[i].was,parts_[i].at,parts_[i].n); return 0;
}
// (a file with the numbers of pages in it is damaged: 8 bytes at a time at its beginning, or in one of its lines; the mark at the end is made to fit again)
static void hurt(char*end,u64 from,u64 line)
{
    for(u64 i=0;i<64;i++)if(F_[i].there&&ends_with_(F_[i].n,end)){u64 n=F_[i].size;u8*p=F_[i].p;if(n<from+8)return;F_[i].wrote=1;u64 left=(n-from-8)/line; for(u64 k=roll(3);k--;){u64 at=roll(2)||!left?roll(2)?16+roll(7)*8:roll(512)*8:from+roll(left)*line;put64((u64)p+at,roll(2)?s_():roll(600)<<32|roll(600));} put64((u64)p+n-8,all_marks(p,n-8));return;}
}
// FOUR KINDS OF TRIES, the first byte says which: a room as in native.c; a last moment (mantle/keeping/last.c), kept twice, damaged and loaded; a save that somebody damaged (mantle/walls/wishes.c); wild packets out of the room and from the world, for both network cards and the door (mantle/trials/nasty.c)
static int one_save(void)
{
    if(attack_save_make()!=1)return 0; for(u64 z=0;z<ROUNDS;z++)room_run(20); attack_reach(); if(!wall_right())return 1; screen_draw(0); picture_draw(1); room_pause();fetching=0;if(save_room()){hurt(".room",4096,4104);newest_save();for(u64 i=saves_count();i--;)save_look(i);delete(save_path(save_name));} room_end(); return 0;
}
static int one_last(void)
{
    u8*me=(u8*)"r"; u64 made; may_default(); may_read(me); u64 stays=roll(3)==0; if(stays)put64((u64)may_next+MA_STAYS,1); PLAIN(made=attack_make(0)); may_default(); if(!made||!disk_put((u8*)"small.img"))return 1; put64(room_note+NOTE_KIND,KIND_PC); plugs_start();
    for(u64 k=1+roll(2);k--;){for(u64 z=0;z<8&&ROUNDS;z++)room_run(20);fetching=0;room_pause();if(keep_room(0)!=1||!room_wake())break;}
    // (sometimes what it wrote goes into the disk's own file, and the pendrive may refuse in the middle: then the rest is done the next time the disk is put in. The last moment fits only with the pieces that were there before)
    if(stays){room_pause();bad_pen=roll(3)?0:5+roll(60);disk_goes_back();bad_pen=0;if(roll(3)==0)hurt("small.img.back.list",4096,16);if(roll(2))hurt("small.img.was.1",4096,4104);} room_end();
    // (its list: the numbers at the beginning, the note, and 16 bytes for each page. The mark at the end is made to fit again, as somebody would who knows how)
    for(u64 i=0;i<64;i++)if(F_[i].there&&ends_with_(F_[i].n,"r.last")){u64 n=F_[i].size;u8*p=F_[i].p;if(n<8200)break;F_[i].wrote=1;u64 left=(n-8200)/16; for(u64 k=roll(6);k--;){u64 h=roll(4);u64 at=h==0?16+roll(6)*8:h==1?4096+roll(512)*8:left?8192+roll(left)*16+(h&1)*8:0;u64 v=s_();if(h==2)v=roll(4)?roll(1024)*PAGE+1:of_extra()*(roll(2))+of_disk()*(roll(2))+roll(64)*PAGE+1;put64((u64)p+at,v);} if(roll(8)==0&&left)F_[i].size=n=n-16*(1+roll(left)); put64((u64)p+n-8,all_marks(p,n-8));break;}
    if(!load_last(me))return 0; if(room_wake()){for(u64 z=0;z<8&&ROUNDS;z++)room_run(20);fetching=0;if(!wall_right())return 1;screen_draw(0);room_pause();keep_room(0);} room_end(); return 0;
}
static int one_talk(u64 s){bad_said=0;u64 n=100+row_n/4;if(s<232)net_attack(s,n);else net_attack_newer(s,n);return bad_said;}
static u64 once(const u8*d,u64 n,u64 fill_with)
{
    put_back(); elsewhere=fill_with==0xc3; plain=g_rounds=stops=sum=fetching=seen_many=0; rand_=1; check_fill=fill_with; row=d;row_left=row_n=n; u64 s=row_take(1);
    if(s<136?one_room(s,0):s<160?one_last():s<208?one_save():one_talk(s)){fprintf(stderr,"GUIDED: Mantle said no\n");abort();} check_fill=0; return sum;
}
int LLVMFuzzerTestOneInput(const u8*d,size_t n)
{
    // CHECK: every 32nd try (CHECK=1: each) is done twice, and memory that Mantle gets is full of something else the second time. If the room hears something else then, it heard a place in Golem's memory, or something that lay there before.
    static u64 many,all=2; if(all==2)all=getenv("CHECK")!=0; says=getenv("SAY")!=0; u64 look=all||many++%32==0;
    u64 a=once(d,n,look?0x5a:0); if(look&&a!=once(d,n,0xc3)){fprintf(stderr,"GUIDED: the same row did something else the second time\n");abort();} return 0;
}
