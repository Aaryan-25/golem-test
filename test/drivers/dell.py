# the Dell's own tables, read by Golem's reader, with a pretend helper chip
import os; import sys,re,glob,ctypes; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
U=ctypes.c_uint64
s=own.memory(own.scripts("golem"))
def body(name,new):
    global s; m=re.search(r"^(u64|void) "+name+r"\([^)]*\)[^;\n]*(\{.*\}|\n\{.*?\n\})[^\n]*$",s,re.M|re.S if False else re.M)
    if not m: m=re.search(r"^(u64|void) "+name+r"\([^)]*\)\n\{.*?^\}",s,re.M|re.S)
    assert m,name; s=s[:m.start()]+new+s[m.end():]
body("ask","u64 ask(u64 list, u64 slot, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return 0; }")
i=s.index("u64 ec_talk("); 
body("ec_talk","u8 ecs[256]; u64 ecw[4096]; u64 ecwn;\nu64 ec_talk(u64 o, u64 p, u64 n) { if (o == 0x81) { ecw[ecwn] = p << 8 | n; ecwn++; return 0; } return ecs[p & 255]; }")
body("port_in","u64 port_in(u64 port, u64 size) { return 0; }"); body("port_out","u64 pw[4096]; u64 pwn;\nvoid port_out(u64 port, u64 size, u64 n) { pw[pwn] = port << 32 | n; pwn++; }")
body("memory_in","u64 memory_in(u64 at, u64 size) { return 0; }"); body("memory_out","u64 mw;\nvoid memory_out(u64 at, u64 size, u64 n) { mw++; }")
body("orders_start","u64 orders_start() { return 1; }"); body("tables_find","u64 tables_find() { return 1; }"); body("ticks","u64 ticks() { return 0; }"); body("pause","void pause(u64 t) { }")
body("table_at","u64 tabs[20]; u64 table_at(u64 i) { return tabs[i]; }")
s=s.replace("ask(boot, 64, 1, 160, (u64)&doors, 0, 0, 0)","0").replace("copy((u8 *)doors, o_doors, 160);","").replace("give((u8 *)t_room); t_room = 0; give((u8 *)doors); doors = 0;","")
f=own.clang(s); g=f.g
T=[open(p,"rb").read() for p in sorted(glob.glob("/tmp/x/dell/SSDT*.dat"))]+[open("/tmp/x/dell/DSDT0.dat","rb").read()]
keep=[ctypes.create_string_buffer(t,len(t)) for t in T]; arr=(U*20).in_dll(g,"g_tabs")
for i,k in enumerate(keep): arr[i]=ctypes.addressof(k)
U.in_dll(g,"g_tables_many").value=len(T)-1
ec=(ctypes.c_uint8*256).in_dll(g,"g_ecs")
def word(p,v): ec[p]=v&255; ec[p+1]=v>>8
word(0x20,3684); word(0x1e,2100); word(0x22,11400); word(0x26,60475); ec[0x29]=2; ec[0x28]=6
exec(open("/tmp/x/ecs.py").read())
def out(var,n=600): return ctypes.string_at(ctypes.addressof((ctypes.c_char*n).in_dll(g,"g_"+var))).decode("latin1")
print("battery_look ->",f("battery_look")); print("tables left out:",U.in_dll(g,"g_t_left_out").value,out("t_table_wrong",120))
b=ctypes.create_string_buffer(1200); f("battery_words",b); print(b.value.decode("latin1")); print("ports: data %x order %x"%(U.in_dll(g,"g_ec_data").value,U.in_dll(g,"g_ec_order").value))
n=U.in_dll(g,"g_ecwn").value; w=(U*4096).in_dll(g,"g_ecw"); print("written to the helper chip:",["%02x=%02x"%(w[i]>>8,w[i]&255) for i in range(n)]); print("ports written:",U.in_dll(g,"g_pwn").value,"memory written:",U.in_dll(g,"g_mw").value,"room used:",U.in_dll(g,"g_t_used").value,"steps",U.in_dll(g,"g_t_steps").value)
