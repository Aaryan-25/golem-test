// fake.c: a stand-in for the PC's firmware, with just enough for Mantle: memory, a clock that interrupts, and text through the serial port. For test/rooms/run.sh.
void live(unsigned long long l);
#include "mantle_all.c"
#ifndef SLOW
#define SLOW 15      // (how long a pretend millisecond is: less = a slower PC, and a quicker test)
#endif
static void outb(u64 p,u8 v){__asm__ volatile("outb %0,%w1"::"a"(v),"d"((unsigned short)p));}
static u64 heap=0x4000000, M[16]; static u64 *const T=(void*)0x1230000, *const B=(void*)0x1231000, *const R=(void*)0x1232000, *const C=(void*)0x1233000, *const K=(void*)0x1234000;      // (the lists of the firmware: not in Mantle's program, as on a real PC)
__attribute__((used)) volatile u64 host_beats;
static u64 out(u64 s,u8*t,u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h){for(;t[0]||t[1];t+=2){u8 x;do{__asm__ volatile("inb $0x80,%%al; mov $0x3fd,%%dx; inb %%dx,%0":"=a"(x)::"dx");}while(!(x&32));outb(0x3f8,t[0]);}return 0;}
static u64 yes_(u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){return 0;}
// memory: pieces side by side, each one free or not. What was given back is joined with free neighbours, and given out again, as a real firmware does it
static u64 *const mem_at=(void*)0x1200000, *const mem_n=(void*)0x1210000, *const mem_free=(void*)0x1220000, mems;
static void mem_move(u64 i,u64 by){if(by==1){for(u64 k=mems;k>i;k--){mem_at[k]=mem_at[k-1];mem_n[k]=mem_n[k-1];mem_free[k]=mem_free[k-1];}mems++;}else{for(u64 k=i;k+1<mems;k++){mem_at[k]=mem_at[k+1];mem_n[k]=mem_n[k+1];mem_free[k]=mem_free[k+1];}mems--;}}
static u64 mem_find(u64 n){for(u64 i=0;i<mems;i++)if(mem_free[i]&&mem_n[i]>=n)return i;return mems;}
static u64 mem_take(u64 n){u64 i=mem_find(n);if(i<mems){if(mem_n[i]>n&&mems<8190){mem_move(i+1,1);mem_at[i+1]=mem_at[i]+n*4096;mem_n[i+1]=mem_n[i]-n;mem_free[i+1]=1;mem_n[i]=n;}mem_free[i]=0;return mem_at[i];}u64 a=heap;heap+=n*4096;if(mems<8192){mem_at[mems]=a;mem_n[mems]=n;mem_free[mems]=0;mems++;}return a;}
static u64 mem_give(u64 a){for(u64 i=0;i<mems;i++)if(mem_at[i]==a){mem_free[i]=1;if(i+1<mems&&mem_free[i+1]&&mem_at[i+1]==a+mem_n[i]*4096){mem_n[i]+=mem_n[i+1];mem_move(i+1,0);}if(i&&mem_free[i-1]&&mem_at[i-1]+mem_n[i-1]*4096==a){mem_n[i-1]+=mem_n[i];mem_move(i,0);}break;}while(mems&&mem_free[mems-1]&&heap==mem_at[mems-1]+mem_n[mems-1]*4096){mems--;heap=mem_at[mems];}return 0;}
void show(u8*);void show_number(u64);
#ifndef BIGGEST
#ifdef HEAVY
#define BIGGEST 514      // (a room of 512 MB in one piece, and its 2 MB in front)
#else
#define BIGGEST 258
#endif
#endif
// (BIGGEST: no piece of memory is bigger than so many MB: then a room must be put together)
static u64 pages(u64 type,u64 kind,u64 n,u64 at,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){if(type==2){for(u64 q=0;q<mems;q++)if(mem_free[q]&&get64(at)>=mem_at[q]&&get64(at)<mem_at[q]+mem_n[q]*4096)return 0;return 14;}if(n>BIGGEST*256||(mem_find(n)==mems&&heap+n*4096>0x2f000000)){if(n>4096){show((u8*)"(BENCH: no memory for so many MB: ");show_number(n/256);show((u8*)", given out: ");show_number((heap-0x4000000)>>20);show((u8*)")\n");}return 9;}put64(at,mem_take(n));return 0;}
static u64 pages_back(u64 a,u64 n,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){return mem_give(a);}
static u64 pool(u64 kind,u64 n,u64 at,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){put64(at,mem_take((n+4095)/4096));return 0;}
static u64 pool_back(u64 a,u64 n,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){return mem_give(a);}
// the list of memory (WHAT=8): this program (kind 1), what it asked for (2), what it gave back (7), and two pages of the "firmware" (4): in one of them lies a piece of the "token", in a free one another
static u64 memmap_(u64 size,u64 map,u64 key,u64 each,u64 ver,u64 f,u64 g,u64 h,u64 i,u64 j){u64 n=0;put64(each,48);
#define LINE_(k,a,p) {put32(map+n,k);put64(map+n+8,a);put64(map+n+24,p);n+=48;}
 LINE_(1,0x200000,0x100);LINE_(4,0x3000000,2);for(u64 q=0;q<mems&&n<60000;q++)LINE_(mem_free[q]?7:2,mem_at[q],mem_n[q]);put64(size,n);return 0;}
static u64 stall(u64 us,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){for(u64 k=0;k<us*SLOW;k++)__asm__ volatile("nop");return 0;}
static u64 nokey(u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){return 1;}
// (the alarm clock of this firmware hangs on its timer, as on a real PC: no interrupts, no alarm)
__attribute__((used)) volatile u64 alarm_at=(u64)-1;
__attribute__((used)) static void alarm_rings(void){for(u8*t=(u8*)"\nTHE ALARM CLOCK RANG: this PC would restart now\nEND\n";*t;t++){u8 x;do __asm__ volatile("mov $0x3fd,%%dx; inb %%dx,%0":"=a"(x)::"dx");while(!(x&32));outb(0x3f8,*t);}for(u8*t=(u8*)"Shutdown";*t;t++)outb(0x8900,*t);for(;;)__asm__ volatile("hlt");}
static u64 watchdog(u64 s,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){alarm_at=s?host_beats+s*73:(u64)-1;return 0;}
__attribute__((naked)) static void irq(void){__asm__ volatile("push %rax; incq host_beats(%rip); mov host_beats(%rip),%rax; cmp alarm_at(%rip),%rax; ja alarm_rings; mov $0x20,%al; outb %al,$0x20; pop %rax; iretq");}
void live(u64 l){if(l!=13){u8 x;do __asm__ volatile("mov $0x3fd,%%dx; inb %%dx,%0":"=a"(x)::"dx");while(!(x&32));outb(0x3f8,l);}}
// oops: Golem itself stumbled: say where, and stop. That must never happen.
static void letter(u8 c){u8 x;do __asm__ volatile("mov $0x3fd,%%dx; inb %%dx,%0":"=a"(x)::"dx");while(!(x&32));outb(0x3f8,c);}
__attribute__((used)) static void oops_say(u64 *p){for(u8*t=(u8*)"\nGOLEM STUMBLED:";*t;t++)letter(*t);for(int i=0;i<4;i++){letter(' ');for(int k=60;k>=0;k-=4)letter("0123456789abcdef"[p[i]>>k&15]);}for(u8*t=(u8*)"\nEND\n";*t;t++)letter(*t);for(u8*t=(u8*)"Shutdown";*t;t++)outb(0x8900,*t);for(;;)__asm__ volatile("hlt");}
__attribute__((naked)) static void oops(void){__asm__ volatile("mov %rsp,%rcx; and $-16,%rsp; sub $32,%rsp; call oops_say");}
static u64 idt[512]; 
// a pendrive in memory: names, bytes, and what files.c asks of the firmware
static struct { char n[128]; u8 *p; u64 size, there, all, far; } F[32];      // (all: a file that is bigger than what we have of it: the rest is empty. For big disks)
 static struct { u64 slot[16]; u64 f, at, dir; char n[128]; } *const H=(void*)0x1000000; static u64 hs;      // (the big lists of this bench lie in memory of their own, not in the program: the second wall copies all shared variables each time, and the real Mantle has only 66 KB of them)
 static u64 root_[16];
