# look.py IMAGE step step ...: start an image on a pretend PC as wide as the Dell's screen (170 by 40 letters), press REAL keys, take pictures.
#   t:TEXT types it    k:KEY one key (ret, esc, down, pgdn, ctrl-e)    w:SECONDS waits    p:NAME a picture, /tmp/look/NAME.png
#   python3 test/look.py OUT/golem6.img w:42 "t:wifi " w:1 p:box k:esc      (Lantern is there after about 42 seconds without KVM)
#   Without "-serial none" the firmware only gives 100 by 31 letters. test/sheet.py puts several pictures into one.
import subprocess,sys,time,socket,shutil,os
img,steps=sys.argv[1],sys.argv[2:]
os.makedirs("/tmp/look",exist_ok=True); shutil.copy(img,"/tmp/look/i.img"); shutil.copy("/usr/share/OVMF/OVMF_VARS_4M.fd","/tmp/look/v.fd")
try: os.remove("/tmp/look/m")
except OSError: pass
# SCREEN="VGA,edid=on,vgamem_mb=64,xres=2560,yres=1440": another screen than the Dell's
# FAST=1: with the real processor, if it's Intel's and lets us: then Mantle's rooms work here too (the repo golem-for-xp, .github/workflows/rooms-fast.yml)
q=subprocess.Popen(["qemu-system-x86_64"]+(["-enable-kvm","-cpu","host,+vmx"] if os.environ.get("FAST") else ["-cpu","max"])+["-machine","q35","-m",os.environ.get("MEGA","512"),"-display","none","-net","none","-serial","none","-device",os.environ.get("SCREEN","VGA,xres=1360,yres=768"),
"-monitor","unix:/tmp/look/m,server,nowait","-drive","if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd","-drive","if=pflash,format=raw,file=/tmp/look/v.fd",
"-drive","if=none,id=d,format=raw,cache=unsafe,file=/tmp/look/i.img","-device","qemu-xhci,id=x","-device","usb-storage,drive=d,bus=x.0,bootindex=0"]+os.environ.get("EXTRA","").split())
time.sleep(2); s=socket.socket(socket.AF_UNIX); s.connect("/tmp/look/m"); time.sleep(.3); s.recv(9999)
def h(o):
    s.sendall(o.encode()+b"\n"); time.sleep(.12); s.recv(99999)
N={" ":"spc",".":"dot","-":"minus","/":"slash","\\":"backslash",":":"shift-semicolon","_":"shift-minus"}
try:
    for x in steps:
        c,v=x[0],x[2:]
        if c=="t":
            for l in v: h("sendkey "+(N.get(l) or ("shift-"+l.lower() if l.isupper() else l)))
        if c=="k": h("sendkey "+v)
        if c=="w": time.sleep(float(v))
        if c=="p":
            h("screendump /tmp/look/%s.ppm"%v); time.sleep(.6)
            subprocess.run([sys.executable,"-c","from PIL import Image;import sys;Image.open(sys.argv[1]).save(sys.argv[2])","/tmp/look/%s.ppm"%v,"/tmp/look/%s.png"%v])
finally: q.kill()
