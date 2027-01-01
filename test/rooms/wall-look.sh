#!/bin/bash
# wall-look.sh SEED ROOMS: what does Mantle need while it answers a room? (For the second wall: notes/SECOND-WALL.md.) The dice of native.sh play the room, and everything is counted between "the room stopped" and "the room goes on":
# how often the notebook is read and written, which of the processor's orders are used, who asks the firmware, what Golem has to carry, and which of Mantle's own numbers are different afterwards. It changes nothing in Mantle.
set -e
here=$(cd "$(dirname "$0")" && pwd); export W=${W:-/tmp/wall-look}; PACK=1 bash "$here/native.sh"; cd "$W"
python3 - "$here" <<'P'
import sys
def put(t, a, b): assert a in t, a; return t.replace(a, b, 1)
m = open("mantle_all.c").read(); n = open(sys.argv[1] + "/native.c").read()
m = put(m, "u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)\n{", "void look_ask(void *who);\n__attribute__((noinline)) u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)\n{ look_ask(__builtin_return_address(0));")
m = put(m, "u64 carry_do(u64 what)\n{", "void look_carry(u64 what);\nu64 carry_do(u64 what)\n{ look_carry(what);"); open("mantle_all.c", "w").write(m)
n = put(n, "return GO();", "{look_out();u64 r=GO();look_in();return r;}"); n = put(n, "int main(", "int native_main(")
n = put(n, "u64 order(u64 which,u64 a,u64 b,u64 c)\n{", "static void look_out(void),look_in(void);void look_order(u64 which);\nu64 order(u64 which,u64 a,u64 b,u64 c)\n{look_order(which);")
n = put(n, "room_run(20);", "{look_before();room_run(20);look_after();}"); n = put(n, "static int one_room", "static void look_before(void),look_after(void);\nstatic int one_room")
open("look_native.c", "w").write(n)
open("look.c", "w").write(r'''
#include "look_native.c"
static u64 in_,asked,answers,with_,orders_[1024],carried[16],r_[70],w_[70],n_[70],r0,w0; static struct{void*who;u64 n;}a_[400];
static u8*was,*diff; static u64 big_; extern char __data_start,_end;
static void look_in(void){in_=1;asked=0;r0=orders_[DO_READ];w0=orders_[DO_WRITE];}
static void look_out(void){if(!in_)return;in_=0;u64 k=nb[WHY]&0xffff;if(k<70){r_[k]+=orders_[DO_READ]-r0;w_[k]+=orders_[DO_WRITE]-w0;n_[k]++;}answers++;with_+=asked;}
void look_order(u64 w){if(in_)orders_[w]++;} void look_carry(u64 w){if(in_)carried[w&15]++;}
void look_ask(void*w){if(!in_)return;asked=1;for(int i=0;i<400;i++)if(!a_[i].who||a_[i].who==w){a_[i].who=w;a_[i].n++;return;}}
static u64 turn_;      // (looked at every 16th time: it's 4 MB each time)
static void look_before(void){if(turn_++%16)return;big_=&_end-&__data_start;if(!was){was=malloc(big_);diff=calloc(big_,1);}memcpy(was,&__data_start,big_);}
static void look_after(void){in_=0;if((turn_-1)%16)return;for(u64 p=0;p<big_;p+=4096){u64 e=p+4096>big_?big_:p+4096;if(memcmp(was+p,&__data_start+p,e-p))for(u64 i=p;i<e;i++)if(was[i]!=((u8*)&__data_start)[i])diff[i]=1;}}
int main(int n,char**v)
{
 int bad=native_main(n,v);FILE*f=fopen("look.txt","w");fprintf(f,"answers %llu %llu\n",answers,with_);
 for(int i=0;i<70;i++)if(n_[i]>1000)fprintf(f,"why %d %llu %.1f %.1f\n",i,n_[i],(double)r_[i]/n_[i],(double)w_[i]/n_[i]);
 for(int i=0;i<1024;i++)if(orders_[i])fprintf(f,"order %d %llu\n",i,orders_[i]);for(int i=0;i<16;i++)if(carried[i])fprintf(f,"carry %d %llu\n",i,carried[i]);
 for(int i=0;i<400&&a_[i].who;i++)fprintf(f,"ask %p %llu\n",a_[i].who,a_[i].n);fprintf(f,"start %p\n",(void*)&__data_start);fclose(f);f=fopen("look.bin","wb");fwrite(diff,1,big_,f);fclose(f);return bad;
}
''')
P
gcc -g -O0 -no-pie -std=gnu11 -w -I. -I"$here" look.c -o look; ./look "${1:-1}" "${2:-60}" 2>/dev/null
python3 - <<'P'
import re, subprocess, collections
def run(*a): return subprocess.run(a, capture_output=True, text=True).stdout
t = open("look.txt").read(); m = open("mantle_all.c").read(); d = open("look.bin", "rb").read(); g = lambda k: re.findall("^" + k + r" (.*)$", t, re.M)
a, w = map(int, g("answers")[0].split()); print("%d answers; %d of them (%.1f of 100) needed the firmware" % (a, w, 100 * w / a))
print("the notebook, for each reason:"); [print("   reason %s: %s times, read %s lines, wrote %s" % tuple(x.split())) for x in g("why")]
names = {int(v): k for k, v in re.findall(r"\b(DO_\w+) = (\d+)", m)}; print("the processor's orders:", ", ".join("%s %s" % (names[int(x.split()[0])], x.split()[1]) for x in g("order")))
print("carried by Golem (golem/open/mantle.c says what the numbers mean):", ", ".join(x.replace(" ", ": ") for x in g("carry")))
who = collections.Counter()
for x in g("ask"): p, n = x.split(); who[run("addr2line", "-f", "-e", "look", hex(int(p, 16) - 1)).split("\n")[0]] += int(n)
print("who asked the firmware:", ", ".join("%s %d" % x for x in who.most_common()))
own = {}; cur = ""
for l in m.split("\n"):
    if l.startswith("//#script "): cur = l[10:]; continue
    l = re.sub(r"=\s*\{.*", "", l.split("//")[0])
    if re.match(r"(u64|u8)\b", l) and not re.match(r"(u64|u8)\s+\*?\w+\(", l):
        for q in re.split(r"[;,]", l):
            x = re.match(r"\s*(?:(?:u64|u8)\b)?\s*\*?\s*([A-Za-z_]\w*)", q)
            if x: own.setdefault(x.group(1), cur)
s = int(g("start")[0], 16); by = collections.defaultdict(list); many = size = 0
for l in run("nm", "-S", "look").split("\n"):
    p = l.split()
    if len(p) == 4 and p[2] in "bBdD" and p[3] in own:
        x, z = int(p[0], 16) - s, int(p[1], 16); many += 1; size += z
        if any(d[x:x + z]): by[own[p[3]]].append(p[3])
print("Mantle's own numbers: %d, %d bytes. Different after the rounds: %d" % (many, size, sum(map(len, by.values()))))
for k in by: print("   %s: %s" % (k, " ".join(by[k])))
P