#ifdef HEAVY
#define SAVES_AT (u8*)0x80000000
#else
#define SAVES_AT (u8*)0x30000000
#endif
// BIGPEN=1 (run.sh): a CD of more than 512 MB, and a system that writes a lot (Windows XP). Big files don't lie in memory then, but on the bench's own pretend disk: "far" is their first sector there.
// The CD begins at 2049. Every other big file gets a stretch of 4 GB of its own, from FAR_AT on (the disk's file on the building computer has holes, so that costs nothing).
#ifdef BIGPEN
#define FAR_AT 4194304
static void sector(u64 n,u64 to); static void sector_out(u64 n,u64 from); static u8 far_[512];
static void far_moves(u64 s,u64 at,u64 p,u64 n,u64 writes){while(n){u64 q=at%512,k=512-q;if(k>n)k=n;if(k==512){if(writes)sector_out(s+at/512,p);else sector(s+at/512,p);}else{sector(s+at/512,(u64)far_);if(writes){copy(far_+q,(u8*)p,k);sector_out(s+at/512,(u64)far_);}else copy((u8*)p,far_+q,k);}at+=k;p+=k;n-=k;}}
#endif
u64 pen_full; static u64 fclose_(u64 h,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){return 0;}
static u64 fdel(u64 h,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;F[x->f].there=0;return 0;}
static u64 finfo(u64 h,u64 g_,u64 n,u64 to,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;fill((u8*)to,0,80);put64(to+8,x->dir?0:F[x->f].all?F[x->f].all:F[x->f].size);put64(to+72,x->dir?16:0);for(int q=0;q<100;q++)put16(to+80+q*2,x->n[q]);return 0;}
static u64 fset(u64 h,u64 g_,u64 n,u64 to,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;char*m=F[x->f].n;int l=0;for(int q=0;m[q];q++)if(m[q]=='\\')l=q+1;for(int q=0;q<60;q++)m[l+q]=(char)get16(to+80+q*2);return 0;}
static u64 fread_(u64 h,u64 n,u64 to,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;
 if(x->dir){int l=length((u8*)x->n);while(x->at<32){u64 q=x->at++;if(F[q].there&&starts((u8*)F[q].n,(u8*)x->n)){put64(to+72,0);for(int z=0;z<60;z++)put16(to+80+z*2,F[q].n[l+1+z]);return 0;}}put64(n,0);return 0;}
 u64 w=get64(n);if(F[x->f].all){u64 a=F[x->f].all,z=F[x->f].size;if(x->at>=a)w=0;else if(w>a-x->at)w=a-x->at;fill((u8*)to,0,w);if(x->at<z)copy((u8*)to,F[x->f].p+x->at,w<z-x->at?w:z-x->at);x->at+=w;put64(n,w);return 0;}if(x->at>F[x->f].size){put64(n,0);return 7;}if(w>F[x->f].size-x->at)w=F[x->f].size-x->at;
#ifdef BIGPEN
 if(F[x->f].far){far_moves(F[x->f].far,x->at,to,w,0);x->at+=w;put64(n,w);return 0;}
#endif
 copy((u8*)to,F[x->f].p+x->at,w);x->at+=w;put64(n,w);return 0;}
// Big files (saves, files of changes) lie in PLACES places of 96 MB, one behind the other. A file may grow over several of them, but never into another file: then the pendrive is "full", and it's said.
// So a new one begins in the middle of the longest free row: that leaves room to grow for it and for the one before it. (Until 24 Dec each had one place, and a save of 168 MB ran over the file of changes behind it.)
#ifdef HEAVY
#define PLACES 8
#else
#define PLACES 6
#endif
#define PLACE 0x6000000
static u64 held(u64 q,u64 not_){for(u64 i=0;i<32;i++){u64 p=(u64)F[i].p,z=(u64)SAVES_AT;if(i==not_||!F[i].there||p<z||p>=z+(u64)PLACES*PLACE)continue;u64 a=(p-z)/PLACE,b=a+(F[i].size?F[i].size-1:0)/PLACE;if(q>=a&&q<=b)return 1;}return 0;}
static u8*big_place(u64 f){u64 at=0,most=0;for(u64 q=0;q<PLACES;){u64 n=0;while(q+n<PLACES&&!held(q+n,f))n++;if(n>most){most=n;at=q?q+n/2:0;}q+=n+1;}return most?SAVES_AT+at*PLACE:0;}
static u64 no_place(void){show((u8*)"(BENCH: no room in memory for this big file)\n");return 11;}
static u64 pen_left=(u64)-1;       // so many bytes still fit on the pretend pendrive (HEAVY, the step "full")
static u64 fwrite_(u64 h,u64 n,u64 from,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;u64 w=get64(n);if(pen_full&&F[x->f].size+w>3000){put64(n,0);return 11;}
 {u64 more=x->at+w>F[x->f].size?x->at+w-F[x->f].size:0;if(more>pen_left){put64(n,0);return 0x800000000000000b;}if(pen_left!=(u64)-1)pen_left-=more;}
#ifdef BIGPEN
 if(!F[x->f].far&&!F[x->f].p&&(w>=0x80000||has_word((u8*)F[x->f].n,length((u8*)F[x->f].n),(u8*)".changes")))F[x->f].far=FAR_AT+x->f*8388608;
 if(F[x->f].far){far_moves(F[x->f].far,x->at,from,w,1);x->at+=w;if(x->at>F[x->f].size)F[x->f].size=x->at;return 0;}
#endif
 u8*sm=(u8*)0x2f000000+x->f*0x80000;if(!F[x->f].p||(!x->at&&!F[x->f].size)){u64 big_=w>=0x80000||has_word((u8*)F[x->f].n,length((u8*)F[x->f].n),(u8*)".changes");u8*p=big_?big_place(x->f):sm;if(!p){put64(n,0);return no_place();}F[x->f].p=p;}      // (small files each have a place of their own)
 if(F[x->f].p==sm&&x->at+w>0x80000){u8*p=big_place(x->f);if(!p){put64(n,0);return no_place();}copy(p,sm,F[x->f].size);F[x->f].p=p;}      // (it outgrew its small place)
 if(F[x->f].p>=SAVES_AT&&F[x->f].p<SAVES_AT+(u64)PLACES*PLACE&&x->at+w){u64 a=(F[x->f].p-SAVES_AT)/PLACE,b=a+(x->at+w-1)/PLACE;for(u64 q=a;q<=b;q++)if(q>=PLACES||held(q,x->f)){put64(n,0);return no_place();}}
 copy(F[x->f].p+x->at,(u8*)from,w);x->at+=w;if(x->at>F[x->f].size)F[x->f].size=x->at;return 0;}
static u64 fseek_(u64 h,u64 at,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){typeof(H[0])*x=(void*)h;x->at=at;return 0;}
static u64 fopen_(u64 r,u64 to,u64 name,u64 mode,u64 attr,u64 f,u64 g,u64 i,u64 j,u64 k){char m[128];int q=0;for(;q<127&&get16(name+q*2);q++)m[q]=(char)get16(name+q*2);m[q]=0;
 u64 dir=(attr&16)||same((u8*)m,(u8*)"mantle\\saves")||same((u8*)m,(u8*)"mantle\\shared")||same((u8*)m,(u8*)"mantle\\net")||same((u8*)m,(u8*)"needle")||same((u8*)m,(u8*)"lantern")||same((u8*)m,(u8*)"mantle\\rooms")||same((u8*)m,(u8*)"mantle\\disks")||same((u8*)m,(u8*)"mantle\\reports"),t=0;if(!dir){for(t=0;t<32;t++)if(F[t].there&&same((u8*)F[t].n,(u8*)m))break;if(t==32){if(!(mode>>63))return 14;for(t=0;F[t].there;t++);F[t].there=1;F[t].size=0;F[t].p=0;F[t].all=0;F[t].far=0;copy((u8*)F[t].n,(u8*)m,128);}}
 typeof(H[0])*x=&H[hs++%4096];fill((u8*)x,0,sizeof *x);x->f=t;x->dir=dir;copy((u8*)x->n,(u8*)m,128);x->slot[1]=0;x->slot[2]=(u64)fclose_;x->slot[3]=(u64)fdel;x->slot[4]=(u64)fread_;x->slot[5]=(u64)fwrite_;x->slot[7]=(u64)fseek_;x->slot[8]=(u64)finfo;x->slot[9]=(u64)fset;x->slot[10]=(u64)fclose_;put64(to,(u64)x);return 0;}
