// drives.c: tries the drives of a room (mantle/drives/ide.c, keep.c, shared.c) in the pretend PC of fake.c. drives.sh says how it's used.
static u64 said_(u8*cmd,u8*want,u64 ms){type_in(cmd);type_in((u8*)"\r");for(u64 i=0;i<ms/250;i++){room_run(250);if(on_screen(want)){show((u8*)"  ok    ");show_line(cmd);return 1;}if(ended!=E_HUNG)break;}show((u8*)"  BAD   ");show_line(cmd);show_screen();how_it_ended();return 0;}
// share_: the next room has settings of its own (a file), which allow the shared folder "box" and 64 MB
static void share_(void){write_file((u8*)"mantle\\rooms\\box.txt",(u8*)"shared box\n",11);may_read((u8*)"box");}
static u64 up_most=1500; static u64 up_(u8*names,u8*shared_){u64 t=ticks();may_default();if(shared_)share_();if(!disk_start(names))return 0;may_default();if(shared_&&!drive_(DRIVE_SHARED,D_AT)){show_line((u8*)"no shared folder");return 0;}for(u64 i=0;i<up_most;i++){room_run(100);if(ended!=E_HUNG)break;if(linux_said((u8*)"LINUX IS UP")){show((u8*)"  ok    up after ms ");show_number((ticks()-t)/ticks_ms);show((u8*)"\n");room_run(1000);return 1;}}how_it_ended();show_n(said,said_size);show_screen();return 0;}
#define TRY(a,b,m) if(!said_((u8*)a,(u8*)b,m)){room_end();return 0;}
static u64 d_ata(void){
 if(!up_((u8*)DISK,0))return 0;
 TRY("dmesg|grep -i -E 'ata|sd'|tail -12;echo e$((1+1))d","e2d",9000) show_screen();
 TRY("clear;mkdir /m;mount /dev/sda2 /m;cat /m/hello.txt","old words",20000)
 TRY("clear;md5sum /m/many.txt|cut -c1-32|cmp - /m/sum.txt&&echo s$((1+1))me","s2me",30000)
 TRY("clear;echo new words $((6*7))>/m/hello.txt;cp /m/many.txt /m/two.txt;umount /m;echo d$((1+1))ne","d2ne",30000)
 room_pause();if(!save_room()){show_line((u8*)"BAD save");return 0;}show((u8*)"        saved KB ");show_number(save_size/1024);show((u8*)"\n");
 if(!room_wake())return 0;
 TRY("clear;mount /dev/sda2 /m;echo later>/m/hello.txt;umount /m;echo l$((1+1))te","l2te",20000)
 room_pause();if(!load_room()||!room_wake()){show_line((u8*)"BAD load");return 0;}
 TRY("clear;mount /dev/sda2 /m;cat /m/hello.txt","new words 42",20000)
 TRY("clear;cmp /m/two.txt /m/many.txt&&echo s$((1+1))me","s2me",30000)
 TRY("clear;umount /m;mount -t vfat /dev/sda1 /m;ls -l /m/linux.bin;echo f>/m/f.txt;sync;echo f$((1+1))t","f2t",20000)
 show_screen();room_end();return 1;}
static u64 d_cd(void){
 if(!up_((u8*)DISK,0))return 0;
 TRY("dmesg|grep -i -E 'ata|sr|cd'|tail -12;echo e$((1+1))d","e2d",9000) show_screen();
 TRY("clear;mkdir /m;mount -r /dev/sr0 /m;cat /m/hello.txt","old words",30000)
 TRY("clear;md5sum /m/many.txt|cut -c1-32|cmp - /m/sum.txt&&echo s$((1+1))me","s2me",40000)
 room_pause();if(!save_room()||!load_room()||!room_wake()){show_line((u8*)"BAD save/load");return 0;}
 TRY("clear;umount /m;mount -r /dev/sr0 /m;cat /m/hello.txt","old words",30000)
 room_end();return 1;}
