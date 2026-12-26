import os; src=open("/tmp/t/look6.py").read(); src=src[:src.index("for c in")]
if os.environ.get("DISK"): src=src.replace('"file=/tmp/x/t.aml",','"file=/tmp/x/t.aml","-drive","if=none,id=hd,format=raw,file=/tmp/t/hd.img","-device","ide-hd,drive=hd",')
exec(src)
for c in os.environ["CMDS"].split(";"): go(c)
p.off()