#ifndef DISK
#define DISK ""
#endif
#ifndef LONG
#define LONG 60
#endif
// Linux lies on the pretend disk, from 1 MB on (its size first): read it into the pendrive in memory
static u8 inb(u64 p){u8 v;__asm__ volatile("inb %w1,%0":"=a"(v):"d"((unsigned short)p));return v;}
static void sector(u64 n,u64 to){outb(0x1f6,0xe0|n>>24&15);outb(0x1f2,1);outb(0x1f3,n);outb(0x1f4,n>>8);outb(0x1f5,n>>16);outb(0x1f7,0x20);u8 s;do s=inb(0x1f7);while(s&0x80||!(s&8));u64 c=256;__asm__ volatile("rep insw":"+D"(to),"+c"(c):"d"((unsigned short)0x1f0):"memory");}
#ifndef MEGA
#define MEGA 0
#endif
static u64 linux_in(void){static u64 b[64];outb(0x3f6,2);sector(2048,(u64)b);u64 n=b[0];
#ifdef BIGPEN
 if(!n)return 0;F[0].there=1;F[0].size=n;F[0].p=0;F[0].far=2049;copy((u8*)F[0].n,(u8*)"mantle\\disks\\",13);copy((u8*)F[0].n+13,(u8*)DISK,length((u8*)DISK)+1);
#ifdef HASDISK
 F[1].there=1;F[1].size=HASDISK;F[1].p=0;F[1].far=FAR_AT+8388608;copy((u8*)F[1].n,(u8*)"mantle\\disks\\own.img",21);
#endif
 return 1;
#endif
 if(!n||n>0x20000000)return 0;u8*p=(u8*)0x30000000+31*0x100000;p=(u8*)0x2d000000;if(n>0x3000000)p=(u8*)0x60000000;
#ifdef HEAVY
 p=(u8*)0x60000000;
#endif
 for(u64 i=0;i*512<n;i++)sector(2049+i,(u64)p+i*512);F[0].there=1;F[0].size=n;F[0].p=p;copy((u8*)F[0].n,(u8*)"mantle\\linux.bin",17);if(DISK[0]&&!same((u8*)DISK,(u8*)"linux")){copy((u8*)F[0].n,(u8*)"mantle\\disks\\",13);copy((u8*)F[0].n+13,(u8*)DISK,length((u8*)DISK)+1);}
#ifdef UEFI
copy((u8*)&F[1],(u8*)&F[0],sizeof F[0]);F[1].p+=3653632;F[1].size-=3653632;F[0].size=3653632;copy((u8*)F[0].n,(u8*)"mantle\\ovmf.fd",15);
 if(same((u8*)DISK,(u8*)"golem")){static char*g[]={"golem\\newest.efi","needle\\newest.efi","lantern\\newest.efi"};u8*q=F[1].p;for(u64 i=0;i<3;i++){F[1+i].there=1;F[1+i].p=q+i*0x200000;F[1+i].size=get64((u64)q+i*0x200000+0x1ffff8);copy((u8*)F[1+i].n,(u8*)g[i],length((u8*)g[i])+1);}}
#endif
return 1;}
// PICTURES (PIC=file.png run.sh ...): a pretend screen of 1366 by 768 dots in memory. After every "shot" it's written onto the pretend disk, behind everything else, and run.sh makes a PNG of it.
#ifdef PIC
#ifndef PICBACK
#define PICBACK 0      // 1 = at the end: as when you're in the room yourself, and then a key brings the letters back
#endif
static u64 G[8], G_mode[8], G_about[8]; static u64 gop_at=0x5b000000, shots, blts, blt_dots;
static u64 blt_(u64 me_,u64 from,u64 how,u64 fx,u64 fy,u64 x,u64 y,u64 w,u64 h,u64 line){blts++;blt_dots+=w*h;if(x+w>1366||y+h>768||(how!=0&&how!=1&&how!=2)){show((u8*)"BAD BLT\n");return 1;}if(how==1){for(u64 j=0;j<h;j++)copy((u8*)from+(y+j)*(line?line:w*4)+x*4,(u8*)gop_at+((fy+j)*1366+fx)*4,w*4);return 0;}for(u64 j=0;j<h;j++){u64 t=gop_at+((y+j)*1366+x)*4;if(how==0)for(u64 i=0;i<w;i++)put32(t+i*4,get32(from));else copy((u8*)t,(u8*)from+(fy+j)*line+fx*4,w*4);}return 0;}
static u64 find_(u64 name,u64 b,u64 to,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){if(!same_bytes((u8*)name,name_screen,16))return 14;put64(to,(u64)G);return 0;}
static void sector_out(u64 n,u64 from){outb(0x1f6,0xe0|n>>24&15);outb(0x1f2,1);outb(0x1f3,n);outb(0x1f4,n>>8);outb(0x1f5,n>>16);outb(0x1f7,0x30);u8 s;do s=inb(0x1f7);while(s&0x80||!(s&8));u64 c=256;__asm__ volatile("rep outsw":"+S"(from),"+c"(c):"d"((unsigned short)0x1f0):"memory");do s=inb(0x1f7);while(s&0x80);}
#define SHOTS_MOST 12      // (there's room for so many; a live run (heavy.c, "live") goes round)
static void shot(void){u64 t=ticks();blts=0;blt_dots=0;pictures_shown=0;u64 r=picture_draw(0);t=ticks()-t;show((u8*)"SHOT ");show_number(shots);show((u8*)": picture ");show_number(r);show((u8*)", kind ");show_number(picture_is);show((u8*)", ");show_number(picture_wide);show((u8*)" by ");show_number(picture_high);show((u8*)", lines drawn ");show_number(pictures_shown);show((u8*)", pieces ");show_number(blts);show((u8*)", ticks ");show_number(t);if(speaker_now()){show((u8*)", tone ");show_number(speaker_now());}show((u8*)"\n");
 for(u64 i=0;i<8196;i++)sector_out(SHOTS_AT+shots%SHOTS_MOST*8200+i,gop_at+i*512);shots++;}
// pic_attack: nonsense in all switches of the picture card, and then draw: nothing may be drawn or read outside. "PICTURES 1" = good
static u64 pic_attack(u64 seed){watch_start();dice=seed*0x9e3779b97f4a7c15|1;u64 r=1;if(!room_make(A_ROOM,bad_orders,0))return 0;put64(room_note+NOTE_KIND,KIND_PC);
#ifdef UEFI
 put64(room_note+NOTE_UEFI,1);plugs_start();uefi_tables();
#endif
 for(u64 i=0;i<ROOMS;i++){
#ifdef UEFI
  for(u64 k=0;k<60;k++){u64 n=roll(12);uefi_out(0x1ce,n,2);u64 v=strange();if(roll(3)){u64 w[]={0,8+roll(3000),8+roll(3000),8<<roll(3),roll(256),roll(70),roll(3000),roll(3000),roll(3000),roll(9000),1,1};v=w[n];}uefi_out(0x1cf,v,2);uefi_in(0x1cf,2);uefi_out(0x510,strange(),2);if(roll(3)==0)uefi_out(0x510,roll(40),2);for(u64 q=0;q<9;q++)uefi_in(0x511,1+roll(4));if(roll(9)==0)picture_draw(roll(2));}
#endif
u8*s=(u8*)parts+P_SCREEN;if(roll(3)==0){u8 m[]={4,6,13,14,16,17,18,19};picture_mode(m[roll(8)],1);card_big_put(V_BIG,0);}else if(roll(3)==0)picture_big(256+(u64)big_numbers[roll(9)],1);
  if(roll(2))for(u64 k=0;k<25;k++)if(roll(3)==0)s[k]=roll(256);for(u64 k=0;k<40;k++)card_told(0x3c0+roll(16),strange()&255);
  low_put(B_AX,0x4f05+roll(5));low_put(B_BX,strange());low_put(B_CX,strange());low_put(B_DX,strange());call_screen();low_put(B_AX,strange());call_screen();
  u8*pad=(u8*)room_at+0x400;for(u64 k=0x49;k<0x87;k++)if(roll(4)==0)pad[k]=roll(256);bios_says((u8*)"Hello\nroom");dot_there(strange(),strange(),roll(256),1);
  blts=0;picture_draw(roll(2));if(i%50==0){show((u8*)".");alarm_clock(60);}}
 room_end();return r;}
// HOLD=1: you're in the room yourself: Esc is held down, and Lantern would come (mantle room_session); then GO ON; then Esc again. The keys: Esc after 3 seconds, again after half a second, then ten times a second.
#ifdef HOLD
#ifdef UEFI
#define HOLD_KIND 3
#define HOLD_FROM 70000
#else
#define HOLD_KIND 2
#define HOLD_FROM 3000
#endif
static u64 hold_from,hold_last,hold_n,hold_short,hold_first; static u64 holdkey(u64 a,u64 k,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){if(!ticks_ms||!with_screen)return 1;if(!hold_from)hold_from=ticks();u64 t=(ticks()-hold_from)/ticks_ms;u64 at=0;put64(k,0);
 if(hold_short&&hold_n==0&&t>1500){put16(k,23);hold_n=1;return 0;}if(hold_short&&hold_n==1){if(t<2800)return 1;}u64 n=hold_n-hold_short;at=(hold_first?3000:HOLD_FROM)+(n?400+n*100:0);if(n>12||t<at)return 1;hold_n++;put16(k,23);return 0;}
static u64 same_note; u64 room_session(u64,u8*,u64); extern u8*desk; 
static u64 hold_test(void){desk=(u8*)take(8192);u64 n=0;for(u64 q=0;q<3;q++){hold_from=0;hold_n=0;hold_short=q==2;hold_first=q;page_text=take(RECORD_SIZE);page_length=0;esc_first=0;if(q)n=room_session(n,(u8*)"",0);else n=room_session(0,(u8*)DISK,HOLD_KIND);
  u8*said_=page_text;page_text=0;show((u8*)"\nSESSION ");show_number(q);show((u8*)": a room waits ");show_number(n!=0);show((u8*)", for the room: Esc x ");show_number(n?get64(n+NOTE_PARTS+P_COUNT)/2+((pad2(0x1c)-pad2(0x1a))&31)/2:0);show((u8*)", picture for Lantern ");u64 b=get64((u64)desk+DESK_BEHIND);show_number(b!=0);show((u8*)", at ");show_hex(get64(n+NOTE_BOOK+11*8),16);show((u8*)", drawn ");show_number(pictures_shown);show((u8*)" lines, reasons");for(u64 i=0;i<70;i++)if(stops_for[i]){show((u8*)" ");show_number(i);show((u8*)"x");show_number(stops_for[i]);stops_for[i]=0;}show((u8*)", its serial port: ");show_number(said_size);show((u8*)" letters, rounds ");show_number(rounds);show((u8*)", picture kind ");show_number(picture_kind());show((u8*)", what it said: ");if(said_)show(said_);show((u8*)"\n");if(!n)return 0;
  if(b){for(u64 i=0;i<1366*768;i++)put32(gop_at+i*4,get32(b+24+i*4)*4);}for(u64 i=0;i<8196;i++)sector_out(112000+shots*8200+i,gop_at+i*512);show((u8*)"SHOT ");show_number(shots);show((u8*)"\n");shots++;}
 return 1;}