static u64 d_shared(void){
 if(!shared_new((u8*)"box",9))return 0;shared_words((u8*)"");
 if(!up_((u8*)DISK,(u8*)"box"))return 0;
 TRY("mkdir /m;mount -t vfat /dev/sdb1 /m&&echo from room one $((6*7))>/m/a.txt;umount /m;echo d$((1+1))ne","d2ne",30000)
 room_pause();if(!save_room())return 0;
 room_end();show_line((u8*)"        a second room");
 if(!up_((u8*)DISK,(u8*)"box"))return 0;
 TRY("mkdir /m;mount -t vfat /dev/sdb1 /m;cat /m/a.txt","from room one 42",30000)
 TRY("clear;echo two>/m/b.txt;umount /m;echo d$((1+1))ne","d2ne",30000)
 room_pause();if(!load_room()){show_line((u8*)"BAD load");return 0;}
 show((u8*)"        after loading the first room's save, plugged in (must be 0): ");show_number(drive_(DRIVE_SHARED,D_AT)!=0);show((u8*)"\n");if(drive_(DRIVE_SHARED,D_AT)||!room_wake())return 0;
 TRY("clear;echo g$((1+1))es on","g2es",8000)
 room_end();show_line((u8*)"        a third room, without the shared folder");
 if(!up_((u8*)DISK,0))return 0;
 TRY("ls /dev/sdb||echo n$((1+1))ne","n2ne",9000)
 room_end();return 1;}
extern u64 pen_full;
static u64 d_saves(void){
 if(!typing_start())return 0;room_run(300);type_in((u8*)"one");room_pause();u64 a=save_room();show((u8*)"save ");show_number(a);show((u8*)"\n");saves_show();u8 n[60];copy(n,save_name,60);
 save_words((u8*)"");u8 w[200];w[0]=0;add(w,(u8*)"copy ");add(w,n);add(w,(u8*)" second");save_words(w);save_words((u8*)"rename second third");save_words((u8*)"copy nothere x");save_words((u8*)"copy third ..\\..\\golem");save_words((u8*)"throw ..\\..\\token.txt");save_words((u8*)"rename third third");saves_show();
 u64 k=saves_count();if(k!=2){show_line((u8*)"BAD count");return 0;}
 pen_full=1;ask(runtime,24,0,0,0,0,0,0);u64 full=save_room();save_words((u8*)"copy third fourth");pen_full=0;show((u8*)"with a full pendrive (must be 0): ");show_number(full);show((u8*)"\n");saves_show();if(full||saves_count()!=2)return 0;
 if(!room_wake())return 0;type_in((u8*)" two");if(!on_screen((u8*)"one two"))return 0;room_pause();
 if(!save_pick((u8*)"third")||!load_room()||!room_wake())return 0;room_run(200);if(on_screen((u8*)"two")||!on_screen((u8*)"one"))return 0;room_pause();
 for(u64 i=0;i<32;i++)if(F[i].there&&same((u8*)F[i].n,(u8*)"mantle\\saves\\third.room"))F[i].p[5000]^=1;
 u64 bad_=save_pick((u8*)"third")&&load_room();show((u8*)"a damaged save (must be 0): ");show_number(bad_);show((u8*)"\n");if(bad_||!room_wake())return 0;type_in((u8*)" x");if(!on_screen((u8*)"one x"))return 0;
 save_words((u8*)"throw third");w[0]=0;add(w,(u8*)"throw ");add(w,n);save_words(w);saves_show();room_end();return saves_count()==0;}
