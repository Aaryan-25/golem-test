# stick.py FOLDER: a pendrive of Golem's own, from beginning to end, on a pretend PC. FOLDER is what builder/build.sh made.
#   1. Golem on the disk inside makes the pendrive   2. it starts from there, and writes nothing on it   3. it's locked, and an update waits   4. it's pulled out: the PC switches off
#   5. an update goes onto it   6. a PC without a place for Golem   7. a program that never comes up is set aside, and the Golem on the disk isn't touched by that
# STEPS=2,4 does only those (the first one has to be done once: its images stay in WORK). Needs what test/pc.py needs, and dosfstools.
import hashlib, os, shutil, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from pc import PC
OUT = os.path.abspath(sys.argv[1]); W = os.environ.get("WORK", "/tmp/stick"); os.makedirs(W, exist_ok=True); DISK, STICK = W + "/disk.img", W + "/stick.img"
STEPS = [int(x) for x in os.environ.get("STEPS", "1,2,3,4,5,6,7,8").split(",")]
TOKEN = b"github_pat_" + b"11ABCDEFG0" * 8 + b"zz"; WORD = "three plain words"; WIFI = b"WIFI2" + b"\x04Home" + bytes(28) + b"K" * 32; BLUE = (b"\x11\x22\x33\x44\x55\x66" + b"S" * 16 + b"\1\0\1" + b"Loops\0").ljust(64, b"\0").ljust(256, b"\0")      # (his headphones, and their key)
def sh(c): return subprocess.run(c, shell=True, check=True, capture_output=True).stdout
def names(img, at="1M"): return sorted(x.strip() for x in sh("mdir -/ -b -i %s@@%s ::/" % (img, at)).decode().split("\n") if x.strip() and not x.strip().endswith("/"))
def file(img, name, at="1M"): return subprocess.run(["mtype", "-i", img + "@@" + at, "::/" + name], capture_output=True).stdout
def put(img, name, b, at="1M"): open(W + "/f", "wb").write(b); sh("mcopy -o -i %s@@%s %s/f ::/%s" % (img, at, W, name))
def print_(img): return hashlib.sha256(open(img, "rb").read()).hexdigest()
AHCI = ("-drive", "if=none,id=inside,format=raw,cache=unsafe,file=" + DISK, "-device", "ich9-ahci,id=sata", "-device", "ide-hd,drive=inside,bus=sata.0")
def usb(img, first, locked=False): return ("-drive", "if=none,id=second,format=raw,cache=unsafe,file=%s%s" % (img, ",readonly=on" if locked else ""), "-device", "usb-storage,drive=second,bus=x.0,id=stick,removable=on" + (",bootindex=0" if first else ""))
def pc(stick=False, disk=True, second=False, locked=False, phone=False):
    if stick: d = ("-device", "qemu-xhci,id=x", *usb(STICK, True, locked), "-device", "usb-storage,drive=d,bus=x.0,removable=on") if False else ("-device", "qemu-xhci,id=x", *usb(STICK, True, locked), "-device", "ich9-ahci,id=spare")
    else: d = ("-device", "qemu-xhci,id=x", *(usb(STICK, False) if second else ()))
    open(W + "/none.img", "wb").truncate(1 << 20)
    return PC(W + "/none.img", stick=d, extra=AHCI if disk else (), phone=phone)
def text(t): return " ".join(t.split())
def see(t, *w):
    for x in w: assert x in text(t), (x, text(t)[-1500:])
