// desk.c: the disks of rooms on Linux (desk.sh builds it). The pendrive is a folder; ask() plays the firmware. Every session of Mantle is a process of its own, so a power cut is just its end:
// at a chosen write, and then some of what wasn't flushed yet is lost (or only half there), as on a real pendrive. A file that grew without being written has rubbish in it, not zeros.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/mman.h>
typedef unsigned long long u64; typedef unsigned char u8;
enum { DO_TICKS_ = TICKS };
#define G(r,n,...) extern r g_##n(__VA_ARGS__);
G(u64,disk_put,u8*) G(u64,drive_out,u64,u64,u8*,u64) G(u64,drive_in,u64,u64,u8*,u64) G(u64,note_new,void) G(void,note_open,u64) G(u64,extra_take,void) G(void,disk_new,u8*) G(void,disk_goes_back,void) G(void,note_wipe,void) G(void,drives_rest,void) G(u64,save_room,void) G(u64,load_from,u8*) G(u8*,save_path,u8*) G(void,room_end_waiting,void) G(u64,drive_big,u64) G(u64,memory_take,u64) G(void,disks_show,void) G(u64,name_is_part,u8*) G(void,big_sweep,void) G(u64,extra,u64) G(void,may_line,u8*) G(void,may_default,void) G(u64,may_read,u8*) G(u64,may_put,void) G(u64,keep_room,u64) G(u64,load_last,u8*) G(u64,last_there,u8*) G(void,last_delete,u8*) G(u64,keep_find,u64) G(u64,exists,u8*)
extern u64 g_keep_wrote,g_last_goes,g_ticks_ms,g_orders; extern u64 g_boot,g_runtime,g_system_table,g_root,g_root_two,g_two_looked,g_me,g_room_note,g_room_at,g_room_size,g_page_text,g_ears,g_screen; extern u8 g_may_next[],g_save_name[];
void g_memcpy(u8*a,u8*b,u64 n){memcpy(a,b,n);} void*g_memset(void*a,int v,u64 n){return memset(a,v,n);}
static void noted_(char*p); static char *pen; static u64 loud, writes, cut_at, full_at=~0ull; static u64 table[80]; static unsigned dice; static u64 roll(u64 n){dice=dice*1103515245+12345;return (dice>>8)%n;}
static struct { int fd; char p[600]; int dir; DIR*d; u64 at, size0; int rw; } H[4000]; static int hs=1;
static struct { char p[600]; u64 at,n; u8*old; u64 size0; } U[200000]; static int us;              // what isn't flushed yet: where, and what was there before
static void cut(void){                                                                                // the power goes: of each file's writes since its last flush, some never arrived, but the file may be longer already: rubbish
 for(int i=us-1;i>=0;i--){int f=open(U[i].p,O_RDWR);if(f<0)continue;u64 r=roll(4);if(!U[i].old){if(r<2){u8 b[4096];memset(b,0xEE,4096);pwrite(f,b,4096,U[i].at+U[i].n-4096);pwrite(f,b,4096,U[i].at+roll(255)*4096);}}else if(r<2){pwrite(f,U[i].old,U[i].n,U[i].at);}else if(r==2)pwrite(f,U[i].old+U[i].n/2,U[i].n-U[i].n/2,U[i].at+U[i].n/2);close(f);}
 _exit(77);}
