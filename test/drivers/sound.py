import sys,re,wave,math,struct; ESCK="\x1b"
src=open("/tmp/t/look.py").read().replace("FAKE=len(sys.argv)>1","FAKE=False")
src=src[:src.index('go("auto off")')].replace('"VGA,edid=on,xres=1280,yres=800")','"VGA,edid=on,xres=1280,yres=800","-audiodev","wav,id=a,path=/tmp/t/out.wav","-device","intel-hda","-device",os.environ["CODEC"]+",audiodev=a")')
# a test file: 22050 a second, one ear, 660 Hz, 0.7 s
w=wave.open("/tmp/t/a.wav","wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes(b"".join(struct.pack("<h",int(20000*math.sin(2*math.pi*660*i/22050))) for i in range(15435))); w.close()
src=src.replace('p=PC(','subprocess.check_call("MTOOLS_SKIP_CHECK=1 mcopy -i q.img@@1M /tmp/t/a.wav ::/a.wav",shell=True)\np=PC(')
exec(src); go("auto off"); go("sound"); go("sound parts"); go("sound tone"); go("sound loud 80"); go("sound tone 1000"); go("sound a.wav"); go("sound golem.c"); go("sound nothing.wav"); go("sound"); 
p.off()