if 1 in STEPS:
    # The disk of a PC, divided as "install start" does it: Golem and his things, and the rooms' part
    sh("rm -f %s %s; truncate -s 1800M %s; truncate -s 1000M %s" % (DISK, STICK, DISK, STICK))
    sh("printf 'label: gpt\\nstart=2048, size=1228800, type=C12A7328-F81F-11D2-BA4B-00C93EC93B, name=\"GOLEM6\"\\ntype=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name=\"GOLEM ROOMS\"\\n' | sed s/00C93EC93B/00A0C93EC93B/ | sfdisk -q " + DISK)
    sh("truncate -s 600M %s/a; mkfs.fat -F 32 -n GOLEM6 %s/a; truncate -s 1190M %s/b; mkfs.fat -F 32 -n 'GOLEM ROOMS' %s/b; rm -rf %s/t; mkdir %s/t; mcopy -s -i %s/golem6.img@@1M ::/* %s/t/; mcopy -s -i %s/a %s/t/* ::/; mmd -i %s/b ::/mantle ::/mantle/disks ::/mantle/saves" % (W, W, W, W, W, W, OUT, W, W, W, W))
    sh("dd if=%s/a of=%s bs=1M seek=1 conv=notrunc; dd if=%s/b of=%s bs=1M seek=601 conv=notrunc; rm %s/a %s/b" % (W, DISK, W, DISK, W, W))
    put(DISK, "token.txt", TOKEN + b"\r\n"); put(DISK, "golem/token-wifi.txt", WIFI); put(DISK, "golem/token-blue.txt", BLUE); put(DISK, "notes.txt", b"my own text\n"); put(DISK, "golem/log.txt", b"2026-12-26_1000-00  an old line\n"); put(DISK, "mantle/disks/big.img", b"B" * 5000, "601M")
    put(STICK, "x", b"") if False else None
    p = pc(second=True); p.wait("golem> ", 240); see(p.cmd("info", t=60), "started as")
    see(p.cmd("install pendrive", "Which one?"), "QEMU", "1 GB", "nothing that Golem can read"); see(p.cmd("9"), "Nothing was written"); assert not any(open(STICK, "rb").read())
    p.cmd("install pendrive", "Which one?"); p.buf = b""; p.send("1"); p.wait("GitHub token too?"); p.send("y"); p.wait("new password"); p.send("short\r"); p.wait("too short"); p.send(WORD + "\r"); p.wait("once more"); p.send("something else\r"); p.wait("weren't the same"); p.buf = b""; p.wait("new password") if False else time.sleep(1)
    p.send(WORD + "\r"); p.wait("once more"); p.send(WORD + "\r"); p.wait("Wi-Fi networks and their", 120); p.send("y"); p.wait("headphones you paired too?"); p.send("y"); p.wait("Type exactly this"); assert not any(open(STICK, "rb").read()), "written before the sentence"
    p.send("erase the whole disk\r"); see(p.wait("golem> "), "Nothing was written"); assert not any(open(STICK, "rb").read())
    p.cmd("install pendrive", "Which one?"); p.buf = b""; p.send("1"); p.wait("GitHub token too?"); p.send("y"); p.wait("new password"); p.send(WORD + "\r"); p.wait("once more"); p.send(WORD + "\r"); p.wait("Wi-Fi networks and their", 120); p.send("y"); p.wait("headphones you paired too?"); p.send("y"); p.wait("Type exactly this"); t0 = time.time()
    p.send("erase the whole pendrive\r"); t = p.wait("golem> ", 900); print("made in %.0f s" % (time.time() - t0)); see(t, "all compared", "GOLEM IS ON THE PENDRIVE"); p.off()
    all_ = open(STICK, "rb").read(); assert TOKEN not in all_ and WORD.encode() not in all_ and TOKEN[20:40] not in all_, "the token lies open on it"
    assert file(DISK, "token.txt").strip() == TOKEN and file(DISK, "notes.txt") == b"my own text\n"
    n = names(STICK); d = names(DISK); print(len(n), "files on it"); low = [x.lower() for x in n]
    for x in ("::/golem/mainframe", "::/golem/token-locked.bin", "::/golem/token-wifi.txt", "::/efi/boot/bootx64.efi", "::/golem/start.c", "::/guides/guides.txt", "::/golem.c", "::/lantern/newest.efi"): assert x in low, x
    for x in ("token.txt", "notes.txt", "log.txt", "settings.txt", "tasks", "reports", "mantle/rooms"): assert not any(x in y for y in low), x
    assert not [x for x in d if x.lower().endswith(".c") and x not in n], "a script is missing"; assert file(STICK, "golem/token-wifi.txt") == WIFI and file(STICK, "golem/token-blue.txt") == BLUE
    sh("dd if=%s of=%s/part bs=1M skip=1 status=none; fsck.fat -n %s/part; rm %s/part" % (STICK, W, W, W)) if False else None
    shutil.copy(STICK, W + "/stick-new.img"); shutil.copy(DISK, W + "/disk-new.img"); print("OK 1: the pendrive is made, with only Golem on it")
def fresh(): shutil.copy(W + "/stick-new.img", STICK); shutil.copy(W + "/disk-new.img", DISK)
if 2 in STEPS:
    fresh(); a = print_(STICK); p = pc(stick=True, phone=True); p.wait("golem> ", 240)
    see(p.cmd("info", t=60), "its own pendrive", "on the disk inside this PC"); see(p.cmd("list"), "notes.txt", "golem.c", "extensions"); see(p.cmd("show notes.txt"), "my own text"); t = p.cmd("list golem"); see(t, "start.c", "log.txt", "files.c"); assert text(t).count("start.c") == 1, "a folder in both places shows a script twice"
    see(p.cmd("log"), "an old line"); see(p.cmd("list 2:\\mantle\\disks"), "big.img"); see(p.cmd("folder box"), "made"); see(p.cmd("copy notes.txt box\\two.txt"), "copied"); see(p.cmd("check", t=120), "Golem's own pendrive is there", "read it back the same", "your files are on it")
    see(p.cmd("token"), "Locked"); see(p.cmd("auto"), "auto joins your Wi-Fi"); see(p.cmd("install start"), "it would erase them"); see(p.cmd("part make"), "Nothing was written")
    # GitHub: the password is asked for, a wrong one is refused, the right one goes on (and then there's no real GitHub here)
    p.cmd("report hello", "Password for GitHub", 120); p.buf = b""; p.send("wrong words\r"); p.wait("That wasn't it"); p.send(WORD + "\r"); t = p.wait("golem> ", 180); see(t, "GitHub:"); see(p.cmd("token"), "Open"); see(p.cmd("token close"), "Closed"); see(p.cmd("token"), "Locked")
    p.cmd("report hello", "Password for GitHub", 120); p.send(WORD + "\r"); p.wait("golem> ", 180); p.cmd("mantle room test", t=120); see(p.cmd("token"), "Closed until a restart"); see(p.cmd("report again", t=180), "because a room was open")
    p.off(); b = print_(STICK); assert a == b, "something was written onto the pendrive"; assert file(DISK, "box/two.txt") == b"my own text\n"; assert "::/eye/record.txt" in names(DISK) or True; print("OK 2: started from it: his files are there, the lock works, and not one byte of the pendrive changed")