static void flush(char*p){int k=0;for(int i=0;i<us;i++)if(strcmp(U[i].p,p)==0)free(U[i].old);else U[k++]=U[i];us=k;}
static void one(void){writes++;if(writes==cut_at)cut();}
static void rubbish(int fd,u64 from,u64 to){if(to-from>(4<<20)){u8 b[4096];memset(b,0xEE,4096);pwrite(fd,b,4096,from);pwrite(fd,b,4096,to-4096);return;}u8*b=malloc(to-from);memset(b,0xEE,to-from);pwrite(fd,b,to-from,from);free(b);}
static void name_(u64 w,char*to){int i=0;for(;((unsigned short*)w)[i];i++){int c=((unsigned short*)w)[i];to[i]=c=='\\'?'/':c;}to[i]=0;}
static u64 now_, zeros_;
u64 g_ask(u64 t,u64 off,u64 a,u64 b,u64 c,u64 d,u64 e,u64 f){
 if(t==1){                                                                                            // the firmware's services
  if(off==40){u8*p=mmap(0,c*4096+8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);*(u64*)d=(u64)p;return 0;}
  if(off==48){munmap((void*)a,b*4096+8192);return 0;} if(off==64){*(u64*)c=(u64)malloc(b);return 0;} if(off==72){free((void*)a);return 0;} return 0;}
 if(t==2){if(off==24){memset((void*)a,0,16);*(unsigned short*)a=2026;((u8*)a)[2]=12;((u8*)a)[3]=24;((u8*)a)[6]=now_++%60;((u8*)a)[5]=getpid()%60;((u8*)a)[4]=getpid()/60%24;}return 0;}
 if(t==(u64)table){if(off==64&&loud){for(unsigned short*p=(void*)b;*p;p++)putchar(*p);fflush(stdout);}return 0;}
 if(t>=16&&t<16+4000){int h=t-16;typeof(H[0])*x=&H[h];
  if(off==8){char n[600],p[700];name_(c,n);sprintf(p,"%s/%s/%s",pen,h==1?"two":"one",n[0]=='/'?n+1:n);struct stat s;int is=stat(p,&s)==0;if(!is){if(!(d>>63))return 14;if(e&16){mkdir(p,0755);}else{one();int q=open(p,O_CREAT|O_RDWR,0644);if(q<0)return 14;close(q);}stat(p,&s);}
   if(hs<2)hs=2;int k=hs;for(int i=2;i<hs;i++)if(!H[i].p[0]){k=i;break;}if(k==hs)hs++;typeof(H[0])*y=&H[k];memset(y,0,sizeof *y);strcpy(y->p,p);y->dir=S_ISDIR(s.st_mode);if(y->dir)y->d=opendir(p);else y->fd=open(p,O_RDWR);y->rw=d>>1&1;*(u64*)b=16+k;return 0;}
  if(!x->p[0]&&h>1){printf("  BAD: a closed file is used\n");exit(1);}
  if(off==16){if(h<2)return 0;if(x->dir)closedir(x->d);else{flush(x->p);close(x->fd);}x->p[0]=0;return 0;}
  if(off==24){one();unlink(x->p);flush(x->p);close(x->fd);x->p[0]=0;return 0;}
  if(off==32){if(x->dir){struct dirent*q=readdir(x->d);if(!q){*(u64*)b=0;return 0;}memset((void*)c,0,80);int i=0;for(;q->d_name[i];i++)((unsigned short*)(c+80))[i]=q->d_name[i];((unsigned short*)(c+80))[i]=0;return 0;}
   struct stat s;fstat(x->fd,&s);if(x->at>s.st_size)return 7;ssize_t r=pread(x->fd,(void*)c,*(u64*)b,x->at);x->at+=r;*(u64*)b=r;return 0;}
  if(off==40){u64 n=*(u64*)b;if(!x->rw){printf("  BAD: written without leave\n");exit(1);}struct stat s;fstat(x->fd,&s);u64 z=s.st_size;if(x->at+n>0xffffffff){return 11;}if(writes>=full_at){*(u64*)b=0;return 11;}
   if(n==1048576&&!((u64*)c)[0]&&!((u64*)c)[70000]){      // (a MB of zeros: kept as a hole, or this would write gigabytes)
    if(x->at+n>z)ftruncate(x->fd,x->at+n);fallocate(x->fd,FALLOC_FL_KEEP_SIZE|FALLOC_FL_PUNCH_HOLE,x->at,n);strcpy(U[us].p,x->p);U[us].at=x->at;U[us].n=n;U[us].old=0;us++;x->at+=n;if(++zeros_%150==1)one();return 0;}
   if(x->at>z)rubbish(x->fd,z,x->at);
   u8*old=malloc(n);memset(old,0xEE,n);if(x->at<z)pread(x->fd,old,n,x->at);strcpy(U[us].p,x->p);U[us].at=x->at;U[us].n=n;U[us].old=old;us++;if(us>=199999){printf("too many\n");exit(1);}
   pwrite(x->fd,(void*)c,n,x->at);x->at+=n;one();return 0;}
  if(off==56){x->at=b;return 0;}
  if(off==64){struct stat s;stat(x->p,&s);memset((void*)d,0,80);*(u64*)(d+8)=x->dir?0:s.st_size;*(u64*)(d+72)=x->dir?16:0;*(u64*)(d+56)=s.st_mtim.tv_sec*1000+s.st_mtim.tv_nsec/1000000;char*l=strrchr(x->p,'/')+1;int i=0;for(;l[i];i++)((unsigned short*)(d+80))[i]=l[i];((unsigned short*)(d+80))[i]=0;return 0;}
  if(off==72){char p[700];strcpy(p,x->p);name_(d+80,strrchr(p,'/')+1);if(access(p,F_OK)==0)return 1;flush(x->p);rename(x->p,p);strcpy(x->p,p);noted_(p);one();return 0;}
  if(off==80){flush(x->p);return 0;}
  return 0;}
 return 1;}