#endif
#ifndef HOLD
#define hold_test() 0
#endif
// pic_test: start the disk, and take a picture after each PICSTEP thousandths of a second, PICMANY times; before the last one the room is saved and loaded
void type_in(u8*t);
static u64 pic_test(void){watch_start(); 
#ifdef UEFI
 if(!uefi_start((u8*)DISK)){room_end();return 0;}
#else
 if(!disk_start((u8*)DISK)){room_end();return 0;}
#endif
 for(u64 i=0;i<PICMANY;i++){
  if(i==PICMANY-1){room_pause();u64 a=save_room(),b=a&&load_room()&&room_wake();show((u8*)"saved and loaded: ");show_number(b);show((u8*)"\n");for(u64 q=0;q<1366*768;q++)put32(gop_at+q*4,0x400000);shot();show((u8*)"(that was right after loading)\n");}
  if(i==PICMANY-1&&PICKEYS[0]){static u8 k[]=PICKEYS;for(u64 q=0;k[q];q++)if(k[q]=='~')k[q]=13;type_in(k);}
  if(PICMOUSE)for(u64 q=0;q<PICMOUSE;q++){mouse_moved(q%3*4,(u64)0-3*(q%9>6)+2,i&1);room_run(60);}
  room_run(PICSTEP);if(ended!=E_HUNG){how_it_ended();break;}shot();}
 if(PICBACK){with_screen=1;screen_place();screen_line(keys_line());room_run(300);show((u8*)"\nin picture: ");show_number(in_picture);screen_line((u8*)"news over it");room_run(200);key_into('x');room_run(1500);show((u8*)"\nand after a key: ");show_number(in_picture);show((u8*)"\n");}
 show((u8*)"kind ");show_number(picture_kind());show((u8*)", rounds ");show_number(rounds);show((u8*)", restarted ");show_number(restarts);show((u8*)"\n");if(!picture_kind())show_screen();if(said_size){show((u8*)"it said: ");show_n(said,said_size);}room_end();return 1;}
#endif
// WHAT=8: is the token found? A made-up one: in the "firmware's" memory, in free memory (that must be wiped), and in the pieces of Golem's (then it must say NO)
static u64 seek_try(void){B[7]=(u64)memmap_;u8 tok[94];dice=99;for(int i=0;i<93;i++)tok[i]='A'+roll(26);u64 all=1;for(u64 q=0;q<3;q++){u8*pr=take(8200);u64 n=0;put64((u64)pr+8,777+q);for(u64 i=8;i+8<=93;i++)put64((u64)pr+16+n++*8,seek_print(get64((u64)tok+i),777+q));put64((u64)pr,n);
  u8*fr=take(100);u8*own_=take(200);if(q)copy((u8*)0x3000805,tok,93);if(q)copy(fr+3,tok+20,30);give(fr);if(q==2)copy(own_+7,tok,93);u64 r=seek_test((u64)pr,1);u64 fine=r==(q!=2)&&seek_left==(q!=0)&&!get64((u64)pr+16);if(q)fine=fine&&!get64((u64)fr+8);show((u8*)(fine?"  as it should be\n":"  NOT AS IT SHOULD BE\n"));all=all&&fine;give(own_);give(pr);fill((u8*)0x3000000,0,8192);}fill(tok,0,94);return all;}
