// heard.c: for fake.c with HEAR=1 (sound.sh): a stand-in for Golem's driver that keeps every number of the room's sound card, and compares them with what the player in the room put in (sound-play.c). Nothing sounds here.
static u8 h_all[4000000]; static u64 h_n,h_asked,h_woken,h_slept,h_wrong,h_since,h_waits;
static u64 h_golem(u64 h,u64 n,u64 c,u64 d,u64 e,u64 f,u64 g,u64 i,u64 j,u64 k){ u64 what=get64(n); if(h!=CARRY)return 0; if(what==8){h_woken++;h_waits=0;return 1;} if(what==5){h_slept++;return 1;} if(what!=7)return 0;
 u64 p=get64(n+8),m=get64(n+16); h_asked++; if(m>2048||m&3||!may_real()){h_wrong++;return 0;} u64 went=(ticks()-h_since)*48/ticks_ms; h_since=ticks(); if(h_waits<=went){if(!m)return 1;h_waits=1920;}else h_waits=h_waits-went; if(h_n+m<sizeof h_all)copy(h_all+h_n,(u8*)p,m); h_n+=m; h_waits+=m/4; return 1+h_waits; }
static u64 h_want(u64 yes,char*w){want(yes,w);return yes;}
static u64 h_number(u64 i){return (i*40503^(i>>7)*30011^i>>3)&0xffff;}
// where does a row begin, and how long does it go on without a single wrong number?
static u64 h_row(u64*at){ for(u64 i=0;i+8<h_n/2;i+=2){u64 k=0;while(k<8&&get16((u64)h_all+(i+k)*2)==h_number(k))k++;if(k<8)continue;while(i+k<h_n/2&&k<288000&&get16((u64)h_all+(i+k)*2)==h_number(k))k++;*at=i/2;return k;} return 0; }
static u64 h_until(u8*t,u64 seconds){ for(u64 i=0;i<seconds*10&&!linux_said(t);i++){room_run(100);alarm_clock(60);if(ended!=E_HUNG)break;} return linux_said(t); }
static u64 hear_test(void){ u64 ok=1;
 watch_start(); door_golem=(u64)h_golem; put64((u64)may_next+MA_REAL,1); if(MEGA)room_wants=(u64)MEGA<<20; if(!disk_start((u8*)DISK)){room_end();return 0;} may_default(); said_size=0;
 u64 up=h_until((u8*)"SOUND PLAYED",LONG); show_n(said,said_size); show((u8*)"\n"); if(!up){how_it_ended();show_screen();room_end();return 0;}
 u64 at=0,k=h_row(&at); ok=h_want(k==288000,"the row that Linux played came out of the room, whole, in order, to the last bit")&&ok; show((u8*)"     it began at moment "); show_number(at); show((u8*)", so many numbers of it are right: "); show_number(k); show((u8*)" of 288000. Golem was asked "); show_number(h_asked); show((u8*)" times\n");
 ok=h_want(!h_wrong&&h_woken==1,"Golem was woken once, and never given anything wrong")&&ok; said_size=0; u64 over=h_until((u8*)"SOUNDTEST IS OVER",120); show_n(said,said_size); show((u8*)"\n"); ok=h_want(over&&linux_said((u8*)"nothing came")&&!linux_said((u8*)"SOMETHING"),"whoever records there gets nothing")&&ok;
 room_pause(); ok=h_want(h_slept==1,"the room stands still: the PC's sound chip may sleep")&&ok; ok=h_want(save_room()&&load_room()&&room_wake(),"saved and loaded")&&ok; said_size=0; ok=h_want(h_until((u8*)"STILL HERE",60),"and Linux goes on")&&ok; room_end();
 show((u8*)"---- a room that may not ----\n"); u64 had=h_n,woke=h_woken; if(!disk_start((u8*)DISK)){room_end();return 0;} said_size=0; up=h_until((u8*)"SOUNDTEST IS OVER",LONG); show_n(said,said_size); show((u8*)"\n"); ok=h_want(up&&linux_said((u8*)"NO SOUND CARD HERE"),"it finds no sound card")&&ok; ok=h_want(h_n==had&&h_woken==woke,"and the PC's sound chip isn't touched")&&ok; room_end(); return ok; }