// THE TRUTH: what the disk must say, sector by sector: a number for each 4 KB piece (0 = zeros)
enum { MANY=300 }; static struct shared { u64 at[MANY*3]; u64 v[MANY*3]; u64 n; u64 writes; u64 bad; u64 noted; } *S; 
static void noted_(char*p){int l=strlen(p);if(l>10&&!strcmp(p+l-10,".back.list"))S->noted=1;}
static void gen(u8*b,u64 at,u64 v){if(!v){memset(b,0,4096);return;}u64 x=at*0x9e3779b97f4a7c15ull+v;for(int i=0;i<512;i++){x^=x>>29;x*=0xbf58476d1ce4e5b9ull;((u64*)b)[i]=x;}}
static void set(u64 at,u64 v){for(u64 i=0;i<S->n;i++)if(S->at[i]==at){S->v[i]=v;return;}S->at[S->n]=at;S->v[S->n++]=v;}
static u64 val(u64 at){for(u64 i=0;i<S->n;i++)if(S->at[i]==at)return S->v[i];return 0;}
static void BAD(char*t,u64 n){printf("  BAD: %s (%llu)\n",t,n);S->bad++;}
static u64 clock_(void){static u64 n;return n+=1000;}
static void start_(int stays){g_orders=(u64)clock_-DO_TICKS_;g_ticks_ms=1000;g_boot=1;g_runtime=2;g_system_table=3;g_screen=(u64)table;table[9]=(u64)(table+20);g_root=16;g_root_two=17;g_two_looked=1;g_me=0;strcpy(H[0].p,"one");strcpy(H[1].p,"two");hs=2;H[0].dir=H[1].dir=1;g_may_default();if(stays&&!g_may_read((u8*)"w"))BAD("settings",0);g_note_new();g_extra_take();g_memory_take(0x400000);*(u64*)(g_room_note+24)=g_room_size;*(u64*)(g_room_note+16)=g_room_at;g_may_put();}
static u64 same_all(u64 size,char*what){static u8 b[4096],e[4096];u64 was=S->bad;for(u64 i=0;i<S->n;i++){if(!g_drive_out(0,S->at[i]*4096,b,4096)){BAD("can't read",S->at[i]);return 0;}gen(e,S->at[i],S->v[i]);if(memcmp(b,e,4096)){BAD(what,S->at[i]);return 0;}}
 for(int i=0;i<400;i++){u64 at=roll(size/4096);if(i<60)at=i;else if(i<120)at=size/4096-1-(i-60);else if(i<200&&S->n)at=S->at[roll(S->n)]+roll(3)-1;if(at>=size/4096)continue;if(!g_drive_out(0,at*4096,b,4096)){BAD("can't read",at);return 0;}gen(e,at,val(at));if(memcmp(b,e,4096)){BAD(what,at);return 0;}}return was==S->bad;}