void put_dec(u64 n){show_number(n);}
#ifndef ATTACK
#define ATTACK 0
#endif
#ifndef WHAT
#define WHAT 0
#endif
// WHAT=3: the lie, and what rooms may do: settings with good and broken lines, a save that asks for more than its file gives now, and the virus room's recipe with the harmless checker in it
static u64 ok_all=1; static void want(u64 yes,char*w){show((u8*)(yes?"  ok    ":"  NO    "));show_line((u8*)w);if(!yes)ok_all=0;}
static void put_file(char*n,char*t){write_file((u8*)n,(u8*)t,length((u8*)t));}
static u64 escs,esc_from; static u64 esc_later(u64 a,u64 to,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){static u64 given;if(!escs){given=0;esc_from=0;}if(++escs<6)return 1;u64 t=ticks()/ticks_ms;if(!esc_from)esc_from=t;u64 at=given?400+given*100:0;if(given>14||t-esc_from<at)return 1;given++;put16(to,23);put16(to+2,0);return 0;}      // (Esc held: once, then its repeating)
static u64 walls_test(void){
 desk=(u8*)take(8192);fill(desk,0,8192);
#ifndef PIC
 B[40]=(u64)nokey;      // (no picture card in this test: "it isn't there")
#endif
 put_file("mantle\\rooms\\good.txt","# mine\r\ndisk linux\r\n  memory   \r\nmemory 32\ninternet yes\nshared pictures\r\nsound yes\nthrow away afterwards no\nvirus room no\nmake coffee yes\n");
 want(may_read((u8*)"good")&&may_internet()&&may_sound()&&may_shared()&&same(may_shared(),(u8*)"pictures")&&may_memory()==32&&same(may_disk(),(u8*)"linux")&&!may_throw()&&!may_virus(),"a good file gives what it says");
 put_file("mantle\\rooms\\bad.txt","internet yes\ninternet no\ninternet yes\nsound YES\nshared ..\\saves\nshared pictures\nmemory 99999999999999999999\ndisk ..\\..\\token\nthrow away afterwards perhaps\n\001\002\377\ninternetyes");
 want(may_read((u8*)"bad")&&!may_internet()&&!may_sound()&&!may_shared()&&!may_memory()&&!may_disk()[0]&&may_throw(),"broken and doubtful lines mean no");
 want(!may_read((u8*)"nobody")&&!may_internet()&&!may_shared(),"no file: nothing is allowed"); want(!may_read((u8*)"..\\token")&&!may_read((u8*)"")&&!may_read((u8*)"a..b"),"names that lead elsewhere are refused");
 may_read((u8*)"good"); want(may_write((u8*)"copy")&&may_read((u8*)"copy")&&may_internet()&&may_memory()==32&&same(may_shared(),(u8*)"pictures"),"written, and read again: the same"); want(may_list()==3,"three rooms on the list");
 may_read((u8*)"good"); watch_start(); if(!typing_start())return 0; room_run(50); room_pause(); want(may_internet()&&save_room(),"a room with rights, saved");
 put_file("mantle\\rooms\\good.txt","internet no\nshared pictures\nsound yes\nmemory 32\n"); want(load_room()&&!may_internet()&&may_sound()&&may_shared(),"after its file says no internet, its save has lost it too");
 put_file("mantle\\rooms\\good.txt","internet yes\nshared other\nmemory 8\n"); want(!load_room(),"less memory now than the save needs: refused"); put_file("mantle\\rooms\\good.txt","internet yes\nshared other\nmemory 16\n"); want(load_room()&&!may_shared()&&may_internet(),"another shared folder now: it gets neither"); room_wake(); room_end();
 put_file("mantle\\rooms\\v.txt","internet yes\nshared pictures\nsound yes\nvirus room yes\n"); may_read((u8*)"v"); want(may_virus()&&may_throw()&&!may_internet()&&!may_shared()&&!may_sound(),"a virus room gets nothing, whatever else its file says");
 want(checker_run(),"the checker ran in it"); u64 at=room_at; u8*disk=0; (void)disk; room_end(); u64 n=0; for(u64 i=0;i<ROOM_16;i+=8)if(get64(at+i))n++; want(!n,"its memory is empty afterwards"); u8*rep=read_file(may_report_name); want(rep&&has_word(rep,file_size,(u8*)"room maker"),"its report is there"); may_default();
 // through the front door: a room to throw away, its disk from the settings, and Esc (pressed after a while) must leave nothing waiting
 put_file("mantle\\disks\\rest.img",""); {static u8 s[65536]; s[0]=0xf4; s[1]=0xeb; s[2]=0xfd; s[510]=0x55; s[511]=0xaa; write_file((u8*)"mantle\\disks\\rest.img",s,65536);}
 put_file("mantle\\rooms\\t.txt","disk rest.img\nmemory 8\nthrow away afterwards yes\n"); may_read((u8*)"t"); K[1]=(u64)esc_later; u64 w=room_session(0,may_disk(),2); want(!w&&!room_note&&!room_at,"Esc in a room to throw away: nothing waits");
 put_file("mantle\\rooms\\t.txt","disk rest.img\nmemory 8\ninternet yes\n"); may_read((u8*)"t"); escs=0; w=room_session(0,(u8*)"rest.img",2); want(w&&room_size==8388608&&may_internet(),"Esc in an ordinary one: it waits, with the memory its file says"); may_default(); want(room_session(w,(u8*)"rest.img",2)==w&&may_internet(),"the same disk without settings is another room: it isn't given that one");
 put_file("mantle\\rooms\\t.txt","disk rest.img\nmemory 8\n"); may_read((u8*)"t"); escs=0; w=room_session(w,(u8*)"rest.img",2); want(w&&!may_internet(),"it waited, and its file changed: it lost that right"); K[1]=(u64)nokey; room_end_waiting(); may_default();
 // a room that does nothing but restart: Esc still brings you out (until 2 January 2027 no key was ever looked at in such a room)
 {static u8 s[65536]; s[0]=0xb0; s[1]=0xfe; s[2]=0xe6; s[3]=0x64; s[4]=0xeb; s[5]=0xfe; s[510]=0x55; s[511]=0xaa; write_file((u8*)"mantle\\disks\\again.img",s,65536);}
 put_file("mantle\\rooms\\t.txt","disk again.img\nmemory 8\n"); may_read((u8*)"t"); K[1]=(u64)esc_later; escs=0; u64 t9=ticks(); w=room_session(0,may_disk(),2); t9=(ticks()-t9)/ticks_ms; want(w&&restarts>20&&t9<9000,"a room that only restarts, for ever: Esc held brings you out"); show_number(restarts); show((u8*)" restarts\n"); K[1]=(u64)nokey; if(w)room_end_waiting(); may_default();
 // a room that goes out by your word ("mantle net"): its save, loaded later, doesn't; back to it from the same room (F9): it still may
 put64((u64)may_next+MA_INTERNET,1); if(!typing_start())return 0; may_default(); room_run(300); type_in((u8*)"before"); room_pause(); want(may_internet()&&save_room(),"mantle net: it may go out, and is saved"); want(load_room()&&may_internet(),"F9 in that room: it still may"); room_end_waiting();
 want(load_room()&&!may_internet(),"the same save, loaded without that room: a file alone gives no right"); room_end_waiting();
 // a virus room in between: everything it had is wiped, and the save from before still starts
 may_read((u8*)"v"); u64 made=room_make(ROOM_16,typing_program,300)&&disk_put((u8*)"rest.img"); may_default(); want(made&&may_virus()&&!save_room(),"a virus room can't be saved"); u64 a1=room_at,a2=disk_(D_AT),a3=extra(0); fill((u8*)a1,0x77,ROOM_16); fill((u8*)a2,0x77,65536); fill((u8*)a3,0x77,EXTRA_SIZE/2); room_end();
 n=0; for(u64 i=0;i<ROOM_16;i+=8)n+=get64(a1+i)!=0; for(u64 i=0;i<65536;i+=8)n+=get64(a2+i)!=0; for(u64 i=0;i<EXTRA_SIZE;i+=8)n+=get64(a3+i)!=0; want(!n&&!room_note,"its memory, its disk and its parts are empty afterwards");
 want(load_room()&&room_wake(),"and the save from before still loads"); room_run(200); type_in((u8*)" after"); want(on_screen((u8*)"before after"),"... and goes on where it was"); room_end();
 // a shared folder: what one room writes, is in the file; a room whose settings don't name it, doesn't get it
 shared_new((u8*)"box",9); put_file("mantle\\rooms\\s.txt","shared box\nminutes 1\nmemory 16\ndisk rest.img\n"); may_read((u8*)"s"); made=disk_start((u8*)"rest.img"); may_default(); u64 where=drive_(DRIVE_SHARED,D_AT); want(made&&where,"its settings name a shared folder: it's there");
 {ide_out(0x1f6,0xf0,1);ide_out(0x1f2,1,1);ide_out(0x1f3,100,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f7,0x30,1);for(u64 i=0;i<128;i++)ide_out(0x1f0,0x476f6c65,4);} room_pause(); room_end_waiting(); u8*sf=read_file(shared_path((u8*)"box")); want(sf&&get32((u64)sf+51200)==0x476f6c65,"what it wrote is in the shared folder's file"); give(sf);
 made=disk_start((u8*)"rest.img"); want(made&&!drive_(DRIVE_SHARED,D_AT)&&!shared_put((u8*)"box",0),"a room without that line: it isn't there, and can't be put in"); room_end();
 // the second wall: only the room whose settings say so gets it; its save keeps it, also when the file says no today; "not clear" is a yes
 {u64 was=second_always; second_always=0; u64 h=hatch_asked[ASK_KEY]; put_file("mantle\\rooms\\w.txt","disk rest.img\nmemory 16\n"); may_read((u8*)"w"); want(!next_is(MA_SECOND)&&typing_start()&&!second_at,"a room whose settings don't name the second wall: there's none"); room_run(200); want(hatch_asked[ASK_KEY]==h,"and nothing goes through its hatch"); room_end();
 put_file("mantle\\rooms\\w.txt","disk rest.img\nmemory 16\nsecond wall yes\n"); may_read((u8*)"w"); made=typing_start(); may_default(); want(made&&second_at&&may_second(),"second wall yes: it stands"); room_run(300); want(hatch_asked[ASK_KEY]>h+2&&on_screen((u8*)"Golem is its BIOS"),"the room runs, and Mantle asks through the hatch"); room_pause(); want(!second_at&&save_room(),"it stands still: saved");
 put_file("mantle\\rooms\\w.txt","disk rest.img\nmemory 16\nsecond wall no\n"); want(load_room()&&may_second()&&room_wake()&&second_at,"its file says no today: its save keeps the wall all the same"); type_in((u8*)"more"); want(on_screen((u8*)"more"),"and it goes on"); room_end();
 // a new room has the whole wall, unasked: one with settings (mantle may new) and one without (mantle room). Switched off in its file, its next start is without
 may_default(); may_command((u8*)" new fresh rest.img"); h=hatch_asked[ASK_KEY]; may_read((u8*)"fresh"); made=typing_start(); may_default(); want(made&&second_at&&second_full&&may_second()==2,"mantle may new: the whole second wall stands, unasked"); room_run(300); want(hatch_asked[ASK_KEY]>h+2&&on_screen((u8*)"Golem is its BIOS"),"and the room runs behind it"); room_end();
 may_set((u8*)"fresh",(u8*)"second wall",(u8*)"no"); may_read((u8*)"fresh"); made=typing_start(); may_default(); want(made&&!second_at&&!may_second(),"switched off in its settings: its next start is without"); room_end();
 K[1]=(u64)esc_later; escs=0; h=hatch_asked[ASK_KEY]; w=room_session(0,(u8*)"",0); want(w&&may_second()==2&&hatch_asked[ASK_KEY]>h,"a new room without settings: the whole wall too"); K[1]=(u64)nokey; if(w)room_end_waiting();
 may_default(); may_line((u8*)"second wall perhaps"); want(next_is(MA_SECOND),"not clear: it stands"); may_default(); second_always=was;}
 // its minutes
 may_read((u8*)"s"); K[1]=(u64)nokey; u64 t0=ticks(); w=room_session(0,(u8*)"rest.img",2); t0=(ticks()-t0)/ticks_ms/1000; want(w&&t0>=60&&t0<75,"after its one minute it stands still by itself"); show((u8*)"        seconds: "); show_number(t0); show((u8*)"\n"); if(w)room_end_waiting(); may_default();
 lie_test(); u64 l=lies_bad<=!may(N_STOPS,27); /* (Bochs has no "wake me after one step": one lie is seen) */ virus_points(); return ok_all&&l;}
