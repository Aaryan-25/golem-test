// shot-seniors.c: PICTURE (mantle/view/shot.c): a room's picture with F7. Built by shot-seniors.sh, which looks at the files that come out with a PNG reader of somebody else's.
// 1: what the setting says, and the key   2 FOLDER: pictures of every kind, each with what must be on it   3: the room notices nothing   4: a full pendrive, one that refuses, one that's pulled out, two in the same second   5 SEED MANY: dice: a room that lies about its picture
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
static u64 nb[65536];
u64 order(u64 w,u64 a,u64 b,u64 c){if(w==DO_TICKS){clock_+=700;return clock_;} if(w==DO_READ)return nb[a&65535]; if(w==DO_WRITE)nb[a&65535]=b;
 if(w==DO_INSIDE){if(a==N_WALL)return ~(u64)0; if(a>=N_WAKE&&a<=N_ENTER||a>=N_TRUE&&a<=N_TRUE+3||a==N_STOPS2)return 0xffffffff00000000; if(a==N_LOCK)return 5; if(a==N_ROOMS)return (u64)1<<55|0x1234; if(a==N_CR4_MAY)return 0x3727ff;}
 if(w==DO_GET_CR0)return 0x80000033; if(w==DO_GET_CR4)return 0x668; if(w==DO_GET_X)return 7; if(w==DO_LISTS){static u8 gdt[256];memset((void*)a,0,44);put16(a,0x47);put64(a+2,(u64)gdt);} if(w==DO_GET_DEBUG)memset((void*)a,0,40); return 0;}
