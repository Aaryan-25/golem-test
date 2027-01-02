// heavy.c: a big disk, and steps to do with it, for test/rooms/run.sh (HEAVY="..."). run.sh says what the steps mean.
#include "steps.h"
static void h_run(u64 s){for(u64 i=0;i<s*10;i++){room_run(100);if(ended!=E_HUNG)return;alarm_clock(60);}}
static u64 h_number(u8**s){u64 minus=0,n=0;while(**s==' ')(*s)++;if(**s=='-'){minus=1;(*s)++;}while(is_number(**s)){n=n*10+**s-'0';(*s)++;}if(minus)return (u64)0-n;return n;}
static u64 heavy_test(void){
 if(!linux_in())return 0; said=take(SAID_ROOM+8); orders_start(); look(); watch_start(); if(MEGA)room_wants=(u64)MEGA<<20;
#ifdef NET
 R[3]=(u64)w_clock; if(NET!=4)door_golem=(u64)world; put64((u64)may_next+MA_INTERNET,NET!=0);      // (NET=4: it may go out, but the laptop is offline)
#endif
#if defined(HASDISK)&&!defined(NET)
 R[3]=(u64)w_clock;
#endif
 u64 t0=ticks(); u8*name_=(u8*)DISK;
#ifdef SETTINGS
 make_folder((u8*)"mantle\\rooms"); write_file((u8*)"mantle\\rooms\\own.txt",settings_,length(settings_)); if(!may_read((u8*)"own")||!*may_disk()){show((u8*)"(its settings can't be read)\n");return 0;} name_=take(100); copy(name_,may_disk(),length(may_disk())+1); show((u8*)"settings: disk "); show(name_); show((u8*)", MB "); show_number(may_memory()); show((u8*)", internet "); show_number(may_internet()); show((u8*)"\n");
#endif
#ifdef HASDISK
 {u8*b=take(100);b[0]=0;add(b,(u8*)"own.img ");add(b,name_);name_=b;}      // (HASDISK: a disk that has something on it already lies beside the CD)
#endif
#ifdef NEWDISK
 {u8*w=take(20);w[0]=0;add(w,(u8*)"try ");add_number(w,NEWDISK,0);disk_new(w);u8*b=take(100);b[0]=0;add(b,(u8*)"try.img ");add(b,name_);name_=b;}      // (NEWDISK=2: an empty disk of 2 GB beside the CD: for a system that wants to be installed)
#endif
 if(!disk_start(name_)){room_end();return 0;} may_default(); u64 went=1; u8*s=steps;
#ifdef BIGPEN
 static u8 told[512], news[512]; u64 heard=0;      // LIVE STEPS: the step "live" doesn't end. It looks each pretend second whether the building computer has put a new step into sector 2047 of the bench's disk (test/rooms/say.py): 8 bytes its number, then the step
#endif
 while(*s){
#ifdef BIGPEN
  if(starts(s,(u8*)"live")){sector(2047,(u64)news);if(get64((u64)news)!=heard){copy(told,news,512);heard=get64((u64)told);told[500]=0;u64 q=0;while(told[8+q])q++;copy(told+8+q,(u8*)"|live",6);s=told+8;}else{room_run(1000);alarm_clock(60);if(ended==E_HUNG)continue;}}
#endif
  show((u8*)"\nSTEP at "); show_number((ticks()-t0)/ticks_ms/1000); show((u8*)" s: "); u64 n=0; while(s[n]&&s[n]!='|')n++; show_n(s,n); show((u8*)"\n"); u8*next=s+n+(s[n]!=0);
  if(starts(s,(u8*)"up ")){s+=3;u64 k=h_number(&s);u64 up=0;for(u64 i=0;i<k*10&&!up;i++){room_run(100);if(ended!=E_HUNG)break;alarm_clock(60);up=linux_said((u8*)"LINUX IS UP");}if(!up)went=0;how_it_ended();}
  else if(starts(s,(u8*)"wait ")){s+=5;h_run(h_number(&s));}
  else if(starts(s,(u8*)"keys ")){for(u64 i=5;i<n;i++){u64 c=s[i];if(c=='~')c=13;if(c=='!')c='|';if(c=='^')key_press(1);else key_into(c);room_run(60);}}
#ifdef PIC
  else if(starts(s,(u8*)"shot"))shot();
#endif
  else if(starts(s,(u8*)"F ")){s+=2;key_press(58+h_number(&s));room_run(60);}
  else if(starts(s,(u8*)"far ")){s+=4;far_key(h_number(&s));room_run(60);}
  else if(starts(s,(u8*)"live"));
  else if(starts(s,(u8*)"mouse ")){s+=6;u64 k=h_number(&s),x=h_number(&s),y=h_number(&s);for(u64 i=0;i<k;i++){mouse_moved(x,y,0);room_run(40);}}
  else if(starts(s,(u8*)"click")){mouse_moved(0,0,1);room_run(100);mouse_moved(0,0,0);room_run(100);}
  else if(starts(s,(u8*)"save")){room_pause();u64 m=disk_marks((u8*)room_at,room_size),t=ticks(),a=save_room(),t1=ticks(),b=0,same_=0,c=0;show((u8*)"save_room ");show_number(a);show((u8*)", KB ");show_number(save_size/1024);show((u8*)", ms ");show_number((t1-t)/ticks_ms);
   if(a){t=ticks();b=load_room();t1=ticks();show((u8*)"\nload_room ");show_number(b);show((u8*)", ms ");show_number((t1-t)/ticks_ms);}
   if(b){same_=disk_marks((u8*)room_at,room_size)==m;show((u8*)", its memory is as before: ");show_number(same_);c=room_wake();show((u8*)"\nroom_wake ");show_number(c);}
   show((u8*)"\nsaved and loaded: ");show_number(c&&same_);show((u8*)"\n");if(!c||!same_){went=0;break;}}
  // keep: its last moment is written down, as when Lantern comes; and it goes on. keepback: the same, then the PC is "switched off", and the room comes back from there
  else if(starts(s,(u8*)"keep")){u64 back=starts(s,(u8*)"keepback");room_pause();u64 m=disk_marks((u8*)room_at,room_size),t=ticks(),a=keep_room(0);show((u8*)"keep_room ");show_number(a);show((u8*)", KB written ");show_number(keep_wrote/1024);show((u8*)", ms ");show_number((ticks()-t)/ticks_ms);u64 c=a==1;
   if(c&&back){memory_wipe();note_wipe();t=ticks();c=load_last((u8*)"own");show((u8*)"\nload_last ");show_number(c);show((u8*)", ms ");show_number((ticks()-t)/ticks_ms);if(c){u64 q=disk_marks((u8*)room_at,room_size)==m;show((u8*)", its memory is as before: ");show_number(q);c=q;}}
   if(c)c=room_wake();show((u8*)"\nkept: ");show_number(c);show((u8*)"\n");if(!c){went=0;break;}}
  // give NAME: a file of 300 KB for the room, which stands still: on its CD
  else if(starts(s,(u8*)"give ")){u8 w[80];u64 i=0;for(;i+5<n&&i<70;i++)w[i]=s[5+i];w[i]=0;u8*q=take(300000);for(u64 k=0;k<300000;k++)q[k]=k%64==63?10:'a'+k/64%26;u8 f[100];f[0]=0;add(f,(u8*)"mantle\\shared\\");add(f,w);write_file(f,q,300000);room_pause();u64 a=room_give(w);u64 c=room_wake();if(!a||!c){went=0;break;}}
  else if(starts(s,(u8*)"full ")){s+=5;u64 k=h_number(&s);pen_left=k==999?(u64)-1:k<<20;}
  else if(starts(s,(u8*)"cramped")){room_pause();u64 t=ticks(),a=save_room();show((u8*)"save_room ");show_number(a);show((u8*)", ms ");show_number((ticks()-t)/ticks_ms);u64 left_=0;for(u64 i=0;i<32;i++)if(F[i].there&&ends_with((u8*)F[i].n,(u8*)".new"))left_++;u64 saves_=saves_count(),w=room_wake();show((u8*)", half files left ");show_number(left_);show((u8*)", saves there ");show_number(saves_);show((u8*)", the room goes on ");show_number(w);show((u8*)"\n");if(a||left_||!w){went=0;break;}}
  else if(starts(s,(u8*)"fill ")){s+=5;u64 k=h_number(&s),v=88172645463325252;if((k+16)<<20>room_size)went=0;else for(u64 i=0;i<k<<17;i++){v=v*6364136223846793005+1442695040888963407;put64(room_at+0x1000000+i*8,v);}}
  else if(starts(s,(u8*)"write ")||starts(s,(u8*)"check ")){u64 w=*s=='w',bad=0;s+=6;u64 k=h_number(&s);u8*p=take(PAGE);for(u64 i=0;i<k*256;i++){u64 at=(i+256)*PAGE;if(w){for(u64 q=0;q<PAGE;q+=8)put64((u64)p+q,at*0x9e3779b97f4a7c15+q);if(!drive_in(DRIVE_DISK,at,p,PAGE))bad++;}else{if(!drive_out(DRIVE_DISK,at,p,PAGE))bad++;else for(u64 q=0;q<PAGE;q+=8)if(get64((u64)p+q)!=at*0x9e3779b97f4a7c15+q){bad++;break;}}}give(p);show((u8*)"wrong pieces: ");show_number(bad);show((u8*)", in the file of changes: ");show_number(disk_(D_PLACES));show((u8*)"\n");if(bad)went=0;}
  else if(starts(s,(u8*)"log")){if(!write_file((u8*)"mantle\\net\\log.txt",(u8*)"a line",6))went=0;}
  else if(starts(s,(u8*)"text"))show_screen();
  else if(starts(s,(u8*)"count")){static u8*w[]={"quick reads","their sectors","quick writes","their sectors","slow reads","their sectors","slow writes","their sectors","firmware reads","their bytes","firmware writes","their bytes","CD reads","their bytes"};
   show((u8*)"COUNT");for(u64 i=0;i<14;i++){show((u8*)" | ");show(w[i]);show((u8*)" ");show_number(cnt_[i]);cnt_[i]=0;}show((u8*)"\n");how_it_ended();
   for(u64 k=0;k<30;k++){u64 m=0;for(u64 i=0;i<4096;i++)if(who_n[i]>who_n[m])m=i;if(!who_n[m])break;show((u8*)"        reason ");show_number(who_at[m]>>48);show((u8*)" at ");show_hex(who_at[m]&0xffffffffffff,10);show((u8*)" x ");show_number(who_n[m]);show((u8*)"\n");who_n[m]=0;}for(u64 i=0;i<4096;i++){who_n[i]=0;who_at[i]=0;}for(u64 i=0;i<70;i++)stops_for[i]=0;}
  else if(starts(s,(u8*)"rest")){for(u64 i=0;i<70;i++)stops_for[i]=0;rest_ticks=0;
#ifdef WHO
   for(u64 i=0;i<4096;i++){who_n[i]=0;who_at[i]=0;}
#endif
   u64 t=ticks();room_run(3000);t=ticks()-t;show((u8*)"rests ");show_number(rest_ticks*100/t);show((u8*)"%\n");how_it_ended();
#ifdef WHO
   for(u64 k=0;k<14;k++){u64 m=0;for(u64 i=0;i<4096;i++)if(who_n[i]>who_n[m])m=i;if(!who_n[m])break;show((u8*)"        reason ");show_number(who_at[m]>>48);show((u8*)" at ");show_hex(who_at[m]&0xffffffffffff,10);show((u8*)" x ");show_number(who_n[m]);show((u8*)"\n");who_n[m]=0;}for(u64 i=0;i<4096;i++){who_n[i]=0;who_at[i]=0;}
#endif
  }
  else {show((u8*)"(no such step)\n");went=0;}
  if(ended!=E_HUNG&&ended!=E_NONE){how_it_ended();show_screen();
#ifdef PIC
   shot();
#endif
   went=0;break;}
  s=next;
 }
 show((u8*)"\n"); how_it_ended(); room_end(); return went;}