// WHAT=11: rooms by their names (mantle/making/go.c): Esc writes the last moment, the PC is "switched off", and GO ON brings it back; another room waits: save it, or throw it away; a new disk is made; the pendrive is pulled out
static u64 go_test(void){desk=(u8*)take(8192);fill(desk,0,8192); u64 w=0;
#ifndef PIC
 B[40]=(u64)nokey;
#endif
 {static u8 s[65536]; s[0]=0xf4; s[1]=0xeb; s[2]=0xfd; s[510]=0x55; s[511]=0xaa; write_file((u8*)"mantle\\disks\\rest.img",s,65536);}
 put_file("mantle\\rooms\\a.txt","disk rest.img\nmemory 8\n"); put_file("mantle\\rooms\\b.txt","disk rest.img\nmemory 8\ndisk stays yes\n"); put_file("mantle\\rooms\\c.txt","disk c.img\nmemory 8\nnew disk 2\ndisk stays yes\n");
 K[1]=(u64)esc_later;
#define GO_(x) (escs=0,big_waits=w,go_words(w,(u8*)(x),&w),w)
 want(GO_("go a")&&get64(room_note+NOTE_KEPT)&&last_there((u8*)"a"),"START, then Esc: it waits, and its last moment is on the pendrive");
 want(GO_("go")&&same(may_name(),(u8*)"a"),"GO ON: back into it, and out again"); put64(room_at+0x300000,0x1234567); put64(room_note+NOTE_KEPT,0); GO_("keep"); want(get64(room_note+NOTE_KEPT)&&keep_wrote<200000,"something changed, and it was kept again: only little was written"); show_number(keep_wrote);
 memory_wipe();note_wipe();w=0; want(GO_("go")&&same(may_name(),(u8*)"a")&&get64(room_at+0x300000)==0x1234567,"the PC was off: GO ON finds it by itself, exactly as it was");
 u64 was=w; want(GO_("go b")==was&&same(may_name(),(u8*)"a"),"into another room: it asks first, and nothing happened"); want(GO_("go save b")&&same(may_name(),(u8*)"b")&&last_there((u8*)"a"),"save the one, and into the other");
 {u8 p[512];fill(p,0x5a,512);want(drive_in(DRIVE_DISK,20480,p,512),"b writes onto its disk, which stays");} want(GO_("go throw a")&&same(may_name(),(u8*)"a")&&!last_there((u8*)"b")&&get64(room_at+0x300000)==0x1234567,"throw b away, and back into a, whose disk has changed since: it still fits");
 {u8*f=read_file((u8*)"mantle\\disks\\rest.img");want(f&&get64((u64)f+20480)==0x5a5a5a5a5a5a5a5a,"what b wrote is on the disk");give(f);} {u8 q[8];want(drive_out(DRIVE_DISK,20480,q,8)&&!get64((u64)q),"but a sees its disk as it was in its last moment");}
 want(!GO_("throw a")&&!room_note&&!last_there((u8*)"a"),"THROW AWAY: nothing waits, and its last moment is gone"); want(!GO_("go"),"GO ON without any room: says so");
 want(GO_("go c")&&exists((u8*)"mantle\\disks\\c.img")&&exists((u8*)"mantle\\disks\\c.img.size")&&disk_(D_SIZE)==(u64)2<<30,"a new room: its own disk of 2 GB was made");
 K[1]=(u64)nokey; put64((u64)desk+DESK_HURRY,1); want(GO_("go")&&get64((u64)desk+DESK_HURRY)==2&&last_there((u8*)"c"),"the pendrive is pulled out: it stands still at once, and is saved"); put64((u64)desk+DESK_HURRY,0);
 want(!GO_("throw c")&&!last_there((u8*)"c"),"away with it"); return ok_all;}
// WHAT=5 with linux.bin: Linux in a room with settings of its own; and its save after the PC was switched off and on, when it measures its own speed a little differently
static u64 typed_(char*cmd,char*see,u64 ms){type_in((u8*)cmd);type_in((u8*)"\r");for(u64 i=0;i<ms/200;i++){room_run(200);if(on_screen((u8*)see))return 1;}show_screen();return 0;}
static u64 linux_may(void){
 watch_start(); shared_new((u8*)"box",9); put_file("mantle\\rooms\\l.txt","disk linux\nmemory 40\nletters only yes\nhide the date yes\ndisk read only yes\nshared box\n"); want(may_read((u8*)"l")&&same(may_disk(),(u8*)"linux"),"the settings are read");
 if(!disk_start(may_disk())){room_end();return 0;} may_default(); want(room_size==40*1048576&&drive_(DRIVE_SHARED,D_AT)&&may_not_write()&&may_not_draw(),"40 MB, its shared folder, and the promises"); for(u64 i=0;i<600&&!linux_said((u8*)"LINUX IS UP");i++)room_run(100);
 want(linux_said((u8*)"LINUX IS UP"),"Linux is up"); room_run(800); want(typed_("date","2020",4000),"it believes that it's 2020"); want(typed_("clear; free -m; a=kept",  "Mem:",4000),"it has less memory"); show_screen();
 room_pause(); want(save_room(),"saved"); room_end(); u64 real=ticks_ms; ticks_ms=ticks_ms*101/100; u64 in_=load_room(); ticks_ms=real; want(in_,"the PC was switched off and on, and counts a little faster: the save is loaded"); if(!in_||!room_wake())return 0;
 want(may_not_write()&&may_not_draw()&&may_not_date()&&!may_internet()&&drive_(DRIVE_SHARED,D_AT),"its settings came along"); want(typed_("clear; echo $a$((40+2))","kept42",4000),"and it goes on where it was"); room_pause();
 put_file("mantle\\rooms\\l.txt","disk linux\nmemory 40\n"); may_again(); want(!drive_(DRIVE_SHARED,D_AT)&&may_not_date(),"its file changed while it waited: the shared folder is unplugged, the promises stay"); if(!room_wake())return 0; want(typed_("clear; echo o$((1+1))n","o2n",4000),"it goes on without it");
 room_end(); return ok_all;}
// WHAT=6 with linux.bin: the clock chip: a PC's clock that says 24 December 2026 (and is asked how often), a room that may not know it, and Linux's own driver: set, alarm, save, an hour later
static u64 pc_hour,pc_asked;
static u64 pc_clock(u64 t,u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j){pc_asked++;fill((u8*)t,0,16);put16(t,2026);u8*p=(u8*)t;p[2]=12;p[3]=24;p[4]=8+pc_hour;p[5]=30+pc_hour;return 0;}
static u64 linux_clock(void){
 watch_start(); if(room_make(A_ROOM,tries,0)){bios_there();want(clock_says(9)==0x26&&clock_says(8)==0x12&&clock_says(4)==8,"a room gets the PC's date");room_pause();put64(extra(X_MAY)+MA_NO_DATE,1);u64 n=pc_asked;want(room_wake()&&clock_says(9)==0x20&&clock_says(8)==1&&pc_asked==n,"then it may not know it any more: 2020, and the PC's clock isn't even asked");room_end();}
 put64((u64)may_next+MA_NO_DATE,1); u64 n=pc_asked; if(room_make(A_ROOM,tries,0)){may_default();bios_there();room_run(1000);bios_switch_on();want(clock_says(9)==0x20&&pc_asked==n,"a new room with \"hide the date\", also after a restart: 2020, never asked");room_end();} may_default();
 if(!linux_start()){room_end();return 0;} for(u64 i=0;i<900&&!linux_said((u8*)"LINUX IS UP");i++)room_run(100); want(linux_said((u8*)"LINUX IS UP"),"Linux is up"); room_run(800);
 want(typed_("clear; dmesg | grep -i rtc; date","2026",4000),"it knows the PC's date"); show_screen();
 want(typed_("clear; date -s 2031.12.31-10:00:00; hwclock -w; hwclock; echo r$?","r0",9000),"it sets the chip"); show_screen(); want(clock_says(9)==0x31&&clock_says(4)==0x10,"the chip says 2031");
 type_in((u8*)"echo f0VMRgIBAQAAAAAAAAAAAAIAPgABAAAAeABAAAAA >>/tmp/b\r");room_run(500);type_in((u8*)"echo AABAAAAAAAAAAAAAAAAAAAAAAAAAAEAAOAABAAAA >>/tmp/b\r");room_run(500);type_in((u8*)"echo AAAAAAEAAAAFAAAAAAAAAAAAAAAAAEAAAAAAAAAA >>/tmp/b\r");room_run(500);type_in((u8*)"echo QAAAAAAAvQAAAAAAAAC9AAAAAAAAAAAQAAAAAAAA >>/tmp/b\r");room_run(500);type_in((u8*)"echo sAK/swBAAA8Fk2oQWInfvgNwAAAPBYXAeBtqA10x >>/tmp/b\r");room_run(500);type_in((u8*)"echo wInfUEiJ5moIWg8Fg/gIdQb/zXXqMcCXajxYDwUv >>/tmp/b\r");room_run(500);type_in((u8*)"echo ZGV2L3J0YzAA >>/tmp/b\r");room_run(500);
 want(typed_("clear; base64 -d /tmp/b >/tmp/a; chmod +x /tmp/a; time /tmp/a; echo r$?; grep rtc0 /proc/interrupts","r0",20000),"its driver was called each second, three times (mantle/tries/rtc.asm)"); room_run(600); show_screen();
 want(typed_("clear; cd /sys/class/rtc/rtc0; cat name max_user_freq; cat since_epoch; echo r$?","r0",4000),"the driver's folder"); show_screen();
 room_pause(); want(save_room(),"saved"); room_end(); pc_hour=1; want(load_room()&&room_wake(),"loaded, one hour later"); want(clock_says(9)==0x31&&clock_says(4)==0x11,"the chip kept the room's date, and knows that an hour went by");
 want(typed_("clear; hwclock; echo r$?","r0",9000),"Linux reads it"); show_screen(); room_end(); return ok_all;}