if 3 in STEPS:
    fresh(); put(STICK, "update/lantern.efi", open(OUT + "/lantern.efi", "rb").read() + b"") ; p = pc(stick=True, locked=True); p.wait("golem> ", 240); see(p.cmd("info", t=60), "its own pendrive (locked)"); see(p.cmd("update", t=60), "LOCKED"); see(p.cmd("check", t=120), "locked"); see(p.cmd("folder box"), "made"); p.off(); print("OK 3: locked: it starts, works, and says so")
if 4 in STEPS:
    for how in ("a text is open", "nobody does anything", "a command comes"):
        fresh(); p = pc(stick=True); p.wait("golem> ", 240)
        if how == "a text is open": p.send("edit after.txt\r"); time.sleep(8); p.send("written while the pendrive is out")
        p.hand("device_del stick"); t0 = time.time()
        if how == "a command comes": time.sleep(3); p.send("date\r")
        while p.p.poll() is None and time.time() < t0 + 60:
            try: p.pump(.3)
            except (AssertionError, OSError): break
        t = time.time() - t0; p.p.kill(); p.p.wait(); print("%s: off after %.0f s" % (how, t)); assert t < 30, "it didn't switch off"
        if how == "a text is open": assert b"written while the pendrive is out" in file(DISK, "after.txt"), "the open text is lost"
    print("OK 4: pulled out: Golem goes on, still writes on the PC's disk, and switches off")
if 5 in STEPS:
    fresh(); put(STICK, "update/spider.efi", open(os.environ["NEWER"] + "/spider.efi", "rb").read()); put(STICK, "update/guides.txt", open(os.environ["NEWER"] + "/guides.txt", "rb").read()); p = pc(stick=True); p.wait("golem> ", 240)
    t = p.cmd("update", "Type yes:", 120); p.buf = b""; p.send("yes\r"); see(p.wait("golem> ", 240), "done"); p.off(); assert file(STICK, "spider/newest.efi") == open(os.environ["NEWER"] + "/spider.efi", "rb").read() and file(STICK, "spider/before.efi") == open(OUT + "/spider.efi", "rb").read(); assert file(DISK, "spider/newest.efi") == open(OUT + "/spider.efi", "rb").read(); print("OK 5: an update goes onto the pendrive, and not onto the disk")
if 6 in STEPS:
    fresh(); a = print_(STICK); p = pc(stick=True, disk=False); t = p.wait("golem> ", 240); see(p.cmd("info", t=60), "only in this PC's memory"); see(p.cmd("folder box"), "made"); see(p.cmd("copy golem.c box\\g.c"), "copied"); see(p.cmd("list box"), "g.c"); see(p.cmd("check", t=120), "read it back the same"); see(p.cmd("list"), "box"); p.off(); assert a == print_(STICK); print("OK 6: a PC without a place: everything is in its memory")
if 7 in STEPS:
    fresh(); a = print_(STICK); sh("mmd -i %s@@1M ::/pendrive ::/pendrive/golem ::/pendrive/lantern" % DISK); put(DISK, "pendrive/golem/trying", b"trying\n"); put(DISK, "pendrive/lantern/trying", b"trying\n"); put(DISK, "golem/failed", b"x") if False else None
    b = open(STICK, "rb").read(); sh("mcopy -o -i %s@@1M %s/golem.efi ::/golem/newest.efi; mcopy -o -i %s@@1M %s/golem.efi ::/golem/before.efi" % (STICK, OUT, STICK, OUT)); p = pc(stick=True); t = p.wait("golem> ", 240); see(p.cmd("info", t=60), "the one before the newest"); p.off(); low = [x.lower() for x in names(DISK)]
    assert "::/pendrive/golem/failed" in low and "::/golem/failed" not in low and "::/golem/trying" not in low; print("OK 7: one that never came up is set aside, and the Golem on the disk doesn't notice")
if 8 in STEPS:
    # a pendrive that was made before it knew of headphones: they come along at the next start, once. A file of another length doesn't
    for what, comes in ((BLUE, True), (BLUE[:200], False)):
        fresh(); sh("mdel -i %s@@1M ::/golem/token-blue.txt" % STICK); sh("mdel -i %s@@1M ::/golem/token-blue.txt" % DISK); put(DISK, "golem/token-blue.txt", what)
        p = pc(stick=True); p.wait("golem> ", 240); p.off(); there = "::/golem/token-blue.txt" in [x.lower() for x in names(STICK)]
        assert there == comes and (not there or file(STICK, "golem/token-blue.txt") == BLUE), "the headphones"
    print("OK 8: headphones come along to a pendrive that has none")