// chip: the chip alone, without a system: every way of naming a sector, wrong wishes, restart; and then a million random ones. Nothing around its memory may change.
static void go_(u64 dev,u64 n,u64 l,u64 m,u64 h,u64 order_){ide_out(0x1f6,dev,1);ide_out(0x1f2,n,1);ide_out(0x1f3,l,1);ide_out(0x1f4,m,1);ide_out(0x1f5,h,1);ide_out(0x1f7,order_,1);}
static u64 got_(u64 first,u64 n){u8 b[512];for(u64 k=0;k<n;k++){if(ide_in(0x1f7,1)!=0x58)return 0;for(u64 i=0;i<512;i+=2)put16((u64)b+i,ide_in(0x1f0,2));if(!same_bytes(b,disk_sector(first+k),512))return 0;}return ide_in(0x1f7,1)==0x50;}
#define IS(w,x) if(x){show((u8*)"  ok    ");show_line((u8*)w);}else{show((u8*)"  BAD   ");show_line((u8*)w);fine=0;}
static u64 d_chip(void){
 u64 fine=1;u64 n=300*2048;u8*f=take(n);for(u64 i=0;i<n;i++)f[i]=(u8)(i*7+i/512+i/65536);write_file((u8*)"mantle\\disks\\c.iso",f,n);n=12000*512;f=take(n);for(u64 i=0;i<n;i++)f[i]=(u8)(i*5+i/512+(i/512>>8));write_file((u8*)"mantle\\disks\\d.img",f,n);
 if(!shared_new((u8*)"box",9))return 0;share_();if(!disk_start((u8*)"d.img c.iso")||!drive_(DRIVE_SHARED,D_AT))return 0;
 IS("kind after switching on",ide_in(0x1f7,1)==0x50&&ide_in(0x1f4,1)==0&&ide_in(0x174,1)==0x14&&ide_in(0x175,1)==0xeb)
 go_(0xe0,3,0x34,0x12,0,0x20);IS("by number, 28 bits",got_(0x1234,3))
 go_(0xa3,2,5,7,0,0x20);IS("rings, heads, sectors",got_((7*16+3)*63+4,2))
 go_(0xa5,17,0,0,0,0x91);go_(0xa2,1,17,3,0,0x20);IS("... and counted in another way",got_((3*6+2)*17+16,1))
 go_(0xe0,1,0,0,0,0x20);got_(0,1);ide_out(0x1f6,0x40,1);ide_out(0x1f2,0,1);ide_out(0x1f3,0,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f2,2,1);ide_out(0x1f3,0x99,1);ide_out(0x1f4,8,1);ide_out(0x1f5,0,1);ide_out(0x1f7,0x24,1);IS("by number, 48 bits",got_(0x899,2))
 ide_out(0x3f6,128,1);IS("the older half of a door",ide_in(0x1f3,1)==0&&ide_in(0x1f2,1)==0)
 go_(0xe0,1,0xe0,0x2e,0,0x20);IS("one behind the last sector: an error",ide_in(0x1f7,1)==0x51&&ide_in(0x1f1,1)==16)
 go_(0xe0,2,0xdf,0x2e,0,0x30);IS("writing over the end: an error",ide_in(0x1f7,1)==0x51&&ide_in(0x1f1,1)==16)
 // the quick way: a list of three pieces at 5000: 512 bytes to 20000, 1024 to 30002, 1536 to 41000. Then the same without leave to reach into the memory, over the end of it, with too short a list; and writing
 u64 bm=pci_place(2,4);u64 l_=room_at+0x5000;put64(l_,0x20000|(u64)512<<32);put64(l_+8,0x30002|(u64)1024<<32);put64(l_+16,0x41000|(u64)1536<<32|(u64)1<<63);
 ide_out(bm+4,0x5000,4);ide_out(bm+2,6,1);ide_out(bm,8,1);go_(0xe0,6,7,0,0,0xc8);ide_out(bm,9,1);IS("quick way: not without leave",ide_in(0x1f7,1)==0x58&&(ide_in(bm+2,1)&5)==1)
 pci_out(0xcf8,0x80003904,4);pci_out(0xcfc,5,2);ide_out(bm,8,1);ide_out(bm,9,1);
 IS("quick way: read",ide_in(0x1f7,1)==0x50&&(ide_in(bm+2,1)&7)==4&&same_bytes((u8*)room_at+0x20000,disk_sector(7),512)&&same_bytes((u8*)room_at+0x30002,disk_sector(8),1024)&&same_bytes((u8*)room_at+0x41000,disk_sector(10),1536))
 ide_out(bm+2,4,1);IS("... and said thanks",(ide_in(bm+2,1)&7)==0)
 go_(0xe0,7,7,0,0,0xc8);IS("list too short: an error",ide_in(0x1f7,1)==0x51&&(ide_in(bm+2,1)&7)==6)
 put64(l_+16,(room_size-512)|(u64)1536<<32|(u64)1<<63);go_(0xe0,6,7,0,0,0xc8);IS("over the end of the memory: an error",ide_in(0x1f7,1)==0x51)
 ide_out(bm+4,room_size-4,4);go_(0xe0,6,7,0,0,0xc8);IS("a list outside: an error",ide_in(0x1f7,1)==0x51)
 put64(l_,0x60000|(u64)1<<63);fill((u8*)room_at+0x60000,0x5a,65536);ide_out(bm+4,0x5000,4);ide_out(bm+2,6,1);ide_out(bm,0,1);go_(0xe0,128,0x80,0,0,0xca);ide_out(bm,1,1);IS("quick way: written, 64 KB",ide_in(0x1f7,1)==0x50&&disk_sector(128)[0]==0x5a&&disk_sector(255)[511]==0x5a&&disk_sector(256)[0]!=0x5a&&drive_is_changed(0,16)&&drive_is_changed(0,31)&&!drive_is_changed(0,32))
 // "disk read only yes": the same writing, short and long order, "go" after it and before it: nothing arrives. Reading still works
 {u64 ro=extra(X_MAY)+MA_NO_WRITE;u8 was_=disk_sector(300)[0];u64 no=1;put64(ro,1);for(u64 i=0;i<4;i++){ide_out(bm+2,6,1);ide_out(bm,i&1,1);if(i<2)go_(0xe0,128,44,1,0,0xca);else{go_(0xe0,0,0,0,0,0x40);ide_out(0x1f2,0,1);ide_out(0x1f3,0,1);ide_out(0x1f4,0,1);ide_out(0x1f5,0,1);ide_out(0x1f2,128,1);ide_out(0x1f3,44,1);ide_out(0x1f4,1,1);ide_out(0x1f5,0,1);ide_out(0x1f7,0x35,1);}ide_out(bm,1,1);if(ide_in(0x1f7,1)!=0x51||(ide_in(bm+2,1)&6)!=6||disk_sector(300)[0]!=was_||disk_sector(427)[511]==0x5a)no=0;}
 IS("disk read only: the quick way writes nothing",no&&was_!=0x5a&&!drive_is_changed(0,40))
 ide_out(bm,0,1);ide_out(bm+2,6,1);ide_out(bm,8,1);go_(0xe0,128,44,1,0,0xc8);ide_out(bm,9,1);IS("... but it reads",ide_in(0x1f7,1)==0x50&&same_bytes((u8*)room_at+0x60000,disk_sector(300),65536))
 put64(ro,0);fill((u8*)room_at+0x60000,0x5a,65536);ide_out(bm,0,1);go_(0xe0,128,44,1,0,0xca);ide_out(bm,1,1);IS("... and allowed again, it writes",ide_in(0x1f7,1)==0x50&&disk_sector(300)[0]==0x5a);}
 ide_out(bm,0,1);pci_out(0xcf8,0x80003904,4);pci_out(0xcfc,1,2);
 go_(0xe0,1,9,0,0,0x30);for(u64 i=0;i<128;i++)ide_out(0x1f0,0x01020304+i,4);IS("written",ide_in(0x1f7,1)==0x50&&get32((u64)disk_sector(9)+508)==0x01020304+127&&drive_is_changed(0,1)&&!drive_is_changed(0,0))
 chip_put(C_LINES+L_SIZE+L_ASKED,0);ide_out(0x3f6,2,1);go_(0xe0,1,0,0,0,0x40);IS("no line when it's not wanted",!chip(C_LINES+L_SIZE+L_ASKED));ide_out(0x3f6,0,1);IS("... but later",chip(C_LINES+L_SIZE+L_ASKED)==64)
 ide_out(0x3f6,4,1);IS("busy while the button is held",ide_in(0x3f6,1)==128);ide_out(0x3f6,0,1);IS("restarted",ide_in(0x1f7,1)==0x50&&ide_in(0x1f1,1)==1&&ide_in(0x1f2,1)==1)
 u8*x=(u8*)extra(0);u64 rest=0;for(u64 i=0;i<EXTRA_SIZE;i++)if((i<X_IDE||i>=X_IDE+65536)&&x[i]){x[i]=0;}
 u64 mark_=all_marks((u8*)drive_(2,D_AT),drive_(2,D_SIZE));u64 room_=all_marks((u8*)room_at,room_size);dice=77;u8*tail=drive_list(0)+disk_pages(disk_pages(disk_(D_SIZE)))*0+disk_pages(disk_(D_SIZE));
 u8 o[24]={0x20,0x24,0xc4,0x29,0x30,0x34,0xc5,0x39,0x40,0x91,0xc6,0xec,0xa1,0xa0,0xa0,0xa0,0xef,8,0x90,0xf8,0xe5,0x21,0x31,0xa0};u8 pk[16]={0x28,0xa8,0x43,0x5a,0x1a,0x12,3,0x25,0,0x28,0x28,0xa8,0x46,0x4a,0x43,0x1b};
 for(u64 i=0;i<400000;i++){u64 c=0x1f0-roll(2)*128;u64 k=roll(16);if(k==0)ide_out(c+7,o[roll(24)],1);else if(k==1)ide_out(c+0x206,roll(256),1);else if(k<8){u64 v=roll(256);if(roll(2))v=roll(4);ide_out(c+1+roll(6),v,1);}else if(k==8)ide_in(c+roll(8),1<<roll(3));else if(k==9){ide_out(c+7,0xa0,1);u8 q[12];for(u64 j=0;j<12;j++){q[j]=0;if(!roll(3))q[j]=(u8)strange();}q[0]=pk[roll(16)];for(u64 j=0;j<12;j+=2)ide_out(c,get16((u64)q+j),2);}
  else if(k<13){u8 big[9000];u64 r=roll(9000);u64 in_=roll(2);ide_through(c==0x170,big,r,in_);}else ide_out(c+roll(8),strange(),1<<roll(3));if(i%50000==0)ide_out(0x3f6,0,1);}
 for(u64 i=0;i<EXTRA_SIZE;i++)if((i<X_IDE||i>=X_IDE+65536)&&x[i])rest++;for(u64 i=0;i<64;i++)rest+=tail[i];
 IS("400000 random wishes: nothing around it changed, the CD neither",!rest&&mark_==all_marks((u8*)drive_(2,D_AT),drive_(2,D_SIZE))&&room_==all_marks((u8*)room_at,room_size))
 // the quick way with nonsense in list, place, length and order: only the room's memory and the disk may change
 pci_out(0xcf8,0x80003904,4);pci_out(0xcfc,5,2);u64 before_=all_marks((u8*)room_at-4096,4096)*31+all_marks((u8*)room_at+room_size,4096);rest=0;
 for(u64 i=0;i<30000;i++){u64 c=roll(2);u64 t=roll(4)*0x1000+0x5000;if(!roll(6))t=strange();if(!roll(9))t=room_size-roll(64);for(u64 j=0;j<4;j++){u64 v=roll(room_size);if(!roll(8))v=strange()&0xffffffff;if(!roll(8))v=room_size-roll(70000);u64 k=roll(3000);if(!roll(6))k=roll(65536);u64 at=(t&0xfffffffc)+j*8;if(at+8<=room_size)put64(room_at+at,(v&0xffffffff)|k<<32|(u64)(roll(4)==0)<<63);}
  ide_out(bm+c*8+4,t,4);ide_out(bm+c*8,roll(2)*8+(roll(5)!=0),1);u64 q[6]={0xc8,0xca,0x25,0x35,0xc8,0xec};u64 b_=0x1f0-c*128;ide_out(b_+6,0xe0|roll(2)<<4,1);ide_out(b_+2,roll(40),1);for(u64 j=3;j<6;j++)ide_out(b_+j,roll(j==5?1:j==4?50:256),1);ide_out(b_+7,q[roll(6)],1);if(!roll(5))ide_out(bm+roll(16),strange(),1<<roll(3));ide_in(bm+roll(16),1<<roll(3));}
 for(u64 i=0;i<EXTRA_SIZE;i++)if((i<X_IDE||i>=X_IDE+65536)&&(i<X_PCI||i>=X_PCI+65536)&&x[i])rest++;
 IS("30000 nasty lists: nothing outside the room and its disk changed",!rest&&before_==all_marks((u8*)room_at-4096,4096)*31+all_marks((u8*)room_at+room_size,4096)&&mark_==all_marks((u8*)drive_(2,D_AT),drive_(2,D_SIZE)))
 go_(0xe0,1,0,0,0,0x40);ide_out(bm,0,1); ide_out(0x3f6,4,1);ide_out(0x3f6,0,1);go_(0xe0,1,1,0,0,0x20);IS("and it still works",got_(1,1))
 room_end();return fine;}