// WHAT=7: the old loudspeaker: a room sets the tone with its own orders at the ports 43, 42 and 61, and a stand-in for Golem writes down what it's told to play (nothing sounds here).
// The room waits for a number at 600 (hex): the counter's value, and from bit 16 on what goes to port 61. In assembler:  l: mov eax,[0x600]; test eax,eax; jz l; mov dword [0x600],0; mov ebx,eax; mov al,0xb6;
// out 0x43,al; mov al,bl; out 0x42,al; mov al,bh; out 0x42,al; shr ebx,16; mov al,bl; out 0x61,al; jmp l
static u8 beeps[42]={161,0,6,0,0,133,192,116,247,199,5,0,6,0,0,0,0,0,0,137,195,176,182,230,67,136,216,230,66,136,248,230,66,193,235,16,136,216,230,97,235,214};
static u64 b_calls,b_sleeps,b_other,b_pitch,b_no; static u64 b_golem(u64 h,u64 n,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){u64 w=get64(n);if(h!=CARRY)b_other++;else if(w==4){b_calls++;b_pitch=get64(n+8);return !b_no;}else if(w==5){b_sleeps++;b_pitch=0;return 1;}else b_other++;return 0;}
static void beep_(u64 count,u64 gate){put32(room_at+0x600,count|gate<<16);room_run(200);}
static u64 b_esc(u64 a,u64 to,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){put16(to,23);put16(to+2,0);return 0;}
static u64 beep_room(char*sets){b_calls=b_sleeps=b_other=b_pitch=0;put_file("mantle\\rooms\\b.txt",sets);may_read((u8*)"b");u64 r=room_make(ROOM_16,beeps,sizeof beeps);may_default();return r;}
static u64 beeps_test(void){
 watch_start(); door_golem=(u64)b_golem;
 want(beep_room("disk linux\n"),"a room that says nothing about sound"); beep_(2711,3); want((chip(C_GATE)&3)==3&&chip(C_BEATS+B_SIZE+B_COUNT)==2711,"it switched its loudspeaker on, 440 times a second"); room_pause(); want(room_wake(),"stood still, and goes on"); beep_(1000,3); room_end(); want(!b_calls&&!b_sleeps&&!b_other,"sound isn't allowed: Golem was never called");
 want(beep_room("sound no\n"),"sound no"); beep_(2711,3); room_end(); want(!b_calls&&!b_sleeps&&!b_other,"never called");
 want(beep_room("sound yes\nvirus room yes\n"),"sound yes in a virus room"); beep_(2711,3); room_end(); want(!b_calls&&!b_sleeps&&!b_other,"never called");
 want(beep_room("sound yes\n"),"sound yes"); room_run(200); want(!b_calls,"silent so far, so nobody was called"); beep_(2711,3); want(b_pitch==440&&b_calls==1,"440"); room_run(300); want(b_calls==1,"the same tone isn't told again"); beep_(1193,3); want(b_pitch==1000&&b_calls==2,"1000");
 beep_(1193,1); want(!b_pitch&&b_calls==3,"its loudspeaker off: silence"); beep_(1193,3); want(b_pitch==1000,"on again"); beep_(1193,2); want(!b_pitch,"its counter off: silence");
 beep_(29830,3); want(b_pitch==0,"39 a second: too low, silence"); beep_(29829,3); want(b_pitch==40,"40"); beep_(148,3); want(b_pitch==0,"8062: too high, silence"); beep_(150,3); want(b_pitch==7954,"7954");
 {u64 v=0;for(u64 i=0;i<32;i++){port_out(0xcf8,0x80000000|i<<11|8,4);u64 k=port_in(0xcfc,4);if((k&0xffffffff)!=0xffffffff&&(k>>24&255)==4)v=1;}want(!v,"in the room's list of parts there's no sound chip");}
 u64 s=b_sleeps; room_pause(); want(b_sleeps==s+1&&!b_pitch,"it stands still: the sound chip may sleep"); want(save_room()&&room_wake(),"saved, and it goes on"); room_run(200); want(b_pitch==7954,"... and its tone too");
 K[1]=(u64)b_esc; s=b_sleeps; room_run(500); K[1]=(u64)nokey; want(ended==E_YOU&&b_sleeps==s+1&&!b_pitch,"Esc: silent at once"); room_run(200); want(b_pitch==7954,"on again"); room_end(); want(!b_pitch&&b_sleeps==s+2,"thrown away: silent");
 put_file("mantle\\rooms\\b.txt","sound no\n"); b_calls=0; want(load_room()&&!may_sound()&&room_wake(),"its file says no now: the older save has lost it too"); room_run(300); room_end(); want(!b_calls,"never called");
 b_no=1; want(beep_room("sound yes\n"),"a Golem that can't play"); beep_(2711,3); beep_(1193,3); beep_(1000,3); want(b_calls==1,"asked once, and not again and again"); room_end(); b_no=0;
 door_golem=0; want(beep_room("sound yes\n"),"an older Golem"); beep_(2711,3); room_end(); want(!b_calls&&!b_other,"nothing happens"); return ok_all;}
#ifndef MEASURE
#define MEASURE 0
#endif
#ifndef ROOMS
#define ROOMS 200
#endif
#ifdef DISKS
#include "drives.c"
#endif
#ifdef NET
#include "world.c"
#endif
#ifdef HEAR
#include "heard.c"
#endif
#ifdef HEAVY
#include "heavy.c"
#endif
#ifdef REALKEYS
#include "realkeys.c"
#endif
// OWN="room test" run.sh ...: the whole Mantle as Golem's own compiler makes it (that's what "build" does on the laptop), started as Golem starts it: with these words on the desk. It lies in front of the disk's file.
// It's opened three times, and after each time the memory that wasn't given back is counted. The number must stay the same.
#ifdef OWN
static u64 me_[16], volume_[4], desk_[1100], mode_[4];
static u64 handle_(u64 h,u64 name,u64 to,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){if(same_bytes((u8*)name,name_loaded_image,16))put64(to,(u64)me_);else if(same_bytes((u8*)name,name_file_system,16))put64(to,(u64)volume_);else return 14;return 0;}
static u64 volume_open(u64 v,u64 to,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){put64(to,(u64)root_);return 0;}
static u64 how_big(u64 s,u64 m,u64 w,u64 h,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){put64(w,170);put64(h,40);return 0;}
static u64 borrowed(void){u64 n=0;for(u64 i=0;i<mems;i++)if(!mem_free[i])n+=mem_n[i];return n;}
#ifdef CHIP
// CHIP=1 (test/rooms/danger.sh): the whole of danger mode (danger.c), typed on by OWN: letters, and ~ = Enter, ^ = F12, { = F5, } = F9, | = F10, ` = wait about a second of the pretend PC's time
static u8*ck=(u8*)OWN; static u64 ck_until; static u64 one_handle[1];
static u64 ck_key(u64 a,u64 k,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){
 if(host_beats<ck_until||!*ck)return 1; u8 x=*ck++; ck_until=host_beats+4; if(x=='`'){ck_until=host_beats+73;return 1;}
 u64 s=0; if(x=='^')s=22; if(x=='{')s=15; if(x=='}')s=19; if(x=='|')s=20; put16(k,s); put16(k+2,s?0:x=='~'?13:x); return 0;}
// (this pretend firmware makes new memory without end: here it stops where the disk's file begins)
static u64 ck_pool(u64 kind,u64 n,u64 at,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){n=(n+4095)/4096;if(mem_find(n)>=mems&&heap+n*4096>0x24000000)return 9;put64(at,mem_take(n));return 0;}
static u64 ck_disks(u64 how,u64 name,u64 c,u64 count,u64 all,u64 f,u64 g,u64 h,u64 i,u64 j){put64(count,1);u64 p=mem_take(1);put64(p,1);put64(all,p);return 0;}
static u64 ck_off(u64 kind,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){show((u8*)"\nTHE PC IS OFF ");show_number(kind);
 u64 left=0; for(u64 q=0;q<mems;q++)if(mem_free[q])for(u64 o=0;o<mem_n[q]*4096;o+=8)if(get64(mem_at[q]+o)&&*(u8*)(mem_at[q]+o)=='S'&&same_bytes((u8*)mem_at[q]+o,(u8*)"SECRETSE",8))left++;
 show((u8*)", marks left in free memory: ");show_number(left);show((u8*)"\nEND\n");for(u8*t=(u8*)"Shutdown";*t;t++)outb(0x8900,*t);for(;;)__asm__ volatile("hlt");}
