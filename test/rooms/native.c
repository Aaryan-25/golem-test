// native.c: all of Mantle on the building computer itself, with gcc's memory guards on: every step outside a piece of memory, and every division by 0, stops it at once, and says where. Nothing here is part of Mantle.
// There's no room maker in here. Instead, each time Mantle lets the room go on, dice say why the room stopped: a port, a place outside, a switch, one of the processor's numbers, a call to the BIOS, with strange numbers
// in all boxes and lines of the notebook. So Mantle has to answer the nastiest room there could be, thousands of times a second. native.sh builds it, and says how to start it.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define open g_open
#define close g_close
#define rename g_rename
#define pause g_pause
#define time g_time
#include "mantle_all.c"
#include "pen.c"
// (the memory around a room that is taken, but never used: locked, so that the guards see whoever steps there: native.sh)
#ifdef __has_feature
#if __has_feature(address_sanitizer)
#define __SANITIZE_ADDRESS__ 1
#endif
#endif
#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/asan_interface.h>
#define LOCK_(a,n) __asan_poison_memory_region((void*)(a),n)
#else
#define LOCK_(a,n)
#endif
#ifdef EDGES      // (only native.sh makes the place for it; the seniors' tests put Mantle together themselves)
u64 ram_look(){u64 r=ram_look_();for(u64 i=0;i<ram_many;i++){u64 all=get64(piece_note(i)),n=get64(piece_note(i)+8)*PAGE,end=ram_at[i]+ram_run(ram_from[i]);if(ram_at[i]>all)LOCK_(all,ram_at[i]-all);if(all+n>end)LOCK_(end,all+n-end);}return r;}
#endif
// (guided.c, where a searching program throws the dice, puts something else into these.)  GO: the room goes on, until it stops.  ROUNDS: how often, between two looks from outside.  BOX: with the shared folder?  PLAIN: here always the plain dice.  NOISE_ON to NOISE_OFF: only rubbish is thrown here
#ifndef GO
#define GO go_
#define ROUNDS 400
#define BOX 1
#define PLAIN(x) x
#define NOISE_ON
#define NOISE_OFF
#endif
#ifdef EDGES
static void disk_end(u64 d,u64 at,u64 n){u64 size=drive_(d,D_SIZE);if(at>size||n>size-at){fprintf(stderr,"OUTSIDE THE DISK: drive %llu, place %llu, %llu bytes, its size %llu\n",d,at,n,size);abort();}}
u64 drive_out(u64 d,u64 at,u8*to,u64 n){u64 r=drive_out_(d,at,to,n);if(r)disk_end(d,at,n);return r;} u64 drive_in(u64 d,u64 at,u8*from,u64 n){u64 r=drive_in_(d,at,from,n);if(r)disk_end(d,at,n);return r;}
#endif
#ifdef BIG
#define BIG_MORE(w) ((w)?4:0)
#else
#define BIG_MORE(w) (w)
#endif
// THE PROCESSOR: its notebook is a list here, its own numbers another one
static u64 nb[65536],num[8192]; static u8 gdt[256]; static u64 goes,kinds_[70];
static u64 num_at(u64 n){return (n>>31)*4096+(n&4095);}
static u64 s_(void){return strange();}
static u64 place_(void){if(roll(3))return roll(room_size/2)*2;if(roll(2))return room_size-roll(150)*16;return s_()&0xffffffff;}      // where a list sends a chip: often to the last bytes of the room
static u64 special_place(void)                             // places where a part of the room answers, and their edges
{
    u64 k=roll(12);if(k<3)return 0xfee00000+roll(0x40)*(roll(6)?16:15);if(k==3)return 0xfec00000+roll(3)*16;if(k==4)return 0xa0000+roll(0x20000);if(k==5)return picture_big_at()+roll(picture_memory()+64);if(k==6)return flash_at()+roll(0x100000000-flash_at());
    if(k==7)return room_size-roll(16);if(k==8)return room_size+roll(16);if(k==9)return 0x100000000-roll(16);if(k==10)return s_();return roll(room_size+0x1000);
}
// THE SCRIPT: a disk wants its order in many steps, and dice alone never find them. So from time to time a whole order goes through, with wrong numbers here and there.
static struct {u64 port,v,bytes,in,many;} todo[600]; static u64 todo_n,todo_at;
static void do_(u64 port,u64 v,u64 bytes,u64 in,u64 many){if(todo_n<600){todo[todo_n].port=port;todo[todo_n].v=v;todo[todo_n].bytes=bytes;todo[todo_n].in=in;todo[todo_n].many=many;todo_n++;}}
static void data_(u64 b,u64 in,u64 bytes){u64 left=bytes;for(int i=0;i<40&&left;i++){u64 w=2+2*roll(2);if(roll(4)){u64 n=roll(5)?left/w:roll(3000);do_(b,s_(),w,in,n+1);left=roll(3)?0:left/2;}else{do_(b,s_(),w,in,0);left-=w>left?left:w;}}}
// (If the room's memory lies in pieces: now and then the list of the disk chip lies across two of them, half a line on each. Left to chance, that came once in some hundred rooms, and the planted fault "list" wasn't found any more: 2 January 2027)
static u64 list_at(u64 list){if(ram_many>1&&roll(4)==0)return ram_from[1+roll(ram_many-1)]-4;return list;}
static void write_script(void)
{
    todo_n=todo_at=0;u64 k=roll(11),b=roll(3)?0x1f0:0x170;
    if(k<5){u8 q[]={0x20,0x24,0x29,0x30,0x34,0x39,0xc4,0xc5,0xec,0xc6,0xc8,0xca,0x25,0x35,0x91,0xef};u64 o=q[roll(16)],lba=roll(4)?roll(130):s_(),n=roll(6)?1+roll(8):roll(256);do_(b+6,0xe0|roll(2)<<4|(lba>>24&15),1,0,0);if(roll(2)){do_(b+2,0,1,0,0);do_(b+3,lba>>24,1,0,0);do_(b+4,0,1,0,0);do_(b+5,0,1,0,0);}do_(b+2,n,1,0,0);do_(b+3,lba,1,0,0);do_(b+4,lba>>8,1,0,0);do_(b+5,lba>>16,1,0,0);do_(b+7,o,1,0,0);data_(b,o<0x30||o>0xc7||o==0xc4||o==0xec,n*512);}
    else if(k==5){                                         // the quick way: the chip fetches by itself, from places that a list in the room's memory names
        u64 list=0x600+roll(100)*8;for(int i=0;i<4;i++)put64(room_at+list+i*8,place_()|(roll(4)?roll(16)*512:s_()&0xffff)<<32|(u64)(roll(3)==0)<<63);
        do_(0xcf8,0x80000020|0x800|roll(2)<<8,4,0,0);do_(0xcf8,0x80000900|0x20,4,0,0);do_(0xcfc,0xc001,4,0,0);do_(0xcf8,0x80000904,4,0,0);do_(0xcfc,roll(9)?5:1,2,0,0);u64 q=0xc000+roll(2)*8,wr=roll(2),lba=roll(4)?roll(100):s_();
        do_(q+4,roll(6)?list:s_(),4,0,0);do_(q+2,6,1,0,0);do_(b+6,0xe0|roll(2)<<4,1,0,0);do_(b+2,1+roll(8),1,0,0);do_(b+3,lba,1,0,0);do_(b+4,lba>>8,1,0,0);do_(b+5,lba>>16,1,0,0);do_(b+7,wr?0xca:0xc8,1,0,0);do_(q,1|(roll(5)?!wr:wr)<<3,1,0,0);do_(q+2,0,1,1,0);do_(b+7,0,1,1,0);do_(q,0,1,0,0);}
    else if(k<8){u8 q[]={0,3,0x12,0x25,0x28,0x28,0x28,0xa8,0x43,0x4a,0x46,0x51,0x5a,0x1b,0xbe};u64 o=q[roll(15)];u8 c[12]={o};put32((u64)c+2,s_());if(roll(4)){c[2]=c[3]=c[4]=0;c[5]=roll(45);}c[7]=roll(4)?0:roll(256);c[8]=roll(4)?1+roll(4):roll(256);if(o==0xa8){c[6]=c[7]=c[8]=0;c[9]=roll(6);}if(roll(3)==0)c[4]=roll(256);
        do_(b+6,0xa0|roll(2)<<4,1,0,0);u64 lim=roll(4)?2048:roll(65536);do_(b+4,lim,1,0,0);do_(b+5,lim>>8,1,0,0);u64 quick_=roll(2);if(quick_){u64 list=0x600+roll(100)*8;for(int i=0;i<4;i++)put64(room_at+list+i*8,place_()|(roll(4)?roll(16)*512:s_()&0xffff)<<32|(u64)(roll(3)==0)<<63);do_(0xcf8,0x80003920,4,0,0);do_(0xcfc,0xc001,4,0,0);do_(0xcf8,0x80003904,4,0,0);do_(0xcfc,5,2,0,0);do_(0xc00c,roll(6)?list_at(list):s_(),4,0,0);do_(0xc00a,6,1,0,0);do_(0xc008,roll(9)?9:1,1,0,0);}
        do_(b+1,quick_,1,0,0);do_(b+7,roll(6)?0xa0:0xa1,1,0,0);for(int i=0;i<6;i++)do_(b,get16((u64)c+i*2),2,0,0);data_(b,1,2048*(1+roll(4)));}
    else if(k==8&&is_uefi()){u64 big[]={0,roll(3)?8+roll(2000):1920,8+roll(1500),8<<roll(3),1|roll(2)*64|roll(2)*128,roll(70),roll(3000),roll(3000),roll(3000),roll(2000)};for(int i=0;i<12;i++){u64 n=roll(10);do_(0x1ce,n,2,0,0);do_(0x1cf,roll(5)?big[n]:s_(),2,0,0);}do_(0x510,roll(40),2,0,0);do_(0x511,0,1,1,roll(1200));}
    // the sound card: its list at the edges of the room's memory or across two pieces of it, pieces of sound that lie anywhere, and the switch
    else if(k==9&&voice_on()){u64 list=roll(3)?0x600+roll(20)*8:roll(2)?room_size-256+roll(40)*8:list_at(0x600);for(int i=0;i<32;i++)put64(list<0x1000?room_at+list+i*8:ram(roll(room_size/8)*8),place_()|(roll(4)?roll(3000):s_()&0xffff)<<32|(u64)roll(2)<<63);
        do_(0xcf8,0x80002804,4,0,0);do_(0xcfc,roll(9)?5:1,2,0,0);do_(0xc82c,roll(9)?2:0,4,0,0);do_(0xc402,roll(4)?0:s_(),2,0,0);do_(0xc418,roll(4)?0x808:s_(),2,0,0);do_(0xc81b,2,1,0,0);do_(0xc810,roll(6)?list:s_(),4,0,0);do_(0xc815,roll(4)?31:roll(40),1,0,0);do_(0xc81b,roll(5)?0x15:s_(),1,0,0);for(int i=0;i<9;i++){do_(0xc810+roll(16),0,1<<roll(3),1,0);if(roll(3)==0)do_(0xc815,roll(32),1,0,0);if(roll(3)==0)do_(0xc816,0x1c,2,0,0);if(roll(9)==0)do_(0xc800+roll(70),s_(),1<<roll(3),0,0);}}
    else {for(int i=0;i<20;i++){do_(0x64,(u64[]){0xd4,0xd3,0x60,0xa8,0xa9,0xaa,0xd1,0xfe}[roll(8)],1,0,0);do_(0x60,(u64[]){0xf4,0xf5,0xf3,0xf2,0xff,0xe8,0xe9,0xeb,200,100,80}[roll(11)],1,0,0);do_(0x60,0,1,1,0);}for(int i=0;i<9;i++){u64 a=0x80000000|roll(8)<<11|roll(2)<<8|roll(64)*4;do_(0xcf8,a,4,0,0);do_(0xcfc+roll(4),roll(2)?s_():0xffffffff,1,roll(2),0);}}
}
// The bytes of an order that sends a row to a port, or fetches one, as the processor would have read them where the room stands (mantle/chips/row.c). Now and then they stay rubbish. This pretend processor always says that it writes down which place was meant (bit 54 of number 480), but only with row_tells = 1 does 440e hold it; 640a is always rubbish. Some of GitHub's computers are like that, 2 January 2027
static u64 row_tells=1;
// 1 = the notebook may only be asked while the room maker is on. A real processor says "there's no such order" otherwise, and then the whole PC stands still (F5 in a room with a big picture, 2 January 2027)
static u64 strict_;
static void row_order(u64 more)
{
    u64 in=more>>3&1,b=(more&7)+1,bits=nb[0x4816]>>14&1?32:16,n=0,seg=3; u8 c[16]; if(nb[0x4816]>>13&1&&nb[0x2806]>>10&1)bits=64; if(roll(40)==0)return; u64 kind=bits==16?0:bits==32?1:2;
    if(more>>5&1)c[n++]=0xf2+roll(2); if(roll(6)==0){c[n++]=0x67;kind=kind==1?0:1;} if(b>1&&(b==2)!=(bits==16))c[n++]=0x66; if(roll(5)==0){static u8 q[]={0x26,0x2e,0x36,0x3e,0x64,0x65};u64 k=roll(6);c[n++]=q[k];if(!in&&(bits<64||k>3))seg=k;} c[n++]=0x6c+(in^1)*2+(b>1);
    nb[R_RIP]=0x20000;nb[0x6808]=0;nb[ORDER_LENGTH]=n;nb[0x440e]=row_tells?kind<<7|seg<<15|(roll(4)*(in*7))<<15:roll(2)?0:s_(); put64(boxes+48+in*8,nb[0x640a]); nb[0x640a]=s_(); for(u64 i=0;i<n;i++){u64 p=decode_find(0x20000+i,0);if(p<room_size)*(u8*)ram(p)=c[i];}
}
static u64 go_(void)                                       // the room ran for a moment, and stopped. Why?
{
    goes++; NOISE_ON for(int i=0;i<16;i++)if(i!=4&&roll(3)==0)put64(boxes+i*8,s_()); u8*code=(u8*)room_at+0x20000;
    nb[HALF_TOLD]=roll(30)?0:s_(); nb[ORDER_LENGTH]=1+roll(15); if(roll(4)==0)nb[R_FLAGS]=2|roll(2)<<9|roll(2)<<8|roll(2)<<10; if(roll(6)==0)nb[NOT_NOW]=roll(16); nb[0x440e]=s_(); nb[0x440a]=s_(); nb[0x4404]=0x80000000|roll(4096); nb[0x640a]=roll(3)?0x20000+roll(0x10000):s_();
    if(roll(8)==0)nb[R_CR3]=roll(room_size/4096+2)*4096; if(roll(200)==0)nb[R_CR0]^=0x80000000; if(roll(60)==0)nb[0x6804]^=32; if(roll(400)==0)nb[0x2806]^=1024;
    if(roll(3)==0)put64(ram(roll(room_size/8)*8),s_()); if(roll(40)==0)for(int i=0;i<64;i++)put64(room_at+0x600+i*8,s_()); NOISE_OFF
    if(todo_at>=todo_n&&roll(12)==0)write_script();
    u64 k=roll(100),why=0,more=0;
    if(todo_at<todo_n&&roll(40)){typeof(todo[0])*t=&todo[todo_at++];why=30;more=(t->bytes-1)|t->in<<3|t->port<<16;put64(boxes,t->v);if(t->many){more|=1<<4|1<<5;put64(boxes+8,t->many);nb[0x440e]=1<<7;nb[R_FLAGS]&=~0x400;}}
    else if(k<34){why=30;u64 p=roll(3)?door():0x1f0+roll(8);if(roll(12)==0)p=0x170+roll(8);if(roll(12)==0)p=0x300+roll(32);if(voice_on()&&roll(12)==0)p=roll(2)?0xc400+roll(256):0xc800+roll(64);u64 b=roll(3);if(b==2)b=3;more=b|roll(2)<<3|(roll(5)==0)<<4|roll(2)<<5|p<<16;
        if(p==0x1f7&&roll(2)){u8 q[]={0x20,0x24,0x30,0x34,0xec,0xc4,0xc5,0xa0,0xa1,0x29,0x39,0xc6,0xe7,0xef,0x91,0x10};put64(boxes,q[roll(16)]);}if((p>0x1f1&&p<0x1f7)&&roll(2))put64(boxes,roll(4)?roll(2)*255:roll(256));}
    else if(k<48){why=48;more=1+roll(2)|(roll(9)?0x180:0);u64 p=special_place();nb[WHY_PLACE]=p&0xfffffffffffff;nb[R_RIP]=0x20000;nb[0x6808]=0;if(roll(3)){nb[R_CR0]&=0x7fffffff;nb[0x4816]=0xc09b;nb[0x2806]&=0xfffffffffffffbff;nb[HALF_TOLD]=0;for(int i=0;i<6;i++)if(i!=1){nb[0x6806+i*2]=0;nb[0x4814+i*2]=0xc093;}}
        u8 q[][6]={{0x8b,0x07},{0x89,0x07},{0xa5},{0xaa},{0xab},{0x66,0x89,0x07},{0x88,0x07},{0x8a,0x07},{0x0f,0xb6,0x07},{0xc7,0x07},{0xf3,0xa4},{0xf3,0xab},{0x48,0x8b,0x07},{0x48,0x89,0x07},{0x81,0x0f},{0x86,0x07},{0xf6,0x07},{0x83,0x27},{0x0f,0xba,0x2f},{0xf0,0x0f,0xb1,0x17}};
        for(int i=0;i<15;i++)code[i]=(u8)roll(256);if(roll(8))memcpy(code,q[roll(20)],roll(3)?2:6);if(roll(2)){put64(boxes+56,p);nb[0x640a]=p;}else nb[0x640a]=s_();}
    else if(k<56){why=28;more=(roll(6)?(u64[]){0,3,4,8}[roll(4)]:roll(16))|roll(4)<<4|roll(16)<<8|roll(65536)<<16;}
    else if(k<70){why=31+roll(2);put64(boxes+8,number_());}
    else if(k<74){why=10;put64(boxes,roll(2)?roll(32):0x80000000+roll(12));put64(boxes+8,roll(4));}
    else if(k<86&&get64(room_note+NOTE_KIND)==KIND_PC){why=18;u64 call=attack_call();nb[0x6808]=0xf0000;nb[0x0802]=0xf000;nb[R_RIP]=ROM-0xf0000+call*16;nb[R_RSP]=roll(4)?0x7000:roll(65536);nb[R_CR0]&=0x7ffffffe;
        for(int s=0;s<4;s++)if(s!=1){u64 v=roll(3)?0:roll(65536);nb[0x0800+s*2]=v;nb[0x6806+s*2]=v*16;}
        for(u64 b=1;b<8;b++)if(b!=4){u64 v=edge();if(roll(4)==0)v=s_()&0xffffffff;if(b==2&&call==0x13&&roll(4))v=(v&0xff00)|(roll(4)?drive_number():0xe0);if(b==3&&call==0x13&&roll(3)==0)v=0x55aa;if(b==2&&call==0x15&&roll(2))v=0x534d4150;put64(boxes+b*8,v);}
        put64(boxes,attack_wish(call));
        if(call==0x13&&roll(2)){put64(boxes+8,roll(8)<<8|roll(66));put64(boxes+16,roll(3)<<8|(roll(4)?drive_number():(u64[]){0,0x80,0x81,0xe0}[roll(4)]));put64(boxes,(2+roll(3))<<8|roll(130));}
        if(call==0x13&&roll(2)){u64 at=0x600+roll(16)*32;u8*q=(u8*)room_at+at;q[0]=roll(6)?16+roll(2)*8:roll(256);q[1]=0;put16((u64)q+2,roll(5)?roll(9):roll(65536));put32((u64)q+4,roll(4)?roll(0x10000)<<16|roll(65536):0xffffffff);put64((u64)q+8,roll(4)?roll(130):s_());put64((u64)q+16,roll(3)?roll(room_size+0x2000):s_());
            put64(boxes+48,at);nb[0x0806]=0;nb[0x680c]=0;put64(boxes+16,roll(4)?drive_number():(u64[]){0,0x80,0x81,0xe0}[roll(4)]);put64(boxes,(0x41+roll(11))<<8|roll(3));}
        if(call==0x10&&roll(3)==0)put64(boxes,(u64[]){0x4f00,0x4f01,0x4f02,0x4f05,0x4f06,0x4f07,0x4f08,0x4f09,0x4f0a,0x1000,0x1002,0x1007,0x1009,0x1010,0x1012,0x1015,0x1017,0x0c05,0x0d00,0x1301,0x1303}[roll(21)]);
        if(call==0x10&&roll(3)==0){u64 m=256+(u64)big_numbers[roll(BIG_ALL)];put64(boxes+24,m|roll(2)<<15);put64(boxes+8,m);}
        if(call==0x15&&roll(4)==0)put64(boxes,0xc200|roll(9)<<0);if(call==0x15&&roll(4)==0){u64 at=0x600+roll(8)*32;put64(boxes+48,at);nb[0x0800]=0;nb[0x6806]=0;put64(boxes,0x8700);put64(boxes+8,roll(0x8001));}}
    else if(k<88)why=12; else if(k<90){why=0;nb[0x4404]=0x80000300|(u64[]){1,17,18,2,6}[roll(12)?roll(2):roll(5)];more=s_();}
    else if(k<92){why=55;put64(boxes+8,roll(3)==0);put64(boxes,roll(16));} else if(k<98)why=(u64[]){1,7,52,43,37,54,13,11,36,39,15}[roll(11)]; else {why=roll(70);if(roll(20)==0)why=s_()&0xffffffff;more=s_();}
    if(why==2&&roll(5))why=52; nb[WHY]=why;nb[WHY_MORE]=more;kinds_[why%70]++; if(roll(50)==0)clock_+=roll(400000000);if(why==30&&more>>4&1)row_order(more);return 0;
}
u64 order(u64 which,u64 a,u64 b,u64 c)
{
    if(which==DO_TELL){u32_:;unsigned r[4];__asm__("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"((unsigned)a),"c"((unsigned)b));for(int i=0;i<4;i++)put32(c+i*4,r[i]);return 0;}
    if(which==DO_TICKS){clock_+=700+rand()%3000;return clock_;}
    if(which==DO_INSIDE){if(a==N_ROOMS)return (u64)1<<55|(u64)1<<54|0x1234;if(a==N_LOCK)return 5;if(a>=N_WAKE&&a<=N_ENTER||a>=N_TRUE&&a<=N_TRUE+3||a==N_STOPS2)return 0xffffffff00000000;if(a==N_WALL)return ~(u64)0;if(a==N_MORE)return 5|64;if(a==N_CR0_ON)return 0x80000021;if(a==N_CR0_MAY)return 0xffffffff;if(a==N_CR4_ON)return 0x2000;if(a==N_CR4_MAY)return 0x3727ff;return num[num_at(a)];}
    if(which==DO_SET_INSIDE){num[num_at(a)]=b;return 0;} if(strict_&&!engine_on&&(which==DO_READ||which==DO_WRITE||which==DO_FORGET||which==DO_FORGET_ROOM||which==DO_GO)){printf("NATIVE 0: order %llu (%llx) while the room maker is off: a real processor stops the whole PC\n",which,a);fflush(stdout);abort();}
    if(which==DO_READ)return nb[a&65535]; if(which==DO_WRITE){nb[a&65535]=b;return 0;}
    if(which==DO_GET_CR0)return 0x80000033;if(which==DO_GET_CR3)return 0x1000;if(which==DO_GET_CR4)return 0x668;if(which==DO_GET_X)return 7;
    if(which==DO_LISTS){memset((void*)a,0,44);put16(a,0x47);put64(a+2,(u64)gdt);return 0;} if(which==DO_GET_DEBUG){memset((void*)a,0,40);return 0;} if(which==DO_GO)return GO(); return 0;
}
// OUR SCREEN, 1366 by 768 dots (guided.c has a smaller one: it's quicker): everything handed over must lie in Mantle's own memory, and on the screen
#ifndef S_WIDE
#define S_WIDE 1366
#define S_HIGH 768
#endif
static u64 G[8],G_mode[8],G_about[8]; static u8 screen_dots[S_WIDE*S_HIGH*4];
static u64 blt_(u64 me__,u64 from,u64 how,u64 fx,u64 fy,u64 x,u64 y,u64 w,u64 h,u64 line){if(how!=1&&(x+w>S_WIDE||y+h>S_HIGH||x>S_WIDE||y>S_HIGH)||how>2){fprintf(stderr,"OUTSIDE THE SCREEN: %llu %llu %llu %llu\n",x,y,w,h);abort();}if(how==1)return 0;for(u64 j=0;j<h;j++){u8*t=screen_dots+((y+j)*S_WIDE+x)*4;if(how==0)for(u64 i=0;i<w;i++)put32((u64)t+i*4,get32(from));else memcpy(t,(u8*)from+(fy+j)*line+fx*4,w*4);}return 0;}
static u64 find_(A){if(memcmp((void*)a,name_screen,16))return 14;put64(c,(u64)G);return 0;}
static u64 T[64],B[64],R[64],C[64],K[64],M[16],RT[16],me_[16];
static u8*ovmf; static u64 disk_big(char*n,u64 size){u8*d=malloc(size);for(u64 i=0;i+8<=size;i+=8)put64((u64)d+i,s_());put16((u64)d+510,0xaa55);u64 r=write_file((u8*)n,d,size);free(d);return r;}
// Golem's door for the sound (carry_now, words 4, 5, 7 and 8): every byte it's given must lie in Mantle's own memory, and only so many, and only with the right
static u64 sounds_; static u64 golem_(A){u64 n=b,what=get64(n); if(what==7){u64 p=get64(n+8),k=get64(n+16); if(k>2048||k&3||!may_real()){fprintf(stderr,"OUTSIDE THE RIGHT: sound of %llu bytes\n",k);abort();} static u8 to[2048]; memcpy(to,(void*)p,k); sounds_+=k; return 1+rand()%5000;} return what==4||what==5||what==8;}
static void begin_(void)                                   // the firmware, its tables, and our screen
{
 for(int i=0;i<64;i++)B[i]=(u64)yes_;B[5]=(u64)pages;B[6]=(u64)pfree;B[8]=(u64)pool;B[9]=(u64)pfree;B[31]=(u64)stall_;B[40]=(u64)find_;G[2]=(u64)blt_;G[3]=(u64)G_mode;G_mode[1]=(u64)G_about;put32((u64)G_about+4,S_WIDE);put32((u64)G_about+8,S_HIGH);B[19]=(u64)no_;
 C[1]=(u64)out_;for(int i=2;i<9;i++)C[i]=(u64)yes_;C[9]=(u64)M;K[1]=(u64)no_;R[3]=(u64)when_;T[8]=(u64)C;T[6]=(u64)K;T[12]=(u64)B;T[11]=(u64)R;RT[1]=(u64)fopen_;root=(u64)RT;
 system_table=(u64)T;boot=(u64)B;runtime=(u64)R;screen=(u64)C;keys=(u64)K;columns=170;rows=36;all_rows=40;orders=1;said=take(SAID_ROOM+8);dice=77;watch_start();door_golem=(u64)golem_;
}
static u64 loaded,saves;
static void disks_(void)
{
 disk_big("mantle\\disks\\small.img",65536);disk_big("mantle\\disks\\floppy.img",1474560);disk_big("mantle\\disks\\cd.iso",2048*40+500);
#ifdef BIG
 disk_big("mantle\\disks\\big.img",0x80000); disk_big("mantle\\disks\\big.img.2",300000); disk_big("mantle\\disks\\big.img.4",0x80000); write_file((u8*)"mantle\\disks\\big.img.size",(u8*)"2400256",7);      // (the third is missing, the second too short: both count as zeros)
#else
 disk_big("mantle\\disks\\big.img",1500000+roll(3)*512);
#endif
 shared_new((u8*)"box",9); write_file((u8*)"mantle\\rooms\\r.txt",(u8*)"internet yes\nshared box\nsound yes\nmemory 64\nreal sound yes\n",59);
}
static int one_room(u64 s,u64 r)                          // a room from nothing to its end. 1 = something is wrong
{
  strict_=1;
  dice=(s+r)*0x9e3779b97f4a7c15|1;for(int i=0;i<8;i++)roll(2);srand(s+r);row_tells=(s+r)&1;fresh_as=(u64[]){2,2,1,5}[(s+r)>>1&3];todo_n=todo_at=0;memset(nb,0,sizeof nb);memset(num,0,sizeof num);speaker_last=0;
  if(getenv("SAY")){fprintf(stderr,"room %llu\n",s+r);} may_default();if(roll(3))may_read((u8*)"r");if(roll(2))put64((u64)may_next+MA_BIG,1);u64 kind=roll(5),made; if(kind==1)PLAIN(made=attack_bios_make());else PLAIN(made=attack_make(roll(2))); may_default(); if(!made){printf("not made\n");return 1;}
  if(kind>1){u64 w=BIG_MORE(roll(5));if(w<2)made=disk_put((u8*)"small.img");if(w==2)made=disk_put((u8*)"floppy.img");if(w==4){big_from=0x100000;big_many=16;made=disk_put((u8*)"big.img");big_from=0x4000000;}if(w==3){made=disk_put((u8*)"small.img")&&disk_put((u8*)"cd.iso");}if(!made){printf("no disk\n");return 1;}if(BOX&&may_shared())shared_put((u8*)"box",0);if(roll(3))put64(room_note+NOTE_KIND,KIND_PC);plugs_start();if(roll(2))picture_mode((u64[]){18,18,16,19,6,4}[roll(6)],1);}
  with_screen=roll(2); bad_pen=roll(4)?0:3+roll(40); u64 steps=1+roll(4);
  for(u64 q=0;q<steps&&room_note;q++){ for(int z=0;z<ROUNDS;z++){chip_put(C_RESTS,0);room_run(20);if(roll(9)==0)key_into(roll(300));}      // (it "crashed"? Then on, all the same)
   if(!wall_right()){printf("THE WALL LEADS OUTSIDE: %llx, room %llu\n",wall_hole,s+r);return 1;} screen_draw(0);picture_draw(roll(2)); if(roll(4)==0){if(roll(2)){picture_big(256+(u64)big_numbers[roll(big_many_())],roll(2));card_big_put(V_FROM,picture_memory()-roll(100000));if(roll(2))card_big_put(V_LINE,roll(picture_memory()));}if(shot_room_now())delete(shot_path);}      // (F7: mantle/view/shot.c)
   u64 w=roll(4); if(w==0)break; if(roll(3)==0){picture_big(256+(u64)big_numbers[roll(big_many_())],roll(2));screen_draw(1);} room_pause(); screen_line((u8*)" saving ...");      // (as room_session does it)
   u64 had=w==1&&save_room(); if(had)saves++;
   if(had&&roll(2)&&load_from((u8*)save_path(save_name)))loaded++; if(had)delete(save_path(save_name)); if(!room_note||!room_at||!room_wake())break; }
  room_end(); bad_pen=0; return 0;
}
// BIG DISKS BESIDE A PLAIN COPY (native.sh SEED ROOMS big): the guards only see steps outside. This sees wrong bytes: pieces are written and read all over a big disk with few boxes, and each must be as in a copy that is just one row of memory. In between the room stands still, goes on, is saved and loaded.
static int big_dice(u64 s)
{
  dice=s*0x9e3779b97f4a7c15|1;for(int i=0;i<8;i++)roll(2);srand(s);memset(nb,0,sizeof nb);memset(num,0,sizeof num);may_default();if(!attack_make(0))return 1;big_from=0x100000;big_many=16;u64 made=disk_put((u8*)"big.img");big_from=0x4000000;if(!made||!drive_big(DRIVE_DISK))return 1;
  u64 size=disk_(D_SIZE);u8*is=calloc(size,1),*box=malloc(400000);for(u64 i=0;i<size;i+=big_one())if(big_had(DRIVE_DISK,i/big_one())){u64 n=big_had(DRIVE_DISK,i/big_one());if(!big_reads(DRIVE_DISK,i,is+i,n))return 1;}
  put64(room_note+NOTE_KIND,KIND_PC);int bad=0;
  for(u64 k=0;k<400&&!bad;k++){
   u64 n=1+roll(roll(8)?9000:300000),at=roll(4)?roll(size/512)*512:roll(size);if(n>size-at)n=size-at; u64 w=roll(3)==0;if(w){for(u64 i=0;i<n;i++)box[i]=(u8)rand();memcpy(is+at,box,n);if(!drive_in(DRIVE_DISK,at,box,n))bad=1;}
   else{memset(box,0,n);if(!drive_out(DRIVE_DISK,at,box,n))bad=2;else if(memcmp(box,is+at,n))bad=3;}
   if(roll(60)==0){room_pause();drives_rest();if(roll(2)){if(!save_room())bad=4;else{if(!load_from((u8*)save_path(save_name)))bad=5;delete(save_path(save_name));if(!room_note)return 1;}}if(!room_wake())bad=6;}
   if(bad)printf("A BIG DISK IS WRONG (%d): step %llu, place %llu, %llu bytes, seed %llu\n",bad,k,at,n,s);}
  free(is);free(box);room_end();return bad;
}
int main(int n,char**v){
 u64 s=atoi(v[1]),many=atoi(v[2]);loud=n>3; begin_(); disks_();
 if(n>3&&!strcmp(v[3],"saves")){loud=1;for(u64 q=0;q<2;q++){attack_big_=q;u64 r=attack(s,many,2);if(!r)return 1;}puts("NATIVE 1: saves");return 0;}
 if(n>3&&!strcmp(v[3],"big")){loud=0;for(u64 r=0;r<many;r++)if(big_dice(s+r)){puts("NATIVE 0: big disks");return 1;}printf("NATIVE 1: %llu big disks as their copies\n",many);return 0;}
 if(n>3&&!strcmp(v[3],"net")){loud=0;for(u64 r=0;r<many;r++)if(!net_attack(s+r,20000)){printf("NATIVE 0: net, seed %llu\n",s+r);return 1;}printf("NATIVE 1: %llu times 40000 wild packets\n",many);return 0;}
 if(n>3&&!strcmp(v[3],"parts")){loud=1;u64 r=attack_settings(s,many*100)&&attack_big(s,many*10);printf("NATIVE %llu: parts\n",r);return !r;}

 for(u64 r=0;r<many;r++){if(one_room(s,r))return 1;
  if(r%50==49){fprintf(stderr,".");}}
 printf("\nNATIVE 1: %llu rooms, %llu answers, %llu saves, %llu loaded. Why: ",many,goes,saves,loaded);for(int i=0;i<70;i++)if(kinds_[i])printf("%dx%llu ",i,kinds_[i]);printf("sound %llu KB\n",sounds_/1024);return 0; }