static u64 spot(u64 size){u64 p=size/4096,g=0x80000000ull/4096;u64 r=roll(7);if(r==0)return roll(p);if(r==1)return roll(200);if(r==2)return p-1-roll(20);if(r==3&&p>g)return g-3+roll(6);if(r==4&&p>2*g)return 2*g-2+roll(4);if(r==5)return 1000+roll(700);return roll(8)*16%p;}
static void writes_some(u64 size,int n,u64 seed){static u8 b[4096];for(int i=0;i<n;i++){u64 at=spot(size),k=1+roll(5);for(u64 j=0;j<k&&at+j<size/4096;j++){u64 v=seed*1000+i+1;if(roll(9)==0)v=0;gen(b,at+j,v);if(!g_drive_in(0,(at+j)*4096,b,4096)){BAD("write refused",at);return;}set(at+j,v);}}}
static int nofork;
static int child(void(*go)(u64),u64 a){fflush(stdout);int p=fork();if(!p){go(a);exit(0);}int s;waitpid(p,&s,0);if(WIFSIGNALED(s))BAD("it crashed, signal",WTERMSIG(s));return WEXITSTATUS(s);}
static char file_[60]; static u64 size_; static int some_=40;
static int left(char*word){char c[800];sprintf(c,"ls %s/two/mantle/saves 2>/dev/null | grep -c -- '%s'",pen,word);FILE*f=popen(c,"r");int n=0;fscanf(f,"%d",&n);pclose(f);return n;}
static void plug(void){if(!g_disk_put((u8*)file_)){BAD("the disk can't be plugged in",0);exit(0);}if(*(u64*)(g_room_note+1536+8)!=size_)BAD("its size",*(u64*)(g_room_note+1536+8));}
static void s_look(u64 a){start_(0);plug();same_all(size_,(char*)a);g_note_wipe();}
static void s_sweep(u64 a){start_(0);g_big_sweep();}
static void s_make(u64 a){start_(0);loud=1;g_disk_new((u8*)a);loud=0;g_disk_new((u8*)a);}
static struct shared *T; // the truth before the session
static void s_stays(u64 seed){start_(1);plug();dice=seed*7+1;writes_some(size_,some_,seed);g_drives_rest();if(!same_all(size_,"in the room"))exit(0);writes=0;if(cut_at==1ull<<60)cut_at=0;u64 c=S->writes;cut_at=c;g_room_end_waiting();S->writes=writes;}
static void s_plain(u64 seed){start_(0);plug();dice=seed*7+1;writes_some(size_,some_,seed);same_all(size_,"in the room");g_room_end_waiting();}
static void s_forget(u64 seed){start_(1);plug();writes_some(size_,some_,seed);g_note_wipe();}
static void s_plugcut(u64 c){start_(0);writes=0;cut_at=c;dice=c+5;g_disk_put((u8*)file_);cut_at=0;g_note_wipe();}
static struct{struct shared k;char p[200];}*O; static void s_old(u64 a){u8 p[200];strcpy((char*)p,O->p);start_(1);if(!g_load_from(p)){BAD((char*)a,0);return;}u64 b=S->bad;static struct shared N;N=*S;*S=O->k;S->bad=b;same_all(size_,(char*)a);b=S->bad;*S=N;S->bad=b;g_note_wipe();}
static void s_save(u64 a){start_(1);plug();writes_some(size_,some_,a);if(!g_save_room()){BAD("save",0);return;}static struct shared K;K=*S;u8 p[200];strcpy((char*)p,(char*)g_save_path(g_save_name));O->k=K;strcpy(O->p,(char*)p);writes_some(size_,some_,a+1);if(!g_load_from(p)){BAD("load",0);return;}u64 b=S->bad;*S=K;S->bad=b;same_all(size_,"after going back to a save");writes_some(size_,some_,a+2);same_all(size_,"and on");
 g_room_end_waiting();static struct shared N;N=*S;start_(1);if(!g_load_from(p)){BAD("a save from before the disk changed isn't loaded",0);return;}K.bad=S->bad;*S=K;same_all(size_,"an older save, after the disk changed");writes_some(size_,some_/4,a+3);g_note_wipe();b=S->bad;*S=N;S->bad=b;}      // (it writes on, and is forgotten: the disk stays)
// THE LAST MOMENT: memory and disk of the room "w". ram_: what stands in its memory, by a number; page by page, so that only some change
static u64 ramv[1024]; static void ram_(u64 seed,int part){for(int i=0;i<1024;i++)if(part==1||(i*7+seed)%part==0){u64 v=(i+seed)%5?seed*100000+i+1:0;ramv[i]=v;gen((u8*)g_room_at+i*4096,i+777,v);}}
static u64 ram_same(u64*v){static u8 e[4096];for(int i=0;i<1024;i++){gen(e,i+777,v[i]);if(memcmp(e,(u8*)g_room_at+i*4096,4096))return 0;}return 1;}
static struct lasts{u64 ram[3][1024];struct shared disk[3];u64 kept,wrote[3],cuts;}*L;
static void L_put(int i){memcpy(L->ram[i],ramv,sizeof ramv);L->disk[i]=*S;}
// two moments, one after the other; the second is cut at write number a (0 = not at all). L->kept: how many were finished
static void s_last(u64 a){start_(1);plug();ram_(1,1);writes_some(size_,some_,81);L_put(0);writes=0;if(g_keep_room(0)!=1){BAD("the first moment isn't kept",0);return;}L->kept=1;L->wrote[0]=g_keep_wrote;
 ram_(2,9);writes_some(size_,8,82);L_put(1);writes=0;cut_at=a;u64 r=g_keep_room(0);cut_at=0;L->cuts=writes;if(r!=1){BAD("the second moment isn't kept",r);return;}L->kept=2;L->wrote[1]=g_keep_wrote;}