#endif
static u64 own_test(void){
 u8*p=F[0].p; u64 h=(u64)p+get32((u64)p+60), size=get32(h+80); F[0].p+=786432; F[0].size-=786432; if(!F[0].size)F[0].there=0;
 u64 m=mem_take(size/4096+1);
 B[19]=(u64)handle_; volume_[1]=(u64)volume_open; root_[2]=(u64)fclose_; C[3]=(u64)how_big; C[9]=(u64)mode_; me_[3]=1; put32((u64)me_+48,8192); me_[7]=(u64)desk_; me_[8]=m;
#ifdef CHIP
 K[1]=(u64)ck_key; B[8]=(u64)ck_pool; B[40]=(u64)nokey; B[39]=(u64)ck_disks; R[13]=(u64)ck_off; {u8*z=(u8*)mem_take(256);for(u64 i=0;i<1048576;i+=8)copy(z+i,(u8*)"SECRETSE",8);mem_give((u64)z);}
 {u64 q=1;while(F[q].there)q++;u8*c=(u8*)mem_take(193);copy(c,p,786432);copy(c+786432,(u8*)"GOLEMEND",8);put64((u64)c+786440,786432);put64((u64)c+786448,0);put64((u64)c+786456,all_marks(c,786456));u8*n=(u8*)"EFI\\BOOT\\BOOTX64.EFI";copy((u8*)F[q].n,n,length(n)+1);F[q].p=c;F[q].size=786464;F[q].there=1;}
#endif
 for(int k=0;k<3;k++){
  fill((u8*)m,0,size); copy((u8*)m,p,get32(h+84)); for(u64 i=0;i<get16(h+6);i++){u64 s=h+24+get16(h+20)+i*40;copy((u8*)m+get32(s+12),p+get32(s+20),get32(s+16));}
  fill((u8*)desk_,0,8800); copy((u8*)desk_,(u8*)"NEEDLE-1",8); copy((u8*)desk_+64,(u8*)OWN,length((u8*)OWN)+1); put64((u64)desk_+56,SAY_HERE);
  u64 was=borrowed(); firmware_function go=(firmware_function)(m+get32(h+40)); u64 r=go(7,(u64)T,0,0,0,0,0,0,0,0);
  show((u8*)"OWN: answer ");show_number(r);show((u8*)"\n"); u8*t=(u8*)get64((u64)desk_+56); if(t&&(u64)t!=SAY_HERE){show(t);give(t);}
  show((u8*)"OWN: pages not given back: ");show_number(borrowed()-was);show((u8*)"\n");
 }
 return 1;}
#endif
static u64 me_row[16];
void fake_start(void){ if(small_side)small_begins(); outb(0x3fb,3); me_row[8]=0x200000; me=(u64)me_row;
 for(u64 i=0;i<256;i++){u64 f=(u64)(i==32?irq:oops); idt[i*2]=(f&0xffff)|24<<16|0x8e0000000000|(f>>16&0xffff)<<48; idt[i*2+1]=f>>32;}
 struct{unsigned short n;u64 a;}__attribute__((packed)) d={4095,(u64)idt}; __asm__ volatile("lidt %0"::"m"(d));
 outb(0x20,0x11);outb(0xa0,0x11);outb(0x21,32);outb(0xa1,40);outb(0x21,4);outb(0xa1,2);outb(0x21,1);outb(0xa1,1);outb(0x21,0xfe);outb(0xa1,0xff);
 outb(0x43,0x34);outb(0x40,0);outb(0x40,0x40);
 __asm__ volatile("sti");
 C[1]=(u64)out; for(int i=2;i<9;i++)C[i]=(u64)yes_; C[9]=(u64)M; K[1]=(u64)nokey;
 for(int i=0;i<64;i++)B[i]=(u64)yes_; B[5]=(u64)pages;B[8]=(u64)pool;B[6]=(u64)pages_back;B[9]=(u64)pool_back;B[31]=(u64)stall; if(WHAT==12||WHAT==13)B[32]=(u64)watchdog; 
 R[3]=(u64)yes_; T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;
 root_[1]=(u64)fopen_; root=(u64)root_; ears=0;
#ifdef PIC
 G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);B[40]=(u64)find_;
#endif
#ifdef HOLD
 K[1]=(u64)holdkey;
#endif
 u64 a; __asm__("mov %%cr4,%0":"=r"(a));
#ifdef OWN
 if(linux_in())own_test();else
#endif
#ifdef HEAVY
 {u64 r=heavy_test(); show((u8*)"HEAVY "); show_number(r); show((u8*)"\n"); goto over;}
#endif
#ifdef PIC
 if(ATTACK){said=take(SAID_ROOM+8); orders_start(); look(); u64 r=pic_attack(ATTACK); show((u8*)"\nPICTURES "); show_number(r); show((u8*)"\n");} else
#endif
#ifdef REALKEYS
 {said=take(SAID_ROOM+8);orders_start();look();u64 r=rk_all();show((u8*)"HOLD ");show_number(r);show((u8*)"\n");goto over;}
#endif
#ifdef HEAR
 if(linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); u64 r=hear_test(); show((u8*)"SOUND "); show_number(r); show((u8*)"\n");} else
#endif
#ifdef NET
 R[3]=(u64)w_clock; if(NET==2){said=take(SAID_ROOM+8); orders_start(); u64 r=net_attack(ATTACK+1,ROOMS); show((u8*)"NET "); show_number(r); show((u8*)"\n");} else
 if(NET==6){said=take(SAID_ROOM+8); orders_start(); u64 r=net_line_speed(); show((u8*)"NET "); show_number(r); show((u8*)"\n");} else
 if(NET==5&&linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); u64 r=net_speed(); show((u8*)"NET "); show_number(r); show((u8*)"\n");} else
 // NET=7: a room that doesn't want to be seen (mantle/keeping/heard.c): a connection that never ends, words hidden in names, noise, restarts. Eye has to know all of it.
 if(NET==7&&linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); door_golem=(u64)world; link_most=LONG; u64 r=sly_room(); show((u8*)"NET "); show_number(r&&!strangers); show((u8*)"\n");} else
 if(NET==3&&linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); door_golem=(u64)world; link_most=LONG; u64 r=net_test(); r=shared_test()&&r; show((u8*)"NET "); show_number(r&&!strangers); show((u8*)"\n");} else
 if(linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); u64 r=net_room(1,LONG); show((u8*)"---- a room that may not ----\n"); r=net_room(0,LONG)&&r; show((u8*)"NET "); show_number(r); show((u8*)"\n");} else
#endif
 if(MEASURE){linux_in();said=take(SAID_ROOM+8);orders_start();look();if(MEGA)room_wants=(u64)MEGA<<20;u8 w[80];w[0]=0;if(MEASURE==2){add(w,(u8*)DISK);add(w,(u8*)" ");add_number(w,LONG,0);}u64 r=measure_command(w);show((u8*)"MEASURE ");show_number(r);show((u8*)"\n");} else
 if(ATTACK){said=take(SAID_ROOM+8); orders_start(); look(); u64 r; if(WHAT==3)r=walls_test(); else if(WHAT==4)r=tries_test(); else if(WHAT==7)r=beeps_test(); else if(WHAT==11)r=go_test(); else if(WHAT==8)r=seek_try(); else if(WHAT==9){B[7]=(u64)memmap_;desk=(u8*)take(8192);r=proof_all(0);} else if(WHAT==10){desk=(u8*)take(8192);r=attack_settings(ATTACK,ROOMS)&&attack_big(ATTACK,ROOMS)&&attack_broken()&&attack_wipe();} else if(WHAT==5&&linux_in())r=linux_may(); else if(WHAT==6&&linux_in()){R[3]=(u64)pc_clock;r=linux_clock();} else r=attack(ATTACK,ROOMS,WHAT); show((u8*)"ATTACK "); show_number(r); show((u8*)"\n");} else
#ifdef DISKS
{linux_in();said=take(SAID_ROOM+8);orders_start();look();{u64 r=drives_test((u8*)DISKS);show((u8*)"DISKS ");show_number(r);show((u8*)"\n");}}
#else
#ifdef PIC
 if(linux_in()){said=take(SAID_ROOM+8); orders_start(); look();
#ifdef HOLD
 u64 r=hold_test(); show((u8*)"HOLD "); show_number(r); show((u8*)"\n");
#else
 u64 r=pic_test();
#endif
 show((u8*)"PICTURES "); show_number(shots); show((u8*)"\n");} else
#endif
 if(linux_in()){said=take(SAID_ROOM+8); orders_start(); look(); u64 r; if(MEGA)room_wants=(u64)MEGA<<20; 
#ifdef UEFI
 if(1)r=uefi_test((u8*)DISK,LONG); else
#endif
 if(DISK[0])r=disk_test((u8*)DISK,LONG); else r=linux_test(); show((u8*)"LINUX "); show_number(r); show((u8*)"\n");} else {
 for(int k=0;k<2;k++){u64 r=mantle_work((u8*)""); show((u8*)"RESULT "); show_number(r); show((u8*)"\n");}
 said=take(SAID_ROOM+8); orders_start(); look(); {u64 r=room_test(); show((u8*)"ROOM "); show_number(r); show((u8*)"\n");} }
#endif
#if defined(HEAVY)||defined(REALKEYS)
 over:;
#endif
 u64 c; __asm__("mov %%cr4,%0":"=r"(c)); u64 b0=host_beats; stall(20000,0,0,0,0,0,0,0,0,0); show((u8*)"cr4 same: "); show_number(a==c); show((u8*)", clock still beats: "); show_number(host_beats>b0); show((u8*)"\nEND\n");
 for(u8*t=(u8*)"Shutdown";*t;t++)outb(0x8900,*t);      // (Bochs switches itself off at this)
 for(;;)__asm__ volatile("hlt");
}
u64 beats_dummy;
