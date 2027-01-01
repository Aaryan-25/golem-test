#!/bin/bash
# hatch.sh SEED ROOMS: the questions of the second wall's hatch (mantle/walls/hatch.c), without the small room itself. The dice of native.sh play the room; while Mantle answers, everything it needs from outside has to go through the hatch.
# Anybody who asks the firmware past it stops the test at once. Then each question with the worst numbers. "HATCH 1" = good. HATCHLESS=1: the same without the hatch: then it must stop ("PAST THE HATCH"), or this test is worth nothing.
set -e
here=$(cd "$(dirname "$0")" && pwd); export W=${W:-/tmp/hatch-rooms}; PACK=1 bash "$here/native.sh"; cd "$W"
python3 - "$here" <<'P'
import os, sys
def put(t, a, b): assert t.count(a) == 1, a; return t.replace(a, b)
m = open("mantle_all.c").read()
a = "u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f)\n{"
m = put(m, a, "extern u64 small_side; void past_it(void);\n" + a + " if (small_side) past_it();")
m = put(m, "u64 hatch_test; ", "u64 hatch_test = 1; ")
if os.environ.get("HATCHLESS"): m = put(m, "{ if (small_side) hatch(ASK_MOMENT, ms, 0, 0); else if (ms) pause(ms); }", "{ if (ms) pause(ms); }")
open("mantle_all.c", "w").write(m)
n = put(open(sys.argv[1] + "/native.c").read(), "said=take(SAID_ROOM+8);", "said=take(SAID_ROOM+8);hatch_box=(u64)take(4096);")
n = put(n, "int main(", "int native_main(")
open("hatch_native.c", "w").write(n + r'''
void past_it(void){fprintf(stderr,"PAST THE HATCH: somebody asked the firmware from the small side\n");abort();}
// each question with the worst numbers, in a room with a big disk: nothing may go outside (gcc's guards watch), and what is plainly wrong is refused
static u64 worst(void){u64 w[]={0,1,2,3,5,15,16,63,64,255,511,512,1000,1001,1514,1515,4095,0xffffffff,0x100000000,0xffffffffffffffff,room_size-1,room_size,0xa0000,0xaffff,0xe0000000,0x80000000000,(u64)1<<63};u64 v=w[roll(27)];if(roll(4)==0)v=s_();if(roll(6)==0)v=w[roll(27)]|w[roll(27)]<<32;return v;}
int main(int n,char**v){
 if(native_main(n,v))return 1; fprintf(stderr,"\n");
 dice=atoi(v[1])*0x9e3779b97f4a7c15|1; may_default(); may_read((u8*)"r"); if(!attack_make(0))return 1; may_default(); big_from=0x100000;big_many=16; if(!disk_put((u8*)"big.img"))return 1; big_from=0x4000000; put64(room_note+NOTE_KIND,KIND_PC); plugs_start(); u64 many=0;
 for(int i=0;i<300000;i++){for(int k=0;k<40;k++)put64(hatch_box+BOX_BYTES+roll(200)*8,s_()); if(roll(50)==0&&drive_(0,D_AT))put32(roll(2)?big_where(0,roll(big_chunks(drive_(0,D_SIZE)))):big_piece(0,roll(disk_pages(drive_(0,D_SIZE)))),s_()); if(roll(50)==0)put64(big_note(0,roll(16))+roll(3)*8,roll(2)?s_():roll(40));
  put64(hatch_box,roll(60)?roll(ASK_KIND_MANY+3):worst());put64(hatch_box+8,worst());put64(hatch_box+16,worst());put64(hatch_box+24,worst()); hatch_does(); many++; if(i%5000==0&&!wall_right()){printf("THE WALL LEADS OUTSIDE: %llx\n",wall_hole);return 1;}}
 printf("HATCH 1: %llu worst questions, %llu plainly wrong ones refused. Asked:",many,asked_wrong);for(int i=1;i<ASK_KIND_MANY;i++)printf(" %d x %llu",i,hatch_asked[i]);puts("");return 0;}
'''.replace("ASK_KIND_MANY", "ASK_KINDS"))
P
gcc ${TIGHT:+-DTIGHT} -g -O1 -std=gnu11 -w -fsanitize=address,undefined -fno-sanitize=alignment,shift,pointer-overflow -fno-sanitize-recover=undefined -I. -I"$here" hatch_native.c -o hatch
ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=64:allocator_may_return_null=1 ./hatch "${1:-1}" "${2:-100}"