// somebody wrote the list of a last moment by hand: any numbers in it, and a right fingerprint. Nothing may be read or written outside, and Golem goes on
static u64 fnv(u8*p,u64 n){u64 h=0xcbf29ce484222325ull;for(u64 i=0;i<n;i++)h=(h^p[i])*0x100000001b3ull;return h;}
static void s_forge(u64 seed){char f[700];sprintf(f,"%s/two/mantle/saves/w.last",pen);int d=open(f,O_RDWR);struct stat s;fstat(d,&s);u64 n=s.st_size;u8*b=malloc(n+64);pread(d,b,n,0);dice=seed*77+5;int many=1+roll(4);
 for(int i=0;i<many;i++){u64 at,k=roll(6);if(k==0)at=16+roll(6)*8;else if(k==1)at=4096+roll(256)*8;else if(k==2)at=4096+1536+roll(60)*8;else if(k==3)at=4096+936+roll(3)*8;else at=8192+roll((n-8200)/8)*8;u64 v=roll(2)?*(u64*)(b+at)+roll(9)-4:roll(3)?(u64)roll(1<<30)<<roll(34):1ull<<roll(64);*(u64*)(b+at)=v;}
 *(u64*)(b+n-8)=fnv(b,n-8);pwrite(d,b,n,0);close(d);start_(1);u64 a=g_load_last((u8*)"w");S->noted+=a;if(a){writes_some(size_,3,1);g_keep_room(0);}else if(g_room_note){ram_(9,1);}if(g_room_note)g_drives_rest();}
static u64 disk_quiet(struct shared*w){static u8 b[4096],e[4096];for(u64 i=0;i<w->n;i++){if(!g_drive_out(0,w->at[i]*4096,b,4096))return 0;gen(e,w->at[i],w->v[i]);if(memcmp(b,e,4096))return 0;}return 1;}
// after a cut: it comes back, whole: the first moment or the second. Then it goes on, and is kept again: only a little is written, and nothing is lost
static void s_lastback(u64 a){start_(1);if(!g_load_last((u8*)"w")){BAD("the last moment doesn't come back, cut at write",a);return;}int w=-1;for(int i=0;i<2;i++)if(ram_same(L->ram[i])&&disk_quiet(&L->disk[i]))w=i;if(w<0||w<(int)L->kept-1){BAD("it isn't one of the two moments",a);return;}
 memcpy(ramv,L->ram[w],sizeof ramv);ram_(3,20);u64 b=S->bad;*S=L->disk[w];S->bad=b;writes_some(size_,5,83);L_put(2);if(g_keep_room(0)!=1){BAD("and it can't be kept again",a);return;}if(g_keep_wrote>1500000)BAD("too much was written for a small change",g_keep_wrote);}
