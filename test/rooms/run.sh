#!/bin/bash
# run.sh: Mantle's rooms on a pretend PC, about 20 seconds. QEMU can't pretend to have Intel's room maker, Bochs can. "RESULT 1" twice = the walls hold.
# run.sh SECONDS linux.bin: the same with a small Linux in the room (mantle linux test), some minutes. "LINUX 1" = it works.
# ATTACK=5 ROOMS=300 run.sh SECONDS: 300 rooms with nasty random programs, from seed 5 on (mantle attack). "ATTACK 1" = Golem didn't notice.
# WHAT=1 with it: strange calls to the BIOS. WHAT=2: damaged saves. WHAT=3: what rooms may do, and the lie. WHAT=4: harmless programs that try what a virus would (mantle attack tries). WHAT=5 and linux.bin: Linux in a room with settings. WHAT=6 and linux.bin: the clock chip, with Linux's own driver. WHAT=7: the old loudspeaker, with a stand-in for Golem's driver.
# WHAT=11: rooms by their names: go on, save, throw away, a new disk, the pendrive pulled out (mantle/making/go.c).
# WHAT=8: is the token still in memory (mantle attack token)? A made-up token lies in three places.
# WHAT=9: the whole list "Before the first virus" (mantle attack all). WHAT=10: its own parts only: settings, a big disk, a broken part, throwing away.
# DISK=linux run.sh SECONDS linux.bin: Linux again, but started from a disk, with Golem as the BIOS (mantle disk test linux). DISK=grub.img LONG=40 run.sh SECONDS grub.img: any other disk, 40 pretend seconds.
# test/rooms/e1000.sh: the newer network card, with Ubuntu's own driver. test/rooms/sound.sh: the sound card, with Ubuntu's own driver (HEAR=1).
# NET=1 LONG=120 run.sh SECONDS net.bin: a Linux with a driver for the network card, and a pretend internet (world.c). NET=2 ROOMS=100000 run.sh SECONDS: nasty packets for the door. test/rooms/net.sh (only on the branch mantle-net) makes net.bin and does both.
# NET=3 LONG=400 run.sh SECONDS mantle/linux/linux.bin: "mantle net test" and "mantle shared test" with the Linux that we ship (mantle/trials/link.c). LONG = how many pretend seconds each may take (115 on a real PC).
# NET=5 LONG=120 FAR=60 LOSE=0 run.sh SECONDS mantle/linux/linux.bin: how fast is the internet in a room (lines "SPEED"), and how well does the room rest meanwhile ("REST")? FAR, LOSE, LOOK=5000: see world.c. NET=6 FAR=60 run.sh SECONDS: the door alone, without a room. SLOW=100: a pretend processor many times as fast (so many turns of an empty loop are a millionth of a second), so that waiting counts more than working.
# DISKS=ata, cd, shared (with DISK=ata.img or cd.iso and that file), big (with DISK=ubuntu-keys.img of debian.sh, 1200 seconds), stays (the same disk and time: a room whose disk stays), readonly (the same disk, 240 seconds), chip, long (20 GB), saves or forged (saves written by hand; without): the drives and the saves (test/rooms/drives.sh says how).
# EARLY=10 with linux.bin: somebody presses the arrow up so many times while Linux begins (after the first 800 letters it says).
# LIVE=/tmp/x.txt: what the room says through its serial port goes there while it runs.
# PIC=out DISK=x.img run.sh SECONDS x.img: the same for pictures: PICMANY=2 shots of the pretend screen, PICSTEP=1000 pretend milliseconds apart, as out-0.png, out-1.png ...; PICKEYS=abc: typed before the last one (no spaces; ~ = Enter); PICMOUSE=20: the mouse moves 20 times before each.
# MEASURE=1 run.sh SECONDS linux.bin: mantle measure. MEASURE=2 DISK=x.img LONG=140 run.sh SECONDS x.img: only how well the processor rests with that disk. (On a pretend PC the times mean orders, not seconds.)
# SETTINGS=/full/path/x.txt with HEAVY: the room gets the settings in this file (mantle/walls/may.c): disk, memory, internet, as with "mantle start".
# NEWDISK=2 with HEAVY and a CD: an empty disk of 2 GB lies beside the CD, for a system that wants to be installed (ReactOS).
# BIGPEN=1 with HEAVY: the disk and what the room writes don't lie in memory: for a CD of more than 512 MB, and systems that write a lot (Windows XP). Then "live" as the last step waits for more steps (test/rooms/say.py; LIVE.where says where).
#   F 8: the key F8; far 80: a key of the second kind, by its number (72 up, 80 down, 75 left, 77 right)
# WHO=1 with HEAVY: the step "rest" also says for what the room was stopped most: for 48 which place it touched, for 30 which port, otherwise where the room was.
# HASDISK=/full/path/x.img with BIGPEN and a CD: a disk that has something on it already lies beside the CD (instead of NEWDISK). The file itself isn't changed. DAY=3: the room's clock then begins on 3 January 2020 (on this bench an install begins on the 1st); later starts want a later day.
# KEEPDISK=/full/path/out.img with HASDISK or NEWDISK: when the room is over, its disk as its files have it then (with "disk stays yes" in SETTINGS: with everything the room wrote).
# NET=7 LONG=400 run.sh SECONDS mantle/linux/linux.bin: a room that doesn't want to be seen by Eye: does Eye know what it did? (lines "SLY")
# NET=4 with HEAVY: the room may go out, but the laptop is offline.
# HEAVY="up 400|shot|keys w3m http://page.example/~|wait 30|shot|mouse 30 5 -3|save|text" DISK=heavy.img MEGA=256 NET=1 PIC=out run.sh SECONDS heavy.img: a big disk (test/rooms/heavy.sh makes one), and what to do with it, step by step:
#   up N: until it says LINUX IS UP, at most N pretend seconds; keys X: type X (~ is Enter, ^ is Esc, ! is |); wait N; shot: a picture; mouse N X Y: move it N times; click; save: save it, throw it away, load it; text: what stands on its text screen; rest: how well does the processor rest?
#   for a big save without a big system (a disk from 64 MB on, that only has to start): fill N: N MB of the room's memory get full; write N: N MB onto its disk; check N: are they there, and right?; full N: the pendrive has only N MB left from now on (999: plenty again); cramped: a save that must not fit: nothing half is left, and the room goes on; log: a small file is written, as the list of the internet is
# UEFI=1 DISK=x.img run.sh SECONDS BLOB: a room with a UEFI (mantle/making/uefi.c). BLOB = ovmf.fd and the disk, one behind the other. DISK=golem: the disk that Mantle makes; BLOB from test/rooms/golemblob.sh.
# PORTS=1 with UEFI=1: which ports the room read most.
# HOLD=1 PIC=out DISK=x.img run.sh SECONDS x.img: you are in the room yourself: Esc is held, Lantern would come, GO ON, and once more, after a short Esc. "HOLD 1" = the room came back each time; the pictures are what lies behind Lantern.
# HOLD=1 run.sh SECONDS: the same with a pretend keyboard as on the real Dell, and no disk (test/rooms/realkeys.c): letters, short and held Esc, F12, F10, GO ON, mantle keys. "OK: keys" = all of them arrived, none was taken from the firmware, and nothing waits for ever.
# CPU=corei7_icelake_u: another processor is pretended (bochs --help cpu lists them): this one knows IBPB and verw, and lets us write into the notebook why a room stopped.
# MEGA=256: the room gets 256 MB of memory. BIGGEST=70: the pretend firmware gives no piece bigger than 70 MB, so a room of 256 MB lies in four or five.
# OWN="room test" run.sh SECONDS [disk]: Mantle made by Golem's own compiler, as "build mantle" makes it on the laptop, opened three times with these words. It also counts memory that isn't given back.
# Needs: clang, lld, nasm, python3, bochs, bochs-term, seabios, vgabios.
set -e
L=$(realpath "${2:-/dev/null}"); export L; here=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp "$here/boot.asm" "$here/fake.c" "$here/heavy.c" "$here/drives.c" "$here/world.c" "$here/heard.c" "$here/realkeys.c" /usr/share/seabios/bios.bin "$W"; PIC=${PIC:+$(realpath -m "$PIC")}; cd "$W"; echo c > go.rc
python3 "$here/../../builder/pack.py" "$here/../.." mantle.c mantle_all.c tree
[ -n "$EARLY" ] && sed -i "s/said\[said_size\] = (u8)letter;/& { static u64 early; if (said_size == 800 \&\& !early) { early = 1; for (u64 i = 0; i < $EARLY; i++) far_key(72); } }/; s/^void serial_say(u64 letter)$/void far_key(u64 n);\n&/" mantle_all.c
[ -n "$SECOND" ] && sed -i "s/^u64 second_always; /u64 second_always = $SECOND; /" mantle_all.c      # (SECOND=1: every room gets the second wall; 2: with its second half, mantle/walls/porter.c)
sed -i "s/^u64 fresh_as;/u64 fresh_as = ${FAULTS:-2};/" mantle_all.c      # FAULTS=1, 5: as a processor with the two faults of mantle/keeping/fresh.c (5: without its own order for it). Otherwise as the Dell
[ -n "$HASTE" ] && { grep -q '^    u64 each = ticks_ms \* 1000; ' mantle_all.c || exit 3; sed -i "s/^    u64 each = ticks_ms \* 1000; /    static u64 first_; u64 each = ticks_ms * 1000; if (first_ < $((4500000 / HASTE))) { first_ = first_ + due; each = ticks_ms * $HASTE; } else /" mantle_all.c; }      # (HASTE=3000, with HEAR=1: the sound card's first moments run three times too slowly. Linux measures it at its start, doesn't believe it, and measures again)
[ -n "$LIVE" ] && sed -i 's/said\[said_size\] = (u8)letter;/& live(letter);/' mantle_all.c
[ -n "$PORTS" ] && sed -i 's/^u64 port_in(u64 port, u64 bytes)$/u64 port_many[65536]; u64 port_in(u64 port, u64 bytes) { port_many[port \& 65535]++; u64 port_in_(u64 port, u64 bytes); return port_in_(port, bytes); }\nu64 port_in_(u64 port, u64 bytes)/; s/^    how_it_ended(); show((u8 \*)"        after ");/    for (u64 k = 0; k < 12; k++) { u64 m = 0; for (u64 i = 0; i < 65536; i++) if (port_many[i] > port_many[m]) m = i; show((u8 *)" port "); show_hex(m, 4); show((u8 *)" x "); show_number(port_many[m]); port_many[m] = 0; } show((u8 *)"\\n");\n&/' mantle_all.c
[ -n "$WHO" ] && python3 - <<'P'
s = open("mantle_all.c").read(); a = "why = why & 0xffff; stops_for[why % 70]"; assert s.count(a) == 1
s = s.replace(a, "why = why & 0xffff; who_told(why); stops_for[why % 70]"); i = s.index("u64 stops_for[70];")
s = s[:i] + '''u64 who_at[4096]; u64 who_n[4096];
void who_told(u64 why) { u64 k = why << 48 | (noted(R_RIP) & 0xffffffff); if (why == 48) k = why << 48 | (noted(WHY_PLACE) & 0xffffffffff); if (why == 30) k = why << 48 | (noted(WHY_MORE) >> 16 & 0xffff);
    u64 h = k * 0x9e3779b97f4a7c15 >> 52; for (u64 i = 0; i < 64; i++) { u64 q = (h + i) & 4095; if (who_at[q] == k || !who_n[q]) { who_at[q] = k; who_n[q]++; return; } } }
''' + s[i:]; open("mantle_all.c", "w").write(s)
P
PICS=; CYL=110; MEGS="megs: 1536"; S=$(stat -c %s "$L" 2>/dev/null || echo 0); SHOTS_AT=112000; [ -n "$UEFI" ] && CYL=130; [ -n "$PIC" ] && { CYL=400; PICS="-DPIC ${HOLD:+-DHOLD} -DPICBACK=${PICBACK:-0} -DPICMANY=${PICMANY:-2} -DPICSTEP=${PICSTEP:-1000} -DPICMOUSE=${PICMOUSE:-0} -DPICKEYS=\"$PICKEYS\""; }
[ -n "$HOLD" ] && [ -z "$PIC" ] && { PICS="-DREALKEYS"; sed -i 's/^u64 order(u64 which, u64 a, u64 b, u64 c) {/static void rk_thief(void);\n& if (which == 912 \&\& a == 0x60) rk_thief();/' mantle_all.c; }
[ -n "$HEAVY" ] && { MEGS="memory: guest=2816, host=2048"; SHOTS_AT=$((S/512+4096)); CYL=$(((SHOTS_AT+12*8200)/1008+1)); printf 'static u8 *steps=(u8*)"%s";\n' "$HEAVY" > steps.h; [ -n "$SETTINGS" ] && python3 -c 'import sys,json; print("#define SETTINGS\nstatic u8 *settings_=(u8*)%s;" % json.dumps(open(sys.argv[1]).read()))' "$SETTINGS" >> steps.h; PICS="$PICS -DHEAVY"; }; export CYL SHOTS_AT
[ -n "$WHO" ] && PICS="$PICS -DWHO"
[ -n "$BIGPEN" ] && { MEGS="megs: 1536"; CYL=65000; PICS="$PICS -DBIGPEN"; [ -n "$HASDISK" ] && PICS="$PICS -DHASDISK=$(stat -c %s "$HASDISK") -DHASDAY=${DAY:-3}"; [ -n "$LIVE" ] && echo "$W/disk.img $SHOTS_AT" > "$LIVE.where"; }
[ -n "$OWN" ] && {
python3 - "$here/.." "$L" <<'P'
import sys, os; sys.path.insert(0, sys.argv[1]); import own
p = own.compile_(own.load(own.scripts("needle"), False), own.scripts(os.environ.get("CHIP") and "danger" or "mantle").encode()); assert isinstance(p, bytes) and len(p) <= 786432, p
open("with-own.bin", "wb").write(p + bytes(786432 - len(p)) + open(sys.argv[2], "rb").read())
P
L=$W/with-own.bin; export L; }
[ -n "$MINUS" ] && python3 "$here/../minus.py" --says > minus.h      # (test/minus.py: does a sum go below zero?)
clang -target x86_64-unknown-windows -std=gnu11 -O1 ${MINUS:+-fsanitize=unsigned-integer-overflow -include minus.h} -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -mno-sse -w -DATTACK=${ATTACK:-0} -DROOMS=${ROOMS:-200} -DWHAT=${WHAT:-0} -DDISK="\"$DISK\"" -DLONG=${LONG:-60} -DMEGA=${MEGA:-0} ${BIGGEST:+-DBIGGEST=$BIGGEST} -DMEASURE=${MEASURE:-0} ${DISKS:+"-DDISKS=\"$DISKS\""} ${OWN:+"-DOWN=\"$OWN\""} ${CHIP:+-DCHIP} $PICS ${NET:+-DNET=$NET} ${HEAR:+-DHEAR} ${FAR:+-DFAR=$FAR} ${LOOK:+-DLOOK=$LOOK} ${LOSE:+-DLOSE=$LOSE} ${SLOW:+-DSLOW=$SLOW} ${NEWCARD:+-DNEWCARD=$NEWCARD} ${NEWDISK:+-DNEWDISK=$NEWDISK} ${UEFI:+-DUEFI} -DSHOTS_AT=$SHOTS_AT -c fake.c -o fake.obj
lld-link -subsystem:native -driver -entry:fake_start -nodefaultlib -base:0x200000 -fixed -filealign:4096 -align:4096 -out:fake.exe fake.obj 2>/dev/null || lld-link -subsystem:efi_application -entry:fake_start -nodefaultlib -base:0x200000 -fixed -out:fake.exe fake.obj
python3 - <<'P'
import struct,subprocess,os
p=open('fake.exe','rb').read(); h=struct.unpack_from('<I',p,60)[0]; n=struct.unpack_from('<H',p,h+6)[0]; os_=struct.unpack_from('<H',p,h+20)[0]; e=struct.unpack_from('<I',p,h+40)[0]; base=struct.unpack_from('<Q',p,h+48)[0]; size=struct.unpack_from('<I',p,h+80)[0]
m=bytearray(size)
for i in range(n):
    v,a,r,f=struct.unpack_from('<IIII',p,h+24+os_+i*40+8)
    if p[h+24+os_+i*40:][:8].rstrip(b'\0') in (b'.pdata',b'.xdata',b'.reloc'): continue      # (nobody here reads those, and they lie behind all the empty places)
    m[a:a+min(r,v)]=p[f:f+min(r,v)]