// big: a disk of 1 GB (the file has only the beginning, the rest is empty) with Ubuntu's own Linux (debian.sh): 48 MB written at six places, more than fits into the boxes of mantle/drives/big.c, and read back; then a save.
static u64 disk_changes_left(void){for(u64 i=0;i<32;i++)if(F[i].there&&ends_with((u8*)F[i].n,(u8*)".changes"))return 1;return 0;}
static u64 d_big(void){up_most=6000;
 F[0].all=(u64)1<<30;room_wants=(u64)256<<20;if(!up_((u8*)DISK,0))return 0;show((u8*)"        big: ");show_number(drive_big(0));show((u8*)"\n");if(!drive_big(0))return 0;
 TRY("clear;echo s$(cat /sys/block/sda/size)z","s2097152z",9000)
 TRY("dd if=/dev/urandom of=/r bs=1M count=8 2>/dev/null;for i in 3 20 50 77 99 126;do dd if=/r of=/dev/sda bs=1M seek=$((i*8)) 2>/dev/null;done;sync;echo w$((1+1))te","w2te",300000)
 show((u8*)"        pieces in the file of changes: ");show_number(disk_(D_PLACES));show((u8*)"\n");if(!disk_(D_PLACES))return 0;
 TRY("clear;echo 3 >/proc/sys/vm/drop_caches;for i in 3 20 50 77 99 126;do dd if=/dev/sda bs=1M skip=$((i*8)) count=8 2>/dev/null|cmp - /r||echo BAD;done;echo c$((1+1))mp","c2mp",300000) if(on_screen((u8*)"BAD")||on_screen((u8*)"differ")){show_screen();return 0;}
 room_pause();drives_rest();if(!save_room()){show_line((u8*)"BAD save");return 0;}show((u8*)"        saved KB ");show_number(save_size/1024);show((u8*)"\n");if(!room_wake())return 0;
 TRY("clear;dd if=/dev/zero of=/dev/sda bs=1M seek=400 count=8 2>/dev/null;sync;echo z$((1+1))ro","z2ro",120000)
 room_pause();if(!load_room()||!room_wake()){show_line((u8*)"BAD load");return 0;}
 TRY("clear;echo 3 >/proc/sys/vm/drop_caches;for i in 3 20 50 77 99 126;do dd if=/dev/sda bs=1M skip=$((i*8)) count=8 2>/dev/null|cmp - /r||echo BAD;done;echo c$((2+1))mp","c3mp",300000) if(on_screen((u8*)"BAD")||on_screen((u8*)"differ")){show_screen();return 0;}
 show_screen();room_end();return !disk_changes_left();}
