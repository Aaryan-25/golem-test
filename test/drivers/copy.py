import os; import sys,ctypes,random; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)) + "/.."); import own
src=own.scripts("golem"); f=own.clang(own.memory(src)); R=random.Random(1); bad=0
base=bytes(R.randrange(256) for _ in range(200))
for n in range(0,70):
    for d in range(0,80):
        for (a,b) in ((40,40+d),(40+d,40)):
            m=bytearray(base); buf=ctypes.create_string_buffer(bytes(m),200); p=ctypes.addressof(buf); f("copy",p+a,p+b,n); m[a:a+n]=base[b:b+n]; bad+= buf.raw!=bytes(m)
    buf=ctypes.create_string_buffer(base,200); p=ctypes.addressof(buf); f("fill",p+7,0x1ab,n); m=bytearray(base); m[7:7+n]=b"\xab"*n; bad+=buf.raw!=bytes(m)
    for k in range(-1,n):
        x=bytearray(base[:n]); 
        if k>=0: x[k]^=1
        bx=ctypes.create_string_buffer(bytes(x),n+1); bad+= f("same_bytes",ctypes.addressof(bx),ctypes.create_string_buffer(base,200),n)!=(k<0)
print("wrong:",bad)