static u64 G[8],G_mode[8],G_about[8]; static u8 dots_[1366*768*4];
static u64 blt_(u64 m,u64 from,u64 how,u64 fx,u64 fy,u64 x,u64 y,u64 w,u64 h,u64 line){if(how==1)return 0;if(x+w>1366||y+h>768||how>2){printf("OUTSIDE THE SCREEN\n");abort();}for(u64 j=0;j<h;j++){u8*t=dots_+((y+j)*1366+x)*4;if(how==0)for(u64 i=0;i<w;i++)put32((u64)t+i*4,get32(from));else memcpy(t,(u8*)from+(fy+j)*line+fx*4,w*4);}return 0;}
static u64 find_(A){if(memcmp((void*)a,name_screen,16))return 14;put64(c,(u64)G);return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16]; static int wrong;
// what goes back must be empty, if it held a picture: so the biggest pieces are looked at
static u64 dirty_; static u64 pool_(A){clock_+=5000000;u64 p=(u64)malloc(b+8);if(!p)return 9;*(u64*)p=b;memset((void*)(p+8),0xa5,b);*(u64*)c=p+8;return 0;}
static u64 pool_no; static u64 pool_count; static u64 pool_maybe(A){pool_count++;if(pool_no&&pool_count>=pool_no)return 9;return pool_(a,b,c,d,e,f,g,h,i,j);}
static u64 look_dirty; static u64 pfree2(A){u64 n=*(u64*)(a-8);if(look_dirty&&n>3000)for(u64 q=0;q<n;q++)if(((u8*)a)[q]){dirty_++;break;}free((void*)(a-8));return 0;}
static void want(int yes,char*what){printf("  %s  %s\n",yes?"ok":"NO",what);if(!yes)wrong=1;}
static u64 keys_row[16],keys_n; static u64 key_(A){if(!keys_n)return 1;u64 k=keys_row[0];memmove(keys_row,keys_row+1,120);keys_n--;put16(b,k<256?0:k-256);put16(b+2,k<256?k:0);return 0;}
static u64 sec_now=30; static u64 when2(A){when_(a,b,c,d,e,f,g,h,i,j);((u8*)a)[6]=sec_now;return 0;}
static void firmware(void){
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool_maybe;B[9]=(u64)pfree2;B[31]=(u64)stall_;B[19]=(u64)no_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,1366);put32((u64)G_about+8,768);
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)key_;R[3]=(u64)when2;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=36;orders=1;dice=77;ticks_ms=1000000;loud=0;said=take(SAID_ROOM+8);watch_start();}
static u8 prog[16];
static void rights_(char*n,char*t){char p[99];sprintf(p,"mantle\\rooms\\%s.txt",n);write_file((u8*)p,(u8*)t,strlen(t));may_read((u8*)n);}
static int room_(char*t,int uefi){rights_("r",t);int y=room_make(0x200000,prog,16);may_default();if(!y)return 0;put64(room_note+NOTE_KIND,KIND_PC);put64(room_note+NOTE_UEFI,uefi);plugs_start();if(!uefi)screen_new();nb[R_CR0]=0x80000011;return 1;}
static void dot_out(u64 n,u64 v){plugs_out(0x1ce,n,2);plugs_out(0x1cf,v,2);} static u64 dot_in(u64 n){plugs_out(0x1ce,n,2);return plugs_in(0x1cf,2,&n)?n:0;}
static u64 on_(u64 w,u64 h,u64 b){dot_out(4,0);dot_out(1,w);dot_out(2,h);dot_out(3,b);dot_out(4,0x41);return dot_in(4)&1;}
static int pictures(void){int n=0;for(int i=0;i<64;i++)if(F_[i].there&&!strncmp(F_[i].n,"mantle\\pictures\\",16))n++;return n;}
static int halves(void){int n=0;for(int i=0;i<64;i++)if(F_[i].there&&!strncmp(F_[i].n,"mantle\\pictures\\",16)&&ends_with_(F_[i].n,".new"))n++;return n;}
static void wipe_pictures(void){for(int i=0;i<64;i++)if(F_[i].there&&!strncmp(F_[i].n,"mantle\\pictures\\",16))F_[i].there=0;}
static char*out_folder;
// what must be on it, as plain dots, beside the file itself: shot-seniors.sh compares the two
static void kept_(char*name,u64 w,u64 h,u8*rgb){char p[300];u64 went=shot_room_now();want(went&&pictures()==1&&!halves(),name);for(int i=0;i<64;i++)if(F_[i].there&&!strncmp(F_[i].n,"mantle\\pictures\\",16)){sprintf(p,"%s/%s.png",out_folder,name);FILE*q=fopen(p,"wb");fwrite(F_[i].p,1,F_[i].size,q);fclose(q);}sprintf(p,"%s/%s.ppm",out_folder,name);FILE*q=fopen(p,"wb");fprintf(q,"P6\n%llu %llu\n255\n",w,h);fwrite(rgb,3,w*h,q);fclose(q);wipe_pictures();}
static u8 rgb[1920*1200*3]; static u64 rnd(void){static u64 s=88172645463325252ull;s^=s<<13;s^=s>>7;s^=s<<17;return s;}
int main(int n,char**v){
 firmware(); int w=atoi(v[1]);
 if(w==1){ u8 t[2000]; struct{char*s;int yes;}q[]={{"picture key yes\n",1},{"picture key no\n",0},{"memory 64\n",0},{"picture key\n",0},{"picture key yes please\n",0},{"  picture key yes  \n",1},{"picture key yes\npicture key no\n",0},{"picture key no\npicture key yes\n",0},{"big picture yes\n",0}};
  for(int i=0;i<9;i++){rights_("r",q[i].s);t[0]=0;may_text(t,(u64)may_next);char z[200];sprintf(z,"\"%.60s\" is %s",q[i].s,q[i].yes?"yes":"no");for(char*c=z;*c;c++)if(*c==10)*c='/';want((strstr((char*)t,"picture key yes")!=0)==q[i].yes&&(q[i].yes||strstr((char*)t,"picture key no")!=0),z);}
  want(may_set((u8*)"r",(u8*)"picture key",(u8*)"yes")&&may_read((u8*)"r")&&next_is(MA_PICTURED)==1&&next_is(MA_BIG)==1,"Lantern switches it on, and BIG PICTURE beside it stays");
  for(int on=0;on<2;on++){ want(room_(on?"memory 64\npicture key yes\n":"memory 64\n",0),on?"a room with the picture key":"a room without it"); if(wrong)return 1; room_key=0; put64(parts+P_COUNT,0); keys_row[0]=256+17; keys_n=1; u64 r=screen_keys_only(); u64 k=0,many=get64(parts+P_COUNT); if(many)k=key_take();
   if(on)want(r==1&&room_key==F7&&!many,"F7 is Mantle's, and the room doesn't hear it"); else want(!r&&many==2&&k==65,"F7 goes into the room, as always"); shot_key(); want(pictures()==on,on?"one picture":"and there's no picture, even if somebody asks for one"); wipe_pictures(); asked_key=0;asked_out=0;asked_sees(F7); want((asked_key==F7)==on,on?"with the second wall: the key counts":"with the second wall: F7 is no way out of the rounds"); asked_key=0;asked_out=0; room_end(); }
  // (a room's settings may change while it waits: then it's today's word that counts)
  want(room_("memory 64\n",0),"a room without it"); room_pause(); rights_("r","memory 64\npicture key yes\n"); may_default(); may_again(); want(room_wake()&&may_pictured(),"switched on while it waits: it has it"); room_pause(); rights_("r","memory 64\npicture key no\n"); may_default(); may_again(); want(room_wake()&&!may_pictured(),"and off again"); room_end(); return wrong; }
 if(w==2){ out_folder=v[2]; u64 m[][3]={{1920,1200,32},{1366,768,32},{1024,768,16},{800,600,8},{64,64,32},{1921,1,0}};
  for(int i=0;i<5;i++){ char z[60]; if(!room_("memory 64\nbig picture yes\npicture key yes\n",1))return 2; u64 W=m[i][0],H=m[i][1],b=m[i][2]/8; if(!on_(W,H,b*8)){want(0,"no such picture");return 1;}
   picture_look(); u8*c=card(); for(int k=0;k<768;k++)c[V_PAINT+k]=rnd(); c[V_FINE]=1; c[V_PAINT_MASK]=255;
   for(u64 y=0;y<H;y++)for(u64 x=0;x<W;x++){ u8*p=(u8*)picture_place(y)+x*b; u64 v_; int kind=(x/97+y/61)%4; v_=kind==0?0x336699:kind==1?(x*255/W)<<16|(y*255/H)<<8|40:kind==2?rnd():((x/3^y/5)&1)*0xffffff; u8*o=rgb+(y*W+x)*3;
    if(b==4){put32((u64)p,v_|0x5a000000);o[0]=v_>>16;o[1]=v_>>8;o[2]=v_;} if(b==2){put16((u64)p,v_);u64 q=v_&0xffff;o[0]=((q>>11)*255*2+31)/62;o[1]=((q>>5&63)*255*2+63)/126;o[2]=((q&31)*255*2+31)/62;} if(b==1){*p=v_;memcpy(o,c+V_PAINT+(v_&255)*3,3);} }
   sprintf(z,"big-%llu-%llu-%llu",W,H,b*8); kept_(z,W,H,rgb); room_end(); }
  // only noise: the worst there is for the packing
  if(!room_("memory 64\nbig picture yes\npicture key yes\n",1)||!on_(1920,1080,32))return 2; picture_look(); for(u64 y=0;y<1080;y++)for(u64 x=0;x<1920;x++){u64 q=rnd()|0x909090;put32(picture_place(y)+x*4,q);u8*o=rgb+(y*1920+x)*3;o[0]=q>>16;o[1]=q>>8;o[2]=q;} kept_("noise",1920,1080,rgb); room_end();
  // the old kinds: 320 by 200 with 256 colours, and 640 by 480 in four layers
  if(!room_("memory 64\npicture key yes\n",0))return 2; picture_mode(19,1); want(picture_look()&&picture_wide==320&&picture_high==200,"320 by 200, as old games have it"); paints_ready(); for(u64 y=0;y<200;y++)for(u64 x=0;x<320;x++){u8 q=(x+y)&255;((u8*)picture_place(y))[x]=q;u64 c=picture_paints[q];u8*o=rgb+(y*320+x)*3;o[0]=c>>16;o[1]=c>>8;o[2]=c;} kept_("old-256",320,200,rgb);
  picture_mode(18,1); want(picture_look()&&picture_wide==640&&picture_high==480,"640 by 480, 16 colours"); paints_ready(); for(u64 y=0;y<480;y++)for(u64 x=0;x<640;x++){u64 q=(x/40+y/30)&15;for(int l=0;l<4;l++){u8*p=(u8*)picture_place(y)+x/8*4+l;u8 bit=128>>(x&7);if(q>>l&1)*p|=bit;else*p&=~bit;}u64 c=picture_paints[q];u8*o=rgb+(y*640+x)*3;o[0]=c>>16;o[1]=c>>8;o[2]=c;} kept_("old-16",640,480,rgb); room_end();
  // letters, with colours; and Mantle's own line on our screen isn't on it
  if(!room_("memory 64\npicture key yes\n",0))return 2; with_screen=1; screen_place(); screen_line(keys_line()); screen_draw(1); u8*l=screen_letters(); for(int i=0;i<2000;i++){l[i*2]=i%7?33+i%94:219;l[i*2+1]=(i/80+i)%256;}
  u64 cw=cell_wide,ch=cell_high; for(int i=0;i<2000;i++)for(int y=0;y<19;y++)for(int x=0;x<8;x++){int s=l[i*2],lit=s==219||(page_shapes[(s-33)*19+y]>>x&1);u64 c=shot_colors[lit?l[i*2+1]&15:l[i*2+1]>>4&7];u8*o=rgb+((i/80*19+y)*640+i%80*8+x)*3;o[0]=c>>16;o[1]=c>>8;o[2]=c;} kept_("letters",640,475,rgb); want(cell_wide==cw&&cell_high==ch,"the letters on our screen are as big as before"); room_end(); return wrong; }
 if(w==3){ for(int big=0;big<2;big++){ if(!room_("memory 64\nbig picture yes\npicture key yes\n",1)||(big&&!on_(1024,768,32)))return 2; picture_draw(1); for(u64 i=0;i<room_size;i+=8)put64(ram(i),rnd()); for(u64 i=0;i<big*1024*768;i++)put32(picture_mem(i*4),rnd());
   u8*a=malloc(room_size),*e=malloc(extra_all()),*o=malloc(PAGE);  static u64 nb_[65536]; for(u64 i=0;i<room_size;i+=PAGE)memcpy(a+i,(void*)ram(i),PAGE); memcpy(e,(void*)(extra(0)-extra_more()),extra_all()); memcpy(o,(void*)room_note,PAGE); memcpy(nb_,nb,sizeof nb);
   u64 ticks_was=chip(C_TICKS),t=room_ticks(),shift=chip(C_SHIFT),real=ticks(); look_dirty=1; dirty_=0; want(shot_room_now(),big?"a picture of a room with a picture":"a picture of a room with letters"); look_dirty=0; u64 t2=room_ticks(),took=ticks()-real; want(!dirty_,"every piece of memory that held it went back wiped"); want(took>10000000&&t2-t<100000,"its clock stood still meanwhile"); want(nb[0x2010]==chip(C_SHIFT)&&chip(C_SHIFT)!=shift,"and the processor tells it the same"); printf("       (ours went on by %llu, the room's by %llu)\n",took,t2-t);
   chip_put(C_SHIFT,shift); chip_put(C_TICKS,ticks_was); nb[0x2010]=nb_[0x2010]; int y=1; for(u64 i=0;i<room_size;i+=PAGE)if(memcmp(a+i,(void*)ram(i),PAGE))y=0; want(y,"its memory is the same, every byte"); want(!memcmp(e,(void*)(extra(0)-extra_more()),extra_all()),"and all its parts, but for that clock"); want(!memcmp(o,(void*)room_note,PAGE)&&!memcmp(nb_,nb,sizeof nb),"and its note, its boxes, and the processor's notebook"); want(wall_right(),"the wall is right"); free(a);free(e);free(o); wipe_pictures(); room_end(); } return wrong; }
 if(w==4){ if(!room_("memory 64\nbig picture yes\npicture key yes\n",1)||!on_(1024,768,32))return 2; for(u64 i=0;i<1024*768;i++)put32(picture_mem(i*4),rnd()); int good=0,none=0;
  for(int i=0;i<300;i++){ wipe_pictures(); bad_pen=2+i%40; u64 r=shot_room_now(); bad_pen=0; if(r!=(u64)pictures()||pictures()-halves()!=(int)r){want(0,"the pendrive refused something, and what Mantle says isn't what's there");return 1;} if(r)good++;else none++; } want(good&&none,"a pendrive that refuses now and then: either a whole picture, or none and a clear no"); printf("       (%d good, %d refused)\n",good,none); wipe_pictures();
  for(pool_no=1;pool_no<12;pool_no++){pool_count=0;u64 r=shot_room_now();if(r!=(u64)pictures()){want(0,"no memory");return 1;}wipe_pictures();if(r)break;} pool_no=0; want(1,"no memory at each step: a clear no, and nothing breaks");
  want(shot_room_now()&&shot_room_now()&&shot_room_now()&&pictures()==3,"three in the same second: three files"); wipe_pictures();
  desk=take(65536); put64((u64)desk+DESK_HURRY,1); want(!shot_room_now()&&!pictures()&&get64((u64)desk+DESK_HURRY)==2,"the pendrive is pulled out: Golem gets its answer, and the picture is given up"); want(screen_keys_only()&&room_key==HURRY,"and the room is saved at once"); put64((u64)desk+DESK_HURRY,0);
  shot_last=0; shot_key(); shot_key(); shot_key(); want(pictures()==1,"a key that is held: one picture"); wipe_pictures(); clock_+=2000000000; shot_key(); want(pictures()==1,"two seconds later: another one"); wipe_pictures();
  copy(may_name(),(u8*)"..\\a/b:c*\x01\xff d",13); want(shot_room_now(),"a name out of a save, with letters that no file may have"); printf("       %s\n",shot_path); int ok=!strncmp((char*)shot_path,"mantle\\pictures\\",16); for(u8*c=shot_path+16;*c;c++)if(*c=='\\'||*c=='/'||*c==':'||*c=='*'||*c<32||*c>126)ok=0; want(ok&&!strstr((char*)shot_path,".."),"it stays in its folder"); spoiled=1; wipe_pictures(); want(!shot_room_now()&&!pictures(),"Mantle was caught at the second wall: no picture"); spoiled=0; room_end(); return wrong; }
 if(w==5){ u64 s=atoll(v[2]),many=atoll(v[3]),went=0,biggest=0; for(u64 r=0;r<many;r++){ dice=(s+r)*0x9e3779b97f4a7c15|1; srand(s+r); for(int i=0;i<8;i++)roll(2); int uefi=roll(2); if(!room_(roll(3)?"memory 64\nbig picture yes\npicture key yes\n":"memory 64\npicture key yes\n",uefi))return 2; if(!uefi&&roll(2))picture_mode((u64[]){18,18,16,19,6,4}[roll(6)],1);
   for(int q=0;q<6;q++){ if(roll(2))on_(64+roll(2000),64+roll(1300),(u64[]){8,16,32,24}[roll(4)]); for(int i=0;i<(int)roll(20);i++)dot_out(roll(12),roll(3)?roll(3000):roll(65536)); for(int i=0;i<(int)roll(30);i++){plugs_out(0x3c0+roll(16),roll(256),1);}
    if(roll(3)==0){u64 m=picture_memory();for(u64 i=roll(4096)*8;i<m;i+=8+roll(3)*8)put64(picture_mem(i),rand());}
    // a good picture that begins right before the end of the card's memory: most of its lines aren't there
    if(roll(3)==0&&on_(64+roll(1200),64+roll(900),(u64[]){8,16,32}[roll(3)])){card_big_put(V_FROM,picture_memory()-roll(100000));if(roll(2))card_big_put(V_LINE,roll(picture_memory()));if(roll(2))picture_careful();}
    // and a card as a save written by hand could have it: any number at all, and then what Mantle does when it wakes a room
    if(roll(2)){ for(int i=0;i<(int)roll(4);i++){u64 at=(u64[]){V_WIDE,V_HIGH,V_BITS,V_LINE,V_FROM,V_BANK,V_BIG}[roll(7)];card_big_put(at,roll(2)?roll(5000):((u64)1<<roll(64))-roll(5000));} if(roll(4))picture_careful(); }
    bad_pen=roll(6)?0:3+roll(30); u64 y=shot_room_now(); bad_pen=0; if(y!=(u64)pictures()){printf("WRONG: it says %llu, and there are %d (room %llu)\n",y,pictures(),s+r);return 1;} went+=y; if(y)for(int i=0;i<64;i++)if(F_[i].there&&!strncmp(F_[i].n,"mantle\\pictures\\",16)){if(F_[i].size>biggest)biggest=F_[i].size;if(memcmp(F_[i].p+1,"PNG",3)){puts("WRONG: no PNG");return 1;}} wipe_pictures(); picture_draw(roll(2)); if(!wall_right()){puts("WRONG: THE WALL LEADS OUTSIDE");return 1;} } room_end(); }
  printf("  ok  %llu rooms that lie about their picture: %llu pictures, the biggest %llu bytes, nothing outside\n",many,went,biggest); return went<many; }
 return 2;}