// long: an empty disk of 20 GB and the chip alone: sectors behind 4 GB (48 bits, and the BIOS), the end, and after the stop it's in the right one of its files.
static void far_(u64 n,u64 first,u64 order_){ide_out(0x1f6,0x40,1);ide_out(0x1f2,n>>8,1);ide_out(0x1f3,first>>24&255,1);ide_out(0x1f4,first>>32&255,1);ide_out(0x1f5,first>>40&255,1);ide_out(0x1f2,n&255,1);ide_out(0x1f3,first&255,1);ide_out(0x1f4,first>>8&255,1);ide_out(0x1f5,first>>16&255,1);ide_out(0x1f7,order_,1);}
static u64 d_long(void){
 u64 fine=1;u64 all=(u64)20<<21;u64 at=(u64)7<<22;disk_new((u8*)"long 20");disks_show();write_file((u8*)"mantle\\rooms\\w.txt",(u8*)"disk stays yes\nmemory 64\n",25);may_read((u8*)"w");
 if(!disk_start((u8*)"long.img"))return 0;may_default();u8 b[512];
 go_(0xe0,1,0,0,0,0xec);for(u64 i=0;i<512;i+=2)put16((u64)b+i,ide_in(0x1f0,2));IS("it says 20 GB, in both ways",get64((u64)b+200)==all&&get32((u64)b+120)==all)
 far_(1,all-1,0x24);u64 z=0;for(u64 i=0;i<512;i+=2)z|=ide_in(0x1f0,2);IS("its last sector: zeros",!z&&ide_in(0x1f7,1)==0x50)
 far_(1,all,0x24);IS("one behind it: an error",ide_in(0x1f7,1)==0x51&&ide_in(0x1f1,1)==16)
 far_(2,at+5,0x34);for(u64 i=0;i<256;i++)ide_out(0x1f0,0x01020304+i,4);IS("written at 14 GB",ide_in(0x1f7,1)==0x50)
 far_(2,at+5,0x24);z=1;for(u64 i=0;i<256;i++)if(ide_in(0x1f0,4)!=0x01020304+i)z=0;IS("and read back",z)
 fill((u8*)room_at+0x20000,0x77,512);IS("the BIOS writes at 14 GB and reads 7 GB before it",disk_moves(0,3,at+9,1,0x20000)&&disk_moves(0,2,at+9,1,0x21000)&&((u8*)room_at)[0x21100]==0x77&&disk_moves(0,2,at/2+9,1,0x21000)&&!((u8*)room_at)[0x21100]&&!disk_moves(0,2,all,1,0x21000))
 room_pause();u64 went=save_room();IS("saved, and gone back to",went&&load_room()&&drive_out(0,(at+9)*512,b,512)&&b[5]==0x77&&may_stays())room_end_waiting();
 u8*f=read_file((u8*)"mantle\\disks\\long.img.8");IS("after the stop it's in long.img.8, at the right place",f&&file_size==8192&&get32((u64)f+2560)==0x01020304&&f[9*512]==0x77&&!f[0]&&!exists((u8*)"mantle\\disks\\long.img.4")&&!exists((u8*)"mantle\\saves\\long.img.back.list"))
 IS("that save doesn't fit the disk any more",!load_room())if(room_note)room_end_waiting();return fine;}