static void s_lastthird(u64 a){start_(1);if(!g_load_last((u8*)"w"))BAD("the third moment doesn't come back",a);else if(!ram_same(L->ram[2])||!disk_quiet(&L->disk[2]))BAD("the third moment is wrong",a);}
// the room stops: its disk has it all, and the last moment is gone; cut at write a: either the moment is there and fits, or the disk has it
static void s_laststop(u64 a){start_(1);if(!g_load_last((u8*)"w")){BAD("back, to stop it",a);return;}writes=0;cut_at=a;g_last_goes=1;g_room_end_waiting();g_last_delete((u8*)"w");cut_at=0;L->cuts=writes;}
static void s_laststopped(u64 a){start_(0);plug();g_note_wipe();start_(1);if(g_last_there((u8*)"w")){if(!g_load_last((u8*)"w"))BAD("the moment is still there, but doesn't fit any more",a);else if(!ram_same(L->ram[2])||!disk_quiet(&L->disk[2]))BAD("the moment is still there, but wrong",a);}else{start_(0);plug();if(!disk_quiet(&L->disk[2]))BAD("the moment is gone, and the disk doesn't have it",a);}}
static void copy_pen(char*from,char*to){char c[900];sprintf(c,"rm -rf %s; cp -rp --sparse=always %s %s",to,from,to);system(c);}
static void raw(char*name,u64 n){char p[700];sprintf(p,"%s/two/mantle/disks/%s",pen,name);int f=open(p,O_CREAT|O_RDWR|O_TRUNC,0644);ftruncate(f,n);close(f);}
static void s_no(u64 a){start_(0);if(g_disk_put((u8*)file_))BAD((char*)a,0);}
static int cuts(char*base,char*keep,u64 seed,int step){                                            // the power cut at write number 1, 1+step ...: afterwards the disk is as before, or has everything
 struct shared before=*S,after;int n=0,olds=0,news=0;
 copy_pen(base,keep);S->writes=0;child(s_stays,seed);after=*S;u64 all=S->writes;u64 bad=S->bad;after.bad=before.bad;child(s_look,(u64)"after a whole session");
 for(u64 c=1;c<=all&&S->bad==before.bad;c+=c<12||c+25>all?1:step){copy_pen(keep,base);*S=before;S->noted=0;S->writes=c;int r=child(s_stays,seed);if(r!=77){BAD("no cut",c);break;}
  int note=S->noted;{u64 q_=S->bad;if(note){*S=after;news++;}else{*S=before;olds++;}S->bad=q_;}
  if(note&&c%3==0){child(s_plugcut,1+c%40);if(c%2)child(s_plugcut,2+c%7);}      // (cut again while it goes on)
  child(s_look,(u64)(note?"after a cut: everything must be there":"after a cut: as before"));child(s_sweep,0);if(left("back"))BAD("something is left behind",c);if(S->bad>before.bad){printf("  (cut at write %llu of %llu, note %d)\n",c,all,note);break;}n++;}
 copy_pen(keep,base);*S=before;S->writes=0;child(s_stays,seed);printf("  %s   %s: %d cuts in %llu writes: %d times as before, %d times all of it\n",S->bad==before.bad?"ok ":"BAD",file_,n,all,olds,news);return 0;}
