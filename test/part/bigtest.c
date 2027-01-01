// bigtest.c: tries mantle/drives/big.c, keep.c and disk.c with the real firmware's files, on a pretend PC (QEMU): no room runs, only its disk is used, thousands of times. big.sh builds and starts it.
#include "mantle_all.c"
u64 dice_=88172645463325252ULL; static u64 rnd(void){dice_^=dice_<<13;dice_^=dice_>>7;dice_^=dice_<<17;return dice_;}
static unsigned *S,*S2; static u64 N; static u8 b[65536],e[65536];
static void gen(u8*p,u64 n,u64 seed){if(!seed){if(n%4099){fill(p,0,512);return;}seed=1;}u64 x=n*0x9e3779b97f4a7c15ULL+seed*0x100000001b3ULL;for(int i=0;i<64;i++){x^=x>>29;x*=0xbf58476d1ce4e5b9ULL;put64((u64)p+i*8,x);}}
static u64 bad_n; static void BAD(char*t,u64 n){if(bad_n++<20){show((u8*)"BAD ");show((u8*)t);show((u8*)" ");show_number(n);show((u8*)"\n");}}
static u64 reads(u64 n,u64 k){if(!drive_out(0,n*512,b,k*512)){BAD("read refused",n);return 0;}for(u64 i=0;i<k;i++){gen(e,n+i,S[n+i]);if(!same_bytes(b+i*512,e,512)){BAD("wrong sector",n+i);return 0;}}return 1;}
static u64 seed_=1; static u64 writes_(u64 n,u64 k){seed_++;for(u64 i=0;i<k;i++)gen(b+i*512,n+i,seed_);if(!drive_in(0,n*512,b,k*512))return 0;for(u64 i=0;i<k;i++)S[n+i]=(unsigned)seed_;return 1;}
static u64 spot_(void){u64 r=rnd()%4;if(r==0)return rnd()%N;if(r==1)return rnd()%200000;if(r==2)return N-1-rnd()%3000;return (rnd()%64)*(N/64)+rnd()%256;}
static void play_(u64 many,u64 w){for(u64 i=0;i<many;i++){u64 n=spot_(),k=1+rnd()%16;if(rnd()%50==0)k=128;if(n+k>N)k=N-n;if(rnd()%100<w){if(!writes_(n,k)){BAD("write refused",n);return;}}else if(!reads(n,k))return;}}
static void all_same(char*t){u64 was=bad_n;for(u64 n=0;n<N;n++)if(S[n]||n%4099==0||n%9973==0)if(!reads(n,1))break;show((u8*)(was==bad_n?"  ok    ":"  BAD   "));show((u8*)t);show((u8*)"\n");}
static u64 left_over(void){u64 f=open((u8*)"2:\\mantle\\saves",1,0,0),n=0;while(f&&next_in(f))if(ends_with(found,(u8*)".changes"))n++;close(f);return n;}
u64 test_main(u64 handle,u64 table){
 self=handle;system_table=table;boot=get64(table+96);runtime=get64(table+88);screen_join();alarm_clock(0);if(!files_start()){show_line((u8*)"no files");for(;;);}
 u8*m=read_file((u8*)"mode");u64 full=m&&m[0]=='f';u64 t=ticks_ms;(void)t;disks_show();
 note_new();extra_take();memory_take(0x400000);put64(room_note+NOTE_SIZE,room_size);put64(room_note+NOTE_MEMORY,room_at);put64(room_note+NOTE_KIND,KIND_PC);put32(room_at+5000,12345);
 // stays: a new disk of 5 GB in several files, a room that keeps what it wrote; the same with a small disk. (big.sh STICK stays)
 if(m&&m[0]=='s'){
  for(u64 q=0;q<2;q++){u8*nm=(u8*)"five.img";if(q){nm=(u8*)"tiny.img";u8*z=take(3<<20);fill(z,0,3<<20);write_file((u8*)"2:\\mantle\\disks\\tiny.img",z,3<<20);give(z);S=0;}else disk_new((u8*)"five 5");
   for(u64 k=0;k<4;k++){if(k||q){note_new();extra_take();memory_take(0x400000);put64(room_note+NOTE_SIZE,room_size);put64(room_note+NOTE_MEMORY,room_at);}
    may_default();may_line((u8*)"disk stays yes");may_put();may_default();if(!disk_put(nm)){BAD("plug",k);break;}N=disk_(D_SIZE)/512;if(!S){S=(unsigned*)take(N*4);if(!S){BAD("memory",0);break;}}
    u64 g=(u64)1<<22;for(u64 i=0;i<3&&i*g<N;i++)for(u64 j=0;j<4000;j+=q?61:1)if(i*g+j<N){u64 n=i*g+j;if(!drive_out(0,n*512,b,512)){BAD("read",n);break;}if(S[n])gen(e,n,S[n]);else fill(e,0,512);if(!same_bytes(b,e,512)){BAD("not as it was left",n);break;}}
    show((u8*)"  "); show(nm);show((u8*)": looked at, session ");show_number(k);show((u8*)"\n");
    for(u64 i=0;i<700;i++){u64 n=rnd()%3*g+rnd()%3900;if(n+16>N)n=rnd()%3900;if(!writes_(n,1+rnd()%16)){BAD("write",n);break;}}
    if(k==3){for(u64 i=0;i<N;i++)S[i]=0;note_wipe();}else room_end_waiting();}
   if(left_over())BAD("left behind",0);}
  two_find();u64 fo=open((u8*)"2:\\mantle\\saves",1,0,0);while(next_in(fo)){show((u8*)"  in saves: ");show_line(found);if(has_word(found,length(found),(u8*)".back"))BAD("left",0);}close(fo);files_end();show((u8*)"BIG ");show_number(!bad_n);show((u8*)"\n");for(;;)ask(boot,248,100000,0,0,0,0,0);}
 u64 r=disk_put((u8*)"big.img");show((u8*)"plugged in: ");show_number(r);show((u8*)", big: ");show_number(drive_big(0));show((u8*)", boxes ");show_number(disk_(D_BOXES));show((u8*)"\n");if(!r){show_line((u8*)"BIG 0");for(;;);}
 N=disk_(D_SIZE)/512;S=(unsigned*)take(N*4);S2=(unsigned*)take(N*4);
 if(full){u64 w=0,no=0;for(u64 i=0;i<3000&&no<20;i++){if(writes_(rnd()%(N-16),8))w++;else{no++;}}show((u8*)"written ");show_number(w);show((u8*)", refused ");show_number(no);show((u8*)"\n");if(!no)BAD("never full",0);all_same("a full pendrive: what was taken is still right");u64 s=save_room();show((u8*)"a save on a full pendrive (must be 0): ");show_number(s);show((u8*)"\n");if(s)BAD("save",0);room_end_waiting();if(left_over())BAD("left behind",0);}
 else{
  play_(1500,0);show_line((u8*)"  read");play_(5000,50);show((u8*)"  pieces in the file of changes: ");show_number(disk_(D_PLACES));show((u8*)"\n");all_same("read and written, all over the disk");
  drives_rest();all_same("Mantle closed and opened again");play_(300,50);
  r=save_room();show((u8*)"saved: ");show_number(r);show((u8*)" ");show(save_path(save_name));show((u8*)", KB ");show_number(save_size/1024);show((u8*)"\n");if(!r)BAD("save",0);
  copy((u8*)S2,(u8*)S,N*4);u8 mine[60];copy(mine,save_name,60);play_(1500,70);all_same("went on after the save");put32(room_at+5000,1);
  copy(save_name,mine,60);r=load_room();show((u8*)"loaded: ");show_number(r);show((u8*)"\n");if(!r)BAD("load",0);else{copy((u8*)S,(u8*)S2,N*4);if(get32(room_at+5000)!=12345)BAD("memory",0);all_same("back to the save: every sector as it was then");play_(1000,60);all_same("and it goes on");}
  // a second room with the same disk while this one waits: both have changes, none may get the other's; and what a power cut left behind is swept away
  write_file((u8*)"2:\\mantle\\saves\\now-77-0.changes",(u8*)"old",3);
  u64 first=room_note;big_waits=first;drives_rest();copy((u8*)S2,(u8*)S,N*4);u64 fr=room_at,fz=room_size;room_at=0;note_new();extra_take();if(!disk_put((u8*)"big.img"))BAD("second",0);fill((u8*)S,0,N*4);play_(3000,60);all_same("a second room, the first waits");show((u8*)"  files of changes (must be 2): ");show_number(left_over());show((u8*)"\n");if(left_over()!=2)BAD("files",left_over());note_wipe();
  note_open(first);room_at=fr;room_size=fz;copy((u8*)S,(u8*)S2,N*4);all_same("and the first is as it was");play_(500,50);
  saves_show();
  room_end_waiting();if(left_over())BAD("changes left behind",0);
  // the disk's file changes by one sector in its first MB: then the save must not load
  u64 f=open((u8*)"2:\\mantle\\disks\\big.img",3,0,0);u8 k[8];put64((u64)k,512);fill(b,7,512);ask(f,56,f,512*77,0,0,0,0);ask(f,40,f,(u64)k,(u64)b,0,0,0);close(f);copy(save_name,mine,60);room_note=0;r=load_room();show((u8*)"a save whose disk was changed (must be 0): ");show_number(r);show((u8*)"\n");if(r)BAD("loaded",0);
  f=open((u8*)"2:\\mantle\\disks\\big.img",3,0,0);put64((u64)k,512);fill(b,0,512);ask(f,56,f,512*77,0,0,0,0);ask(f,40,f,(u64)k,(u64)b,0,0,0);close(f);
 }
 files_end();show((u8*)"BIG ");show_number(!bad_n);show((u8*)"\n");for(;;)ask(boot,248,100000,0,0,0,0,0);}
