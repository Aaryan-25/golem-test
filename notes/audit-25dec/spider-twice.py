# spider-twice.py: catches the two false alarms of the spider (B1, B2) on a pretend PC with a pretend GitHub. Pictures go into WORKFOLDER.
#   python3 notes/audit-25dec/spider-twice.py b1|b2|b8 WORKFOLDER     SEC=330: how long. After the mending: b1 no spider at all, b2 one spider and no more
#   b8: a page is open, and a task opens files and goes back: Lantern comes back with old sand (B8). After the mending the menu and the eye are whole
import sys,os,time,socket,re
T=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../test/'); sys.path.insert(0,T); case=sys.argv[1]; W=os.path.abspath(sys.argv[2]); sys.argv=[T+'carapace.py',W]
src=open(T+'carapace.py').read().split('if os.environ.get("FAST")')[0]
src=src.replace('__file__','"%scarapace.py"'%T).replace('build("two", 71); build("three", 72); build("four", 73, 1);','build("two", 71);')
if case=='b1':   # no Wi-Fi chip here: the phone's success says the same sentence that a joined Wi-Fi says
    src=src.replace('    i = s.index("enum { VERSION = ")','    k="    online = 1; if (air) ear("; assert k in s; s=s.replace(k,"    show_line((u8 *)\\"wifi: joined \\\\\\"(name left out)\\\\\\", channel 11. From now on Golem\'s internet goes over it when no phone is plugged in.\\");\\n"+k)\n    i = s.index("enum { VERSION = ")',1)
exec(src)
now["efi"]="one"
os.system("printf github_pat_RIGHT1 > t; mcopy -o -i c.img@@1M t ::/token.txt; mdel -i c.img@@1M ::/golem/auto-off; printf 'a_first.txt\\nb_second.txt\\n' > d; mcopy -o -i c.img@@1M d ::/golem/done.txt")
if case=='b8': extra['c_look.txt']=b'play lantern<enter><wait 3><photo>files<enter><wait 5><esc><wait 4><photo><wait 6>\n'
if case=='b2':
    now["efi"]="two"; os.system("mcopy -n -i c.img@@1M ::/golem/pdf.c p.c; printf '\\n// mine\\n' >> p.c; mcopy -o -i c.img@@1M p.c ::/golem/pdf.c")
p=PC("c.img",phone=True,extra=("-vga","none","-device","VGA,xres=1360,yres=768,edid=on"))
from PIL import Image
if case=='b8':
    p.wait('or just type',120); e=time.time()+3
    while time.time()<e: p.pump(.2)
    p.send('help\r')
t0=time.time(); n=0
while time.time()-t0<float(os.environ.get('SEC','330')):
    e=time.time()+3
    while time.time()<e: p.pump(.2)
    try: p.hand("screendump %s/s.ppm"%W); im=Image.open(W+'/s.ppm').convert('L')
    except Exception as x: print(x); continue
    n+=1; im.save(W+'/f%03d.png'%n); print(n,round(time.time()-t0),flush=True)
print(len(seen),[x[1][-40:] for x in seen][:12]); p.off()
