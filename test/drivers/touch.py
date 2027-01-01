src=open("/tmp/x/dell.py").read(); a=src.index("f=own.clang(s)"); b=src.index("ec=(ctypes")
SIM=r'''
u8 dt[64] = { 0x05,1,9,2,0xa1,1,0x85,1,9,1,0xa1,0,5,9,0x19,1,0x29,2,0x25,1,0x75,1,0x95,2,0x81,2,0x95,6,0x81,3,5,1,9,0x30,9,0x31,0x15,0x81,0x25,0x7f,0x75,8,0x95,2,0x81,6,0xc0,0xc0 };
u8 mem_[16384]; u64 ptr, nw, on_, tar, resets, orders_seen, abrt, rq_n, rq_a; u8 fifo[4096]; u64 fh, ft; u8 ev[64]; u64 evn, evi; u8 wb[8]; u64 most_out;
void setup() { u8 *c = mem_ + 1; put16((u64)c, 30); put16((u64)c + 2, 0x100); put16((u64)c + 4, 48); put16((u64)c + 6, 0x100); put16((u64)c + 8, 0x2000); put16((u64)c + 10, 32); put16((u64)c + 16, 0x3000); put16((u64)c + 18, 0x3002); put16((u64)c + 20, 0x04f3); put16((u64)c + 22, 0x303a); copy(mem_ + 0x100, dt, 48);
  ev[0]=0; ev[1]=5; ev[2]=0xfb; ev[3]=0; ev[4]=0; ev[5]=0x80; ev[6]=1; ev[7]=0; ev[8]=0; evn = 3; }
u64 inreg, inpos; u8 msg[40];
u8 rbyte() { if (nw == 0 && !inreg) { inreg = 1; inpos = 0; fill(msg, 0, 40); if (resets && evi < evn) { put16((u64)msg, 6); msg[2] = 1; copy(msg + 3, ev + evi * 3, 3); evi++; } } if (inreg) { u8 r = 0xff; if (inpos < 32) r = msg[inpos]; inpos++; return r; } u8 r = 0; if (ptr < 16384 && ptr < 0x2000) r = mem_[ptr]; ptr++; return r; }
u64 chip_read(u64 c, u64 p, u64 at) { if (at == 0xfc) return 0x44570140; if (at == 0x9c) return on_; if (at == 0x70) { if (ft == fh) return 6; return 14; } if (at == 0x78) return ft - fh; if (at == 0x34) return abrt << 6; if (at == 0x54) { abrt = 0; return 0; } if (at == 0x10) { u8 r = fifo[fh & 4095]; fh++; return r; } return 0; }
u64 chip_write(u64 c, u64 p, u64 at, u64 n) { if (at == 0x6c) on_ = n & 1; if (at == 4) tar = n; if (at == 0x10) { if (tar != 0x15) { abrt = 1; return 1; } if (n & 0x100) { fifo[ft & 4095] = rbyte(); ft++; if (ft - fh > most_out) most_out = ft - fh; } else { if (nw < 8) wb[nw] = (u8)n; nw++; if (nw == 2) ptr = get16((u64)wb); if (nw == 4 && ptr == 0x3000) { orders_seen = orders_seen << 16 | get16((u64)wb + 2); if (wb[3] == 1) resets = 1; } } if (n & 0x200) { nw = 0; inreg = 0; } } return 1; }
u64 chip_card(u64 c, u64 at) { return 0; }
u64 chips_ask() { chips_many = 1; return 0; }
u64 chip_open(u64 all, u64 i) { return 77; }
'''
import re
src2=src[:a]
exec(src2)
for n in ("chip_read","chip_write","chip_card","chips_ask","chip_open"):
    m=re.search(r"^u64 "+n+r"\([^)]*\) \{.*\}[^\n]*$",s,re.M) or re.search(r"^u64 "+n+r"\([^)]*\)\n\{\n(?:[^}\n][^\n]*\n|\n)*\}$",s,re.M); assert m,n; s=s[:m.start()]+s[m.end():]
k=s.index("// chip_find:"); s=s[:k]+SIM+s[k:]
# l_get direct
for n,new in (("l_get","u64 l_get(u64 at) { return chip_read(0, 0, at); }"),("l_put","void l_put(u64 at, u64 n) { chip_write(0, 0, at, n); }")):
    m=re.search(r"^(u64|void) "+n+r"\([^)]*\) \{.*\}[^\n]*$",s,re.M); s=s[:m.start()]+new+s[m.end():]
s=s.replace("ask(o, 112, o, at, at + 8, at + 16, at + 24, 0) == 0","where_is(at)").replace("u64 touch_wires(u64 x)\n","u64 loc;\nu64 where_is(u64 at) { put64(at + 16, 0x17); return 1; }\nu64 touch_wires(u64 x)\n")
exec(src[a:b])
f("setup"); V=lambda n: U.in_dll(g,"g_"+n).value
print("touch_wake ->",f("touch_wake"), "" if V("touch_ready") else ctypes.string_at(V("touch_why")).decode())
print("name",ctypes.string_at(ctypes.addressof((ctypes.c_char*100).in_dll(g,"g_touch_name"))).decode(),"address %x card %x"%(V("line_to"),V("touch_place")),"orders %x"%V("orders_seen"),"ready",V("touch_ready"))
print("message",V("m_number"),"button bit",V("m_button"),"x",V("m_x"),V("m_x_bits"),"y",V("m_y"),V("m_y_bits"),"most ahead",V("most_out"))
for i in range(5): print("message ->",f("touch_message"),"x",V("touch_x"),"left" if V("touch_left") else "","y",V("touch_y"),"up" if V("touch_up") else "","press",V("touch_press"))
U.in_dll(g,"g_line_to").value=0x33; f("line_wake"); b=ctypes.create_string_buffer(40); print("wrong address ->",f("touch_read",1,b,30),ctypes.string_at(V("touch_why")).decode())