// stays: the same disk of 1 GB, in a room with "disk stays yes": Linux writes 4 MB; the room stops; they're in the disk's file. A second room starts from it, and finds them. (1200 seconds)
static u64 d_stays(void){up_most=6000;F[0].all=(u64)1<<30;room_wants=(u64)256<<20;write_file((u8*)"mantle\\rooms\\w.txt",(u8*)"disk stays yes\nmemory 256\n",26);
 u64 since=ticks();may_read((u8*)"w");if(!disk_start((u8*)DISK))return 0;may_default();if(!may_stays())return 0;u64 up=0;for(u64 i=0;i<up_most&&!up;i++){room_run(100);if(ended!=E_HUNG)break;up=linux_said((u8*)"LINUX IS UP");}if(!up){show_screen();return 0;}room_run(1000);show((u8*)"  ok    up\n");
 TRY("dd if=/dev/urandom of=/r bs=1M count=4 2>/dev/null;dd if=/r of=/dev/sda bs=1M seek=26 2>/dev/null;sync;echo w$((1+1))te","w2te",300000)
 u8*was=take(4<<20);room_pause();if(!drive_out(0,26<<20,was,4<<20))return 0;u64 zero=1;for(u64 i=0;i<4096;i++)if(was[i])zero=0;if(zero||same_bytes(F[0].p+(26<<20),was,4096)){show_line((u8*)"BAD: nothing written, or too early");return 0;}
 room_end_waiting();if(disk_changes_left())return 0; if(!same_bytes(F[0].p+(26<<20),was,4<<20)){show_line((u8*)"BAD: not in the disk's file");return 0;}show_line((u8*)"  ok    it's in the disk's own file");
 said_size=0;if(!up_((u8*)DISK,0))return 0;u8*now=take(4<<20);TRY("dd if=/dev/sda of=/r bs=1M skip=26 count=4 2>/dev/null;dd if=/r of=/dev/sda bs=1M seek=20 2>/dev/null;sync;echo r$((1+1))d","r2d",300000)
 room_pause();if(!drive_out(0,20<<20,now,4<<20)||!same_bytes(now,was,4<<20)){show_line((u8*)"BAD: the second room read something else");return 0;}show_line((u8*)"  ok    the next room found it");copy(now,F[0].p+(20<<20),4<<20);room_end_waiting();if(!same_bytes(now,F[0].p+(20<<20),4<<20)){show_line((u8*)"BAD: without the setting it was kept");return 0;}return !disk_changes_left();}
