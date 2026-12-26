# sheet.py NAME NAME ...: the pictures of look.py side by side: /tmp/look/all.png
from PIL import Image; import sys
n=sys.argv[1:]; a=[Image.open('/tmp/look/%s.png'%x).convert('RGB') for x in n]; w,h=a[0].size; r=(len(a)+1)//2
o=Image.new('RGB',(w*2+10,(h+10)*r),(255,0,0))
for i,m in enumerate(a): o.paste(m,((i%2)*(w+10),(i//2)*(h+10)))
o.save('/tmp/look/all.png')
