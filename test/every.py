# every.py: types every command there is, in every form, and strange ones too, and writes down what Golem answers. Then it looks for the mistakes that were once there.
#   python3 test/every.py golem6.img            all of it, about five minutes            python3 test/every.py golem6.img OUT.txt    and keep all answers, to read
# WHY: test/quick.py uses Golem the way a careful person does. This one uses it like somebody who makes slips: other letters, detours in names, a full pendrive, words that don't exist.
# Needs what test/pc.py needs. A line of LIST: the command, and behind @@ what is pressed afterwards (| = a moment later).
import sys, os, re, shutil, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from pc import PC
LIST = r"""
copy golem.c one.txt
folder box
copy one.txt box
copy box BOX\in                 #a folder can't go into itself
copy box box\in                 #a folder can't go into itself
folder three
delete three\..\spider          #belongs to Golem
delete three\..\needle          #belongs to Golem
delete .                        #which file or folder?
delete ..                       #which file or folder?
delete SPIDER                   #belongs to Golem
delete spider.                  #belongs to Golem
delete extens~1                 #belongs to Golem
delete EXTENS~1\save.c          #belongs to Golem
move extens~1 x                 #can only be copied
copy golem.c three/../spare.c   #copied to spare.c
list spider                     #newest.efi
delete three                    #in the bin
delete BIN\three                #in the bin already
delete Bin                      #belongs to Golem
move Bin\three "my box"         #moved
list "my box"                   #!no such folder
delete "my box"                 #in the bin
copy token.txt x.txt            #!copied
bin empty@@no\r                 #nothing was deleted
bin empty@@yes\r                #the bin is empty
copy mantle big1
copy big1 big2
copy big1 big3
copy big1 big4
copy big1 big5
copy big1 big6
copy big1 big7
copy big1 big8
copy big1 big9
copy big1 bigA
copy big1 bigB
copy big1 bigC
copy big1 bigD
copy big1 bigE
copy big1 bigF
copy big1 bigG
copy big1 bigH
copy big1 bigI
copy big1 bigJ
copy big1 bigK
copy big1 bigL
copy big1 bigM
copy big1 bigN
copy big1 bigO
copy big1 bigP
copy big1 bigQ
copy big1 bigR
copy big1 bigS
copy big1 bigT                  #isn't enough room
check                           #read it back the same
LIST golem                      #screen.c
Date                            #2026|2027|2028
wifi lsit                       #wifi join, wifi kept
wifi forget                     #forgotten
wifi state
mantle xyz                      #isn't known
mantle watch                    #it's off
mantle may new                  #NAME is up to you
mantle disk new x 2             #Made:
delete mantle\disks\x.img@@no\r #nothing was deleted
delete mantle\disks\x.img@@yes\r #it's gone
report hello there              #not sent
info pc                         #version
help@@q                         #edit FILE
xyz                             #Type help
speed
picture
measure                         #MHz
battery
traffic                         #it isn't counted
light
touch
chip                            #chips. More about one
chip zz                         #write its two numbers
tables
disk
part look
usb
cam
blue
sound
sound loud 999                  #100 of 100
keys
clock
crt
sleep test                      #Slept for
install                         #Nothing was written|there is no disk
install start@@no\r             #!Making
log
play x                          #only from inside a task
build xyz                       #build golem
build needle                    #build: done
"""
def main(img, out=None):
    d = tempfile.mkdtemp(); shutil.copy(img, d + "/e.img"); os.system("mdel -i %s/e.img@@1M ::/tasks/* >/dev/null 2>&1" % d); said = open(out, "w") if out else None; bad = 0
    p = PC(d + "/e.img", extra=("-vga", "none", "-device", "VGA,edid=on,xres=1280,yres=800"), base=("-machine", "q35", "-m", "1024")); p.wait("golem> ", 240); time.sleep(1); p.cmd("auto off")
    for l in LIST.strip().split("\n"):
        line, _, wants = l.partition("#"); line, _, keys = line.strip().partition("@@"); time.sleep(.2); p.pump(.1); p.buf = b""; p.send(line + "\r")
        if keys: time.sleep(1.5); p.pump(.2); p.send(keys.replace("\\r", "\r"))
        t = p.wait("golem> ", 90); one = re.sub(r"\s+", " ", t)
        # (what the screen breaks at its edge is put together again: "newe st.efi")
        glued = t.replace("\n", ""); good = True
        if wants.strip():
            w = wants.strip().split("|"); no = [x[1:] for x in w if x[0] == "!"]; yes = [x for x in w if x[0] != "!"]
            good = (not yes or any(x in one or x in glued for x in yes)) and not any(x in one for x in no)
        if said: said.write("######## " + l + "\n" + t + "\n"); said.flush()
        if not good: bad += 1; print("  NO    %s\n        wanted: %s\n        it said: %s" % (line, wants.strip(), one[:300]))
    p.off(); shutil.rmtree(d); print("OK: every command" if not bad else "%d answers were wrong" % bad); return bad
if __name__ == "__main__": raise SystemExit(main(*sys.argv[1:]) != 0)