// readonly: Ubuntu's Linux (ubuntu-keys.img of debian.sh, MEGA isn't needed) writes on its disk the quick way, while the settings say "disk read only": nothing may arrive. Then it's allowed, and does.
static u64 d_readonly(void){up_most=6000;room_wants=(u64)256<<20;if(!up_((u8*)DISK,0))return 0;
 TRY("clear;dmesg|grep -i -E 'DMA/|UDMA'|tail -3;dd if=/dev/urandom of=/r bs=1M count=1 2>/dev/null;dd if=/dev/sda bs=1M skip=23 count=1 of=/o 2>/dev/null;echo r$((1+1))dy","r2dy",60000) show_screen();
 u64 mark_=all_marks(disk_sector(0),drive_(0,D_SIZE));put64(extra(X_MAY)+MA_NO_WRITE,1);
 TRY("clear;dd if=/r of=/dev/sda bs=1M seek=23 conv=fsync 2>&1|tail -1;echo t$((1+1))ied","t2ied",120000) show_screen();
 if(mark_!=all_marks(disk_sector(0),drive_(0,D_SIZE))){show_line((u8*)"BAD: the disk changed");return 0;}show_line((u8*)"  ok    read only: Linux wrote, and the disk is as before");
 put64(extra(X_MAY)+MA_NO_WRITE,0);TRY("clear;dd if=/r of=/dev/sda bs=1M seek=23 conv=fsync 2>&1|tail -1;echo 3 >/proc/sys/vm/drop_caches;dd if=/dev/sda bs=1M skip=23 count=1 2>/dev/null|cmp - /r&&echo f$((1+1))ne","f2ne",120000)
 u64 fine=mark_!=all_marks(disk_sector(0),drive_(0,D_SIZE));if(fine)show_line((u8*)"  ok    allowed again: it arrives");room_end();return fine;}
