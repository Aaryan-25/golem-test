// picture-seniors.c: the room's picture card with 16 MB ("big picture yes"), and the one with 4 MB as it always was. Built by picture-seniors.sh. (Night of 1 Jan 2027, notes/night/7.md)
// 0 FILE: make a save with this Mantle (that's how old-4mb.room was made, by Mantle as it was before)   1 FILE: that old save: loaded, looked at, saved again   2: the setting in a room's file   3: a UEFI room with the big card   4: a BIOS room with it   5: saving and loading it, and saves written by hand   6: two pictures in the memory, and changing between them   7 SEED MANY: dice   8: how long drawing takes (build it with -O1 and without the guards)
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include MANTLE
#include "test/rooms/pen.c"
static u64 nb[65536]; static u64 CR4_;
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;} if(w==DO_READ)return nb[a&65535]; if(w==DO_WRITE)nb[a&65535]=b;
 if(w==DO_INSIDE){if(a==N_WALL)return ~(u64)0; if(a>=N_WAKE&&a<=N_ENTER||a>=N_TRUE&&a<=N_TRUE+3||a==N_STOPS2)return 0xffffffff00000000; if(a==N_LOCK)return 5; if(a==N_ROOMS)return (u64)1<<55|0x1234; if(a==N_CR4_MAY)return 0x3727ff;}
 if(w==DO_GET_CR0)return 0x80000033; if(w==DO_GET_CR4)return 0x668; if(w==DO_GET_X)return 7; if(w==DO_LISTS){static u8 gdt[256];memset((void*)a,0,44);put16(a,0x47);put64(a+2,(u64)gdt);} if(w==DO_GET_DEBUG)memset((void*)a,0,40); return 0;}
static u64 G[8],G_mode[8],G_about[8]; static u8 dots_[1366*768*4]; static u64 handed;
static u64 blt_(u64 m,u64 from,u64 how,u64 fx,u64 fy,u64 x,u64 y,u64 w,u64 h,u64 line){if(x+w>1366||y+h>768||how>2||how==1){printf("OUTSIDE THE SCREEN\n");abort();}handed+=h;for(u64 j=0;j<h;j++){u8*t=dots_+((y+j)*1366+x)*4;if(how==0)for(u64 i=0;i<w;i++)put32((u64)t+i*4,get32(from));else memcpy(t,(u8*)from+(fy+j)*line+fx*4,w*4);}return 0;}
static u64 find_(A){if(memcmp((void*)a,name_screen,16))return 14;put64(c,(u64)G);return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16]; static int wrong; static u64 back_,dirty_;
static u64 pfree_(A){if(b>=3072){back_=b;for(u64 q=0;q<b*512;q++)if(((u64*)a)[q]){dirty_++;break;}}free((void*)a);return 0;}      // (what goes back must be empty)
static void want(int yes,char*what){printf("  %s  %s\n",yes?"ok":"NO",what);if(!yes)wrong=1;}
static void firmware(void){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree_;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=36;orders=1;dice=77;ticks_ms=1000000;loud=0;said=take(SAID_ROOM+8);watch_start();}
static u8 prog[16];
static void rights_(char*t){write_file((u8*)"mantle\\rooms\\r.txt",(u8*)t,strlen(t));may_read((u8*)"r");}
static int room_(char*t,int uefi){rights_(t);int y=room_make(0x200000,prog,16);may_default();if(!y)return 0;put64(room_note+NOTE_KIND,KIND_PC);put64(room_note+NOTE_UEFI,uefi);plugs_start();if(!uefi)screen_new();nb[R_CR0]=0x80000011;return 1;}
static void dot_out(u64 n,u64 v){plugs_out(0x1ce,n,2);plugs_out(0x1cf,v,2);} static u64 dot_in(u64 n){plugs_out(0x1ce,n,2);return plugs_in(0x1cf,2,&n)?n:0;}
static u64 on_(u64 w,u64 h,u64 b){dot_out(4,0);dot_out(1,w);dot_out(2,h);dot_out(3,b);dot_out(4,0x41);return dot_in(4)&1;}
// what the room itself reaches: through the wall, page by page. 0 = there's nothing of the card
static u8*reach(u64 at){u64 p=picture_big_at()+at;u64 l=get64(wall_line(p));if(!(l&2)){if(!picture_outside(p,2|0x180))return 0;l=get64(wall_line(p));}return (u8*)(l&0xffffffffff000)+p%4096;}