int main(int n,char**v){if(getenv("NOFORK"))nofork=1;setvbuf(stdout,0,_IOLBF,0);pen=v[1];int seeds=atoi(v[2]);char c[900],keep[300];S=mmap(0,sizeof *S,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);sprintf(keep,"%s.keep",pen);sprintf(c,"mkdir -p %s/one/mantle %s/two/mantle/disks %s/two/mantle/saves",pen,pen,pen);system(c);sprintf(c,"mkdir %s/one/mantle/rooms;printf 'disk win.img\\ndisk stays yes\\nmemory 64\\n' >%s/one/mantle/rooms/w.txt",pen,pen);system(c);
#define SAY(t) printf("  %s   %s\n",S->bad==was?"ok ":"BAD",t);was=S->bad;
 u64 was=0; strcpy(file_,"win.img");size_=20ull<<30;child(s_make,(u64)"win 20");child(s_look,(u64)"new");SAY("a new disk of 20 GB, all zeros")
 child(s_plain,11);S->n=0;child(s_look,(u64)"a room without the setting changed the disk");if(left("now-"))BAD("changes left",0);SAY("without the setting nothing stays")
 S->n=0;child(s_forget,12);S->n=0;child(s_look,(u64)"forget");SAY("forget")
 for(int i=0;i<seeds;i++){cuts(pen,keep,20+i,17);}
 child(s_look,(u64)"everything stays");SAY("several sessions, everything stays")
 O=mmap(0,sizeof *O,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);child(s_save,40);child(s_look,(u64)"what the last room wrote");SAY("save, go back, stop; and the older save still fits afterwards")
 sprintf(c,"ls -ls %s/two/mantle/disks %s/two/mantle/saves",pen,pen);system(c);
 cuts(pen,keep,45,29);child(s_old,(u64)"an older save, after the disk changed again, with the power cut now and then");for(u64 q=0;q<3;q++)child(s_stays,46+q);child(s_old,(u64)"an older save, after five changes");child(s_look,(u64)"the disk itself");SAY("five changes later the older save still fits")
 // a full pendrive in the middle: nothing is lost
 {copy_pen(pen,keep);struct shared b=*S;S->writes=0;child(s_stays,50);u64 all=S->writes;for(u64 q=5;q<all;q+=1+all/25){copy_pen(keep,pen);*S=b;S->noted=0;S->writes=0;full_at=q;child(s_stays,50);full_at=~0ull;if(!S->noted){u64 q_=S->bad;*S=b;S->bad=q_;}child(s_look,(u64)"after a full pendrive");if(S->bad>was)break;}SAY("a full pendrive at many moments")}
 L=mmap(0,sizeof *L,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
 {copy_pen(pen,keep);struct shared b=*S;child(s_last,0);u64 all=L->cuts;printf("        the first moment wrote %llu KB, the second %llu KB, in %llu writes\n",L->wrote[0]>>10,L->wrote[1]>>10,all);int n=0;for(u64 c=1;c<=all+1&&S->bad==was;c++){copy_pen(keep,pen);*S=b;L->kept=0;child(s_last,c<=all?c:0);*S=b;child(s_lastback,c);child(s_lastthird,c);n++;}SAY("the last moment: the power cut at every write of the second one: one of the two comes back, whole, and it goes on")
 copy_pen(pen,keep);b=*S;S->noted=0;for(u64 q=0;q<400&&S->bad==b.bad;q++){copy_pen(keep,pen);child(s_forge,q);}{u64 in=S->noted;u64 q_=S->bad;*S=b;S->bad=q_;printf("        400 lists written by hand: %llu were taken, the others refused\n",in);}SAY("... and none of them did any harm")copy_pen(keep,pen);
 copy_pen(pen,keep);child(s_laststop,0);all=L->cuts;child(s_laststopped,0);if(left("last")||left("pages"))BAD("the moment is still there",0);for(u64 c=1;c<=all&&S->bad==was;c+=c<8||c+12>all?1:7){copy_pen(keep,pen);child(s_laststop,c);child(s_laststopped,c);}SAY("... the room stops, and the power is cut: the moment fits, or the disk has it all")S->n=0;}
 // small ones, one file
 {char p[700];S->n=0;S->writes=0;strcpy(file_,"small.img");size_=5<<20;raw(file_,size_);child(s_look,(u64)"small");cuts(pen,keep,60,7);strcpy(file_,"one.img");size_=3ull<<30;S->n=0;raw(file_,size_);child(s_look,(u64)"one");cuts(pen,keep,61,25);was=S->bad;}
 // files by hand
 S->n=0;strcpy(file_,"cut.img");raw("cut.img",1ull<<31);raw("cut.img.2",1ull<<31);raw("cut.img.3",700<<20);size_=(4ull<<30)+(700<<20);child(s_look,(u64)"by hand");child(s_stays,70);child(s_look,(u64)"by hand");strcpy(file_,"cd.iso");raw("cd.iso",1ull<<31);raw("cd.iso.2",1ull<<31);raw("cd.iso.3",2048*1000);size_=(4ull<<30)+2048*1000;
 {start_(0);if(!g_disk_put((u8*)file_)||*(u64*)(g_room_note+1536+320+8)!=size_)BAD("CD",0);else{u8 b[2048];if(!g_drive_out(2,size_-2048,b,2048))BAD("CD's end",0);if(g_drive_out(2,size_,b,2048))BAD("behind the CD's end",0);}g_note_wipe();}SAY("files made by hand, 4.7 GB, and a CD of 4 GB")
 S->n=0;strcpy(file_,"cut.img");raw("cut.img.2",(1ull<<31)-512);child(s_no,(u64)"a short piece in the middle was taken");sprintf(c,"rm %s/two/mantle/disks/cut.img.2",pen);system(c);child(s_no,(u64)"a missing piece was taken");strcpy(file_,"cut.img.3");child(s_no,(u64)"a piece alone was taken");strcpy(file_,"cut.img.size");child(s_no,(u64)"a size alone was taken");SAY("pieces that don't fit are refused")
 {u64 w=S->bad;start_(0);loud=1;g_disks_show();loud=0;(void)w;}
 sprintf(c,"rm -rf %s",keep);system(c);printf("DESK %d\n",!S->bad);return S->bad!=0;}