// forged: saves written by hand: the fingerprint is right, but what stands in them would hurt Golem. After each one Golem must be as before.
static u8*save_bytes_(u64*n){for(u64 i=0;i<32;i++)if(F[i].there&&ends_with((u8*)F[i].n,save_name)){*n=F[i].size;return F[i].p;}return 0;}
static void sealed_(u8*f,u64 n){put64((u64)f+n-8,all_marks(f,n-8));}
static u8*extra_in(u8*f,u64 n,u64 at){for(u64 p=PAGE;p+8<n;p+=SAVE_LINE)if(get64((u64)f+p)==of_extra()+at)return f+p+8;return 0;}
static u64 d_forged(void){
 u64 fine=1;u64 n=300*2048;u8*f=take(n);fill(f,0x11,n);write_file((u8*)"mantle\\disks\\c.iso",f,n);n=2000*512;write_file((u8*)"mantle\\disks\\d.img",f,n);
 if(!disk_start((u8*)"d.img c.iso"))return 0;room_run(200);room_pause();if(!save_room())return 0;
 u64 all;u8*s=save_bytes_(&all);if(!s)return 0;u8*kept=take(all);copy(kept,s,all);u64 cd=(u64)s+NOTE_DISK+2*D_STEP,dd=(u64)s+NOTE_DISK;
 put64(cd+D_FLOPPY,0);sealed_(s,all);u64 went=load_room();IS("a CD that says it's a hard disk: it's still a CD, or refused",!went||(drive_(2,D_FLOPPY)==IS_CD&&drive_(2,D_SIZE)==300*2048&&!drive_there(2,300,1)))
 copy(s,kept,all);fill((u8*)dd,0,D_STEP);copy((u8*)dd+D_NAME,(u8*)"c.iso",6);((u8*)cd)[D_NAME]=0;put64(cd+D_SIZE,(u64)1<<40);sealed_(s,all);went=load_room();
 IS("a CD in the disk's place, as long as all of Golem's memory: refused",!went||!drive_there(2,300,1))
 copy(s,kept,all);u8*x=extra_in(s,all,X_MOUSE);if(x)put64((u64)x+M_COUNT,(u64)1<<60);sealed_(s,all);went=load_room()&&room_wake();IS("the mouse with 2^60 bytes waiting: none",x&&went&&!mouse_(M_COUNT))room_pause();
 copy(s,kept,all);x=extra_in(s,all,X_PICTURE_NOTES);if(x)put64((u64)x+V_BIG,0x101);sealed_(s,all);went=load_room()&&room_wake();IS("a picture 0 dots wide: not shown",x&&went&&!picture_look())room_pause();
 copy(s,kept,all);if(x){put64((u64)x+V_WIDE,1024);put64((u64)x+V_HIGH,768);put64((u64)x+V_BITS,32);put64((u64)x+V_BIG,0x118);put64((u64)x+V_LINE,4096);put64((u64)x+V_FROM,0-(u64)4000);}sealed_(s,all);went=load_room()&&room_wake();IS("a picture that begins in front of the card's memory: not shown",went&&(!picture_look()||!picture_place(0)))room_pause();
 copy(s,kept,all);sealed_(s,all);went=load_room()&&room_wake();IS("the real one: fine",went&&drive_there(2,299,1)&&!drive_there(2,300,1))room_run(100);
 room_end();return fine;}
static u64 drives_test(u8*what){watch_start();if(same(what,(u8*)"forged"))return d_forged();if(same(what,(u8*)"big"))return d_big();if(same(what,(u8*)"long"))return d_long();if(same(what,(u8*)"stays"))return d_stays();if(same(what,(u8*)"readonly"))return d_readonly();if(same(what,(u8*)"saves"))return d_saves();if(same(what,(u8*)"chip"))return d_chip();if(same(what,(u8*)"cd"))return d_cd();if(same(what,(u8*)"shared"))return d_shared();return d_ata();}