static unsigned seen(int x,int y){return *(unsigned*)(dots_+(y*1366+x)*4)&0xffffff;}
static u8 f_[64<<20]; static u64 fn;
static void from_disk(char*n){FILE*q=fopen(n,"rb");if(!q){puts("no file");exit(2);}fn=fread(f_,1,sizeof f_,q);fclose(q);}
static u64 load_(void){pipe_memory=f_;pipe_long=fn;u64 y=load_from(0);pipe_memory=0;pipe_long=0;return y;}
static void saved_out(void){u8*s=read_file(save_path(save_name));fn=file_size;memcpy(f_,s,fn);give(s);delete(save_path(save_name));}
static u8 pat(u64 i){return (u8)(i*7+i/251+1);}
int main(int n,char**v){
 firmware(); int w=atoi(v[1]);
 if(w==0){ if(!room_("memory 64\n",1)||!on_(1024,768,32))return 2; u8*a; for(u64 i=0;i<1024*4*8;i++){if(i%4096==0)a=reach(i);a[i%4096]=pat(i);} a=reach(0x3ff000);for(int i=0;i<4096;i++)a[i]=pat(i+5);
  *(u64*)(room_at+0x5000)=0x1234567; room_pause(); if(!save_room())return 2; saved_out(); FILE*q=fopen(v[2],"wb");fwrite(f_,1,fn,q);fclose(q);printf("%llu bytes\n",fn);return 0;}
 if(w==1){ from_disk(v[2]); rights_("memory 64\n"); want(load_(),"a save from before is loaded"); if(wrong)return 1;
  for(int again=0;again<2;again++){ want(room_wake(),"and goes on"); int y=1; for(u64 i=0;i<1024*4*8;i++)if(*reach(i)!=pat(i)){y=0;break;} for(int i=0;i<4096;i+=97)if(reach(0x3ff000)[i]!=pat(i+5))y=0; want(y,"its picture's memory is as it was, first and last byte");
   want(picture_draw(1)&&picture_wide==1024&&picture_high==768,"it shows 1024 by 768"); want(!picture_outside(picture_big_at()+0x400000,2|0x180),"behind its 4 MB there's nothing"); want(dot_in(10)==48,"the card says the same about itself"); want(!on_(1920,1080,32)&&!on_(1366,768,32),"and takes no bigger picture");
   want(wall_right(),"the wall is right"); want(on_(1024,768,32),"1024 by 768 works"); u8*a; for(u64 i=0;i<1024*4*8;i++){if(i%4096==0)a=reach(i);a[i%4096]=pat(i);} a=reach(0x3ff000);for(int i=0;i<4096;i++)a[i]=pat(i+5);
   if(!again){rights_("memory 64\nbig picture yes\n");may_default(); room_pause();want(save_room(),"it's saved again, and meanwhile its file says: big picture");saved_out();want(load_(),"and loaded: the card it knows stays");}} room_end(); return wrong; }
 if(w==2){ u8 t[2000]; struct{char*s;int yes;}q[]={{"big picture yes\n",1},{"big picture no\n",0},{"memory 64\n",0},{"big picture 16\n",0},{"big picture\n",0},{"big picture yes please\n",0},{"  big picture yes  \n",1},{"big picture yes\nbig picture no\n",0}};
  for(int i=0;i<8;i++){rights_(q[i].s);t[0]=0;may_text(t,(u64)may_next);char z[200];sprintf(z,"\"%.30s\" is %s",q[i].s,q[i].yes?"yes":"no");for(char*c=z;*c;c++)if(*c==10)*c='/';want((strstr((char*)t,"big picture yes")!=0)==q[i].yes&&(q[i].yes||strstr((char*)t,"big picture no")!=0),z);} return wrong; }
 if(w==3){ want(room_("memory 64\nbig picture yes\n",1),"a UEFI room with the big card"); if(wrong)return 1; want(wall_right(),"its wall is right");
  u64 m[][3]={{1280,1024,32},{1366,768,32},{1600,1200,32},{1920,1080,32},{1920,1200,32},{1920,1080,16},{1920,1080,8},{1024,768,32}}; want(dot_in(10)*65536>=1920*1080*4,"it says that it has the memory for 1920 by 1080");
  for(int i=0;i<8;i++){ char z[99]; u64 W_=m[i][0],H=m[i][1],b=m[i][2]/8; int y=on_(W_,H,m[i][2])&&picture_draw(1)&&picture_wide==W_&&picture_high==H; memset(dots_,0x55,sizeof dots_);
   for(u64 k=0;y&&k<64*b;k++){u8*a=reach(W_*H*b-64*b+k);if(!a)y=0;else*a=b==1?15:255;} if(b==1){dot_out(4,0x41|0x80);} y=y&&picture_draw(1); y=y&&seen(1365,767)!=0&&seen(1365,767)!=0x555555&&seen(3,3)==0; sprintf(z,"%llu by %llu, %llu bits: the last dots reach the corner of our screen",W_,H,b*8); want(y&&wall_right(),z); }
  want(!on_(1921,1080,8)&&!on_(1920,1201,8)&&!on_(2560,1440,32),"bigger ones are refused"); want(reach(0xffffff)!=0,"its last byte can be reached"); want(!picture_outside(picture_big_at()+0x1000000,2|0x180),"and behind it there's nothing"); want(wall_right(),"the wall is right");
  u64 pic=pci_place(PCI_PICTURE_,0); want(pic%0x1000000==0,"its window lies at a whole 16 MB"); u8*all_=(u8*)extra(0)-12582912; memset(all_,9,0x1000000); memset(all_+0x1400000,9,0x400000); picture_close(); room_end(); want(!room_note&&back_==6144&&!dirty_,"it's gone: all 24 MB went back, and every byte was wiped"); return wrong; }
 if(w==4){ for(int big=0;big<2;big++){ want(room_(big?"memory 64\nbig picture yes\n":"memory 64\n",0),big?"a BIOS room with the big card":"a BIOS room with the old card"); nb[R_CR0]=0x10;nb[0x0800]=0x3000;nb[0x6806]=0x30000; put64(boxes+56,0); u8*a=(u8*)room_at+0x30000; put32((u64)a,0x32454256);
   put64(boxes,0x4f00);call_big(); int many=0,hd=0,own_=0; for(;many<100&&get16((u64)a+0x50+many*2)!=0xffff;many++); printf("       %d modes, %llu times 64 KB\n",many,get16((u64)a+18)); want(many==(big?16:9)&&get16((u64)a+18)==(big?256:64),"the list"); static u8 list[512]; memcpy(list,a,512);
   for(int i=0;i<many;i++){ u64 mo=get16((u64)list+0x50+i*2); put64(boxes,0x4f01);put64(boxes+8,mo);call_big(); u64 W_=get16((u64)a+18),H=get16((u64)a+20),b=a[25]/8,l=get16((u64)a+16); int y=low(B_AX)==0x4f&&l>=W_*b&&l%8==0&&l*H<=(big?0x1000000:0x400000); if(W_==1920&&H==1080)hd++; if(W_==1366&&H==768)own_++;
    put64(boxes,0x4f02);put64(boxes+24,mo|0x4000);call_big(); y=y&&low(B_AX)==0x4f&&picture_draw(1)&&picture_wide==W_&&picture_high==H; for(u64 k=0;y&&k<64*b;k++){u8*p=reach(l*(H-1)+(W_-64)*b+k);if(!p)y=0;else*p=b==1?15:255;} memset(dots_,0x55,sizeof dots_); y=y&&picture_draw(1)&&seen(1365,767)&&seen(1365,767)!=0x555555;
    u64 last=(u64)(big?256:64)-1; put64(boxes,0x4f05);put64(boxes+24,0);put64(boxes+16,last);call_big(); y=y&&low(B_AX)==0x4f&&wall_right(); put64(boxes,0x4f05);put64(boxes+24,0);put64(boxes+16,last+1);call_big(); y=y&&low(B_AX)==0x14f&&wall_right(); char z[99];sprintf(z,"mode %llx: %llu by %llu, %llu bits, and its last piece at a0000",mo,W_,H,b*8);want(y,z); }
   want(big?hd==2&&own_==2:!hd&&!own_,big?"1920 by 1080 and 1366 by 768 are there":"the old card has neither"); picture_close(); room_end(); } return wrong; }
 if(w==5){ want(room_("memory 64\nbig picture yes\n",1)&&on_(1920,1080,32),"a room with the big card"); if(wrong)return 1; u64 at[]={0,0x3ff123,0x400000,0xbfffff,0xc00000,0xffffff}; for(int i=0;i<6;i++)*reach(at[i])=10+i; *(u64*)extra(X_MOUSE+4000)=99; room_pause(); want(save_room(),"it's saved"); saved_out(); static u8 good[64<<20]; u64 gn=fn; memcpy(good,f_,fn); printf("       %llu KB\n",fn/1024);
  rights_("memory 64\n"); may_default(); want(load_()&&room_wake(),"loaded, though its file doesn't say so any more: the card it knows stays"); int y=1; for(int i=0;i<6;i++)if(!reach(at[i])||*reach(at[i])!=10+i)y=0; want(y&&*(u64*)extra(X_MOUSE+4000)==99,"every byte is where it was"); want(picture_draw(1)&&picture_wide==1920,"and it shows its picture"); want(wall_right(),"the wall is right"); room_end();
  u64 lines=(gn-PAGE-8)/SAVE_LINE,r=0,far=0; for(u64 i=0;i<lines;i++){u64 p=get64((u64)good+PAGE+i*SAVE_LINE);if(p==of_extra()+X_MAY)r=i;if(p>=of_extra()&&p-of_extra()>=EXTRA_SIZE)far=i;} want(far!=0,"(there are pages of the big half in it)");
  #define AGAIN put64((u64)f_+gn-8,all_marks(f_,gn-8));fn=gn
  memcpy(f_,good,gn);for(u64 i=328;i<400;i+=8)put64((u64)f_+PAGE+r*SAVE_LINE+8+i,0);AGAIN; if(!room_("memory 64\n",0))return 2; u64 stays_=room_note; want(!load_(),"a save with pages of the big half, but rights that say the small card: refused"); want(room_note==stays_&&wall_right(),"and the room that was there is still there"); if(room_note)room_end();
  memcpy(f_,good,gn);put64((u64)f_+PAGE+far*SAVE_LINE,of_extra()+EXTRA_SIZE+12582912);AGAIN; want(!load_(),"a page right behind the big half: refused");
  memcpy(f_,good,gn);put64((u64)f_+PAGE+far*SAVE_LINE,of_extra()+((u64)1<<39));AGAIN; want(!load_(),"a page far behind it: refused");
  memcpy(f_,good,gn);fill(f_+504,255,8);AGAIN; want(load_()&&room_wake()&&wall_right(),"a note that lies about how much there is: it isn't believed"); if(room_note)room_end(); return wrong; }
 if(w==6){ want(room_("memory 64\nbig picture yes\n",1)&&on_(800,600,32),"two pictures of 800 by 600 in the card"); if(wrong)return 1; for(u64 i=0;i<800*600*8;i++){static u8*q;if(!q||i%4096==0)q=reach(i);q[i%4096]=i<800*600*4?0x20:0xc0;} nb[R_CR0]=0x80000011; picture_draw(1); want(seen(600,300)==0x202020,"the first is shown"); for(int i=0;i<40;i++)picture_draw(0); 
  dot_out(9,600); picture_draw(0); want(seen(600,300)==0xc0c0c0,"changed to the second: it's there with the next drawing, not a second later"); dot_out(9,0); picture_draw(0); want(seen(600,300)==0x202020,"and back"); u64 h=handed; for(int i=0;i<5;i++)picture_draw(0); want(handed==h,"a picture that stands still isn't drawn again"); picture_close(); room_end(); return wrong; }
 if(w==7){ u64 s=atoi(v[2]),many=atoi(v[3]),shown=0,biggest=0;
  for(u64 r=0;r<many;r++){ dice=(s+r)*0x9e3779b97f4a7c15|1; for(int i=0;i<8;i++)roll(2); int big=roll(4)!=0,uefi=roll(2); if(!room_(big?"memory 64\nbig picture yes\n":"memory 64\n",uefi)){puts("not made");return 1;}
   for(int q=0;q<120;q++){ u64 k=roll(12); u64 good[]={8+roll(2100),8+roll(1300),640,480,1920,1080,1366,768,1920,1200}; u64 g=roll(5)*2;
    if(k<4&&uefi){u64 x[]={0,good[g],good[g+1],8<<roll(3),1|roll(2)*64|roll(2)*128,roll(300),roll(4000),roll(3000),roll(3000),roll(4000)};for(int i=0;i<8;i++){u64 e=roll(10);dot_out(e,roll(6)?x[e]:strange());}if(roll(3)==0)on_(good[g],good[g+1],8<<roll(3));}
    else if(k<4){nb[R_CR0]=0x10;nb[0x0800]=0x3000;nb[0x6806]=0x30000;put64(boxes+56,0);u64 b=0x4f00|(roll(6)?(u64[]){1,2,2,2,5,6,7,9}[roll(8)]:roll(12));u64 m=256+(roll(8)?(u64)((u8[]){1,3,5,17,20,23,18,21,24,7,26,27,144,146,160,162})[roll(16)]:roll(256));put64(boxes,b);put64(boxes+24,b==0x4f02?m:roll(4)?roll(4):strange()&65535);put64(boxes+8,b==0x4f01?m:roll(3)?roll(2000):strange()&65535);put64(boxes+16,roll(3)?roll(300):strange()&65535);call_big();nb[R_CR0]=roll(2)?0x10:0x80000011;}
    else if(k==4){u64 a=0x80000000|pci_spot(PCI_PICTURE_)<<8;pci_out(0xcf8,a|(roll(2)?4:16),4);pci_out(0xcfc,roll(4)?0xe0000000+roll(20)*0x400000:roll(2)?0xffffffff:strange()&0xffffffff,4);if(roll(2)){pci_out(0xcf8,a|4,4);pci_out(0xcfc,3,2);}}
    else if(k<9){u64 p=picture_big_at();u64 a=p+(roll(4)?roll(0x1000000):roll(2)?0x1000000-roll(8192):0x1000000+roll(8192));if(picture_outside(a,2|0x180)){u64 l=get64(wall_line(a));if(l&2){u8*to=(u8*)(l&0xffffffffff000);if(wall_ours((u64)to,4096))memset(to,roll(256),4096);}}}
    else if(k==9)card_big_put((u64[]){V_WIDE,V_HIGH,V_BITS,V_LINE,V_FROM,V_BANK,V_BIG}[roll(7)],roll(2)?strange():roll(5000)),picture_wake();
    else if(k==10){for(int i=0;i<3;i++)picture_out(0x3c0+roll(16),roll(256),1);letters_up(roll(4));letter_draw(65+roll(20),roll(300),roll(100),roll(256));}
    else {if(roll(20)==0){room_pause();u64 y=save_room()&&load_from((u8*)save_path(save_name));delete(save_path(save_name));if(!y||!room_wake()){puts("a save didn't come back");return 1;}nb[R_CR0]=0x80000011;}}
    if(roll(2)&&picture_draw(roll(3)==0)){shown++;if(picture_wide*picture_high>biggest)biggest=picture_wide*picture_high;} if(!wall_right()){printf("THE WALL LEADS OUTSIDE: room %llu\n",s+r);return 1;} }
   picture_close();room_end(); }
  printf("DICE 1: %llu rooms, %llu pictures drawn, the biggest had %llu dots\n",many,shown,biggest); return 0; }
 if(w==8){ u64 m[][2]={{1024,768},{1366,768},{1920,1080}}; for(int i=0;i<3;i++){ if(!room_("memory 64\nbig picture yes\n",1)||!on_(m[i][0],m[i][1],32))return 2; nb[R_CR0]=0x80000011; picture_draw(1); struct timespec a,b; double t[3]; for(int k=0;k<3;k++){ clock_gettime(CLOCK_MONOTONIC,&a); for(int q=0;q<20;q++){ if(k==2)picture_blind=0; if(k==1)picture_blind=29; picture_draw(k==0); } clock_gettime(CLOCK_MONOTONIC,&b); t[k]=((b.tv_sec-a.tv_sec)*1e3+(b.tv_nsec-a.tv_nsec)/1e6)/20; }
  printf("%llu by %llu: all of it new %.1f ms, all compared (once a second) %.1f ms, nothing new %.2f ms\n",m[i][0],m[i][1],t[0],t[1],t[2]); picture_close(); room_end(); } return 0; }
 return 9; }