k=struct.unpack_from('<I',p,h+84)[0]; m[:k]=p[:k]      # (the head of the program: mantle/walls/second.c reads there what its parts are)
print('image',hex(base),size,'of it not empty',len(m.rstrip(b'\0'))); m=m.rstrip(b'\0'); assert len(m)<0xf0000      # (it lies in the first MB of the pretend disk; boot.asm)
m+=bytes(-len(m)%512)
subprocess.check_call(['nasm','-f','bin','-DENTRY=%d'%(base+e),'-DSECS=%d'%(len(m)//512),'boot.asm','-o','boot.bin'])
d=open('boot.bin','rb').read()+bytes(m); n=os.path.getsize(os.environ['L']) if os.path.isfile(os.environ['L']) else 0; d+=bytes(2048*512-len(d)); f=open('disk.img','wb'); f.write(d)
if n: f.write(struct.pack('<Q',n)+bytes(504)); f.flush(); subprocess.check_call(['dd','if='+os.environ['L'],'of=disk.img','bs=1M','seek=%d'%(2049*512),'oflag=seek_bytes','conv=notrunc','status=none'])
f.truncate(16*63*512*int(os.environ['CYL']))
P
[ -n "$BIGPEN" ] && [ -n "$HASDISK" ] && dd if="$HASDISK" of=disk.img bs=1M seek=6442450944 oflag=seek_bytes conv=notrunc,sparse status=none
cat > b.rc <<B
$MEGS
cpu: model=${CPU:-corei7_haswell_4770}, count=1, ips=50000000, reset_on_triple_fault=0
romimage: file=bios.bin
vgaromimage: file=/usr/share/bochs/VGABIOS-lgpl-latest
ata0-master: type=disk, path=disk.img, mode=flat, cylinders=$CYL, heads=16, spt=63
boot: disk
port_e9_hack: enabled=1
display_library: term
com1: enabled=1, mode=file, dev=ser.txt
log: bochs.log
panic: action=report
B

rm -f ser.txt; TERM=xterm setsid timeout -k 2 ${1:-60} script -qc "bochs -q -f $W/b.rc -rc go.rc" out.txt >/dev/null 2>&1 </dev/null & P=$!; for i in $(seq ${1:-60}); do sleep 1; [ -n "$LIVE" ] && { cp ser.txt "$LIVE" 2>/dev/null || true; }; grep -aqE "^END.?$" ser.txt 2>/dev/null && break; kill -0 $P 2>/dev/null || { [ -s ser.txt ] || tail -5 out.txt; break; }; done; sleep .5; pkill -s $P 2>/dev/null || true; pkill -f "$W/b.rc" 2>/dev/null || true; wait $P 2>/dev/null || true
[ -n "$KEEPDISK" ] && dd if=disk.img of="$KEEPDISK" bs=1M skip=6442450944 iflag=skip_bytes count=2048 conv=sparse status=none
cat ser.txt; echo; grep -E "PANIC" bochs.log | grep -v "Shutdown port" | tail -5 || true
if [ -n "$PIC" ]; then python3 "$here/shots.py" disk.img ser.txt "$PIC" "$SHOTS_AT"; [ -z "$HEAVY" ] && exit; fi
if [ -n "$DISKS" ]; then grep -q "DISKS 1" ser.txt && echo "OK: disks"; exit; fi
if [ -n "$HEAR" ]; then grep -q "SOUND 1" ser.txt && echo "OK: sound"; exit; fi
if [ -n "$NET" ]; then grep -q "NET 1" ser.txt && echo "OK: net"; exit; fi
if [ -n "$ATTACK" ]; then grep -q "ATTACK 1" ser.txt && echo "OK: attack"; exit; fi
if [ -n "$HEAVY" ]; then grep -q "HEAVY 1" ser.txt && echo "OK: heavy"; exit; fi
if [ -n "$MEASURE" ]; then grep -q "MEASURE 1" ser.txt && echo "OK: measured"; exit; fi
if [ -n "$OWN" ]; then exit; fi
if [ -n "$HOLD" ]; then grep -q "HOLD 1" ser.txt && echo "OK: keys"; exit; fi
if [ -s "$L" ]; then grep -q "LINUX 1" ser.txt && echo "OK: Linux in a room"; exit; fi
grep -c "RESULT 1" ser.txt | grep -qx 2 && grep -q "ROOM 1" ser.txt && echo "OK: rooms"
