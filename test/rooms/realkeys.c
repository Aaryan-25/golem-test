// realkeys.c: a keyboard as the real Dell has it, for fake.c (HOLD=1 test/rooms/run.sh 200 </dev/null, without a disk): do the keys you press yourself reach a room, and do F12, a held Esc and F10 always lead out of it?
// THE PRETEND KEYBOARD sends the numbers of real keys, and repeats a held one. THE PRETEND FIRMWARE has its own driver: it takes them one by one, and makes letters of them.
// THE THIEF: if Mantle ever reads door 60 itself (that was the order 912 in mantle/chips/orders.c until 24 Dec), the firmware loses the next number, as on a real PC when it comes just then. None may get lost.
static u64 rk_code[400],rk_at[400],rk_n,rk_i,rk_from,rk_stolen,rk_shift,rk_far,rk_on;      // the row of numbers, and when each comes
static u64 rk_time; static u64 rk_delay=500,rk_rate=92;
static void rk_new(void){rk_n=rk_i=rk_from=rk_time=rk_shift=rk_far=0;rk_time=1500;rk_on=1;}
static void rk_byte(u64 c,u64 t){if(rk_n<400){rk_code[rk_n]=c;rk_at[rk_n++]=t;}}
static void rk_key(u64 c,u64 held,u64 after){rk_byte(c,rk_time);if(rk_rate)for(u64 t=rk_delay;t<held;t+=rk_rate)rk_byte(c,rk_time+t);rk_byte(c+128,rk_time+held);rk_time+=held+after;}
static void rk_type(u8*w){u8*a=plain_keys(),*b=shift_keys();for(;*w;w++)for(u64 i=2;i<58;i++){if(a[i]==*w&&*w!=' '){rk_key(i,70,90);break;}if(b[i]==*w&&*w!=' '){rk_byte(42,rk_time);rk_time+=30;rk_key(i,70,30);rk_byte(170,rk_time);rk_time+=60;break;}}}
static u64 rk_read(u64 me_,u64 k,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j){
 if(!rk_on||!ticks_ms)return 1; if(!rk_from)rk_from=ticks();
 while(rk_i<rk_n&&(ticks()-rk_from)/ticks_ms>=rk_at[rk_i]){u64 v=rk_code[rk_i++];put64(k,0);
  if(v==42||v==170){rk_shift=v==42;continue;} if(v>128)continue;
  if(v==1){put16(k,23);return 0;} if(v>=59&&v<=68){put16(k,v-59+11);return 0;} if(v==87||v==88){put16(k,v-87+21);return 0;}
  if(v<58){put16(k+2,rk_shift?shift_keys()[v]:plain_keys()[v]);return 0;}}
 if(with_screen&&rk_i>=rk_n&&(ticks()-rk_from)/ticks_ms>rk_time+5000){put64(k,0);put16(k,20);return 0;}      // (it should have ended long ago: F10, so the bench itself never hangs)
 return 1;}
static void rk_thief(void){rk_stolen++;if(rk_i<rk_n)rk_i++;}
static u64 rk_room(u64 n,u8*words,u8*see,char*what){
 u64 stolen=rk_stolen,t=ticks();page_text=take(RECORD_SIZE);page_length=0;n=room_session(n,words,0);t=(ticks()-t)/ticks_ms;u8*p=page_text;page_text=0;give(p);
 u64 good_=see?n&&on_screen(see):!n; u64 all=rk_i==rk_n; want(good_&&all&&t<rk_time+3000&&rk_stolen==stolen,what);show((u8*)"        after ");show_number(t);show((u8*)" ms; numbers taken from the firmware: ");show_number(rk_stolen-stolen);show((u8*)"\n");if(!good_&&n)show_screen();return n;}
static u64 rk_test(char*what,u64 most){u64 stolen=rk_stolen,t=ticks();keys_test();t=(ticks()-t)/ticks_ms;want(t<most&&rk_stolen==stolen,what);show((u8*)"        after ");show_number(t);show((u8*)" ms\n");return t;}
static u64 rk_all(void){
 desk=(u8*)take(8192);fill(desk,0,8192);B[40]=(u64)nokey;K[1]=(u64)rk_read;watch_start();
 rk_new();rk_key(1,80,900);rk_type((u8*)"aB");rk_key(1,60,60);rk_type((u8*)"c");rk_key(1,70,1000);rk_type((u8*)"d");rk_key(1,700,0);rk_i=0;u64 n=rk_room(0,(u8*)"new",(u8*)"aBcd","a new room: letters, short Escs, then Esc held");if(!n)return 0;
 rk_new();rk_type((u8*)"eF");rk_key(88,70,0);rk_n--;n=rk_room(n,(u8*)"",(u8*)"aBcdeF","GO ON: more letters, then F12");if(!n)return 0;
 rk_new();rk_key(59,70,100);rk_type((u8*)"g");rk_key(1,60,120);rk_key(88,70,0);rk_n--;n=rk_room(n,(u8*)"",(u8*)"aBcdeFg","GO ON: F1, a letter, a short Esc and F12 right behind it");if(!n)return 0;
 {u64 had=saves_count();u64 m=room_session(n,(u8*)"save",0);want(m==n&&saves_count()==had+1,"mantle room save: the room that waits is saved, and still waits");want(!room_session(0,(u8*)"save",0)&&saves_count()==had+1,"... and without a room that waits, nothing is saved");}
 rk_new();rk_key(88,70,0);rk_n--;n=rk_room(n,(u8*)"load",(u8*)"aBcdeFg","... and that save can be loaded");if(!n)return 0;
 rk_rate=0;rk_new();rk_type((u8*)"h");for(u64 i=0;i<5;i++)rk_key(1,60,120);rk_n--;n=rk_room(n,(u8*)"",(u8*)"aBcdeFgh","a keyboard that never repeats: five times Esc");if(!n)return 0;rk_rate=92;
 rk_new();rk_type((u8*)"i");rk_key(68,70,0);rk_n--;n=rk_room(n,(u8*)"",0,"F10: the room is gone");if(n)return 0;
 rk_new();rk_key(1,80,1200);rk_key(30,70,100);rk_key(1,900,900);rk_key(1,70,90);rk_key(1,70,1100);rk_key(88,70,600);rk_key(68,70,0);rk_test("mantle keys: Esc short, a letter, held, twice, F12, F10",12000);
 rk_new();for(u64 i=0;i<5;i++)rk_key(30,70,130);rk_test("mantle keys: the same letter five times",4000);
 rk_new();for(u64 i=0;i<5;i++)rk_key(1,60,120);rk_test("mantle keys: Esc five times",4000);
 rk_on=0;u64 t=rk_test("mantle keys: no key at all: over by itself",33000);want(t>=29000,"... after its 30 seconds");
 return ok_all;}
