# split.py: breaks crowded lines (longer than MOST) of our C into several. It only moves line ends and comments; prove afterwards that the program is the same.
import sys
MOST=130
def scan(s):                       # -> code, comment (outside strings)
    q=None;i=0
    while i<len(s):
        c=s[i]
        if q:
            if c=="\\": i+=1
            elif c==q: q=None
        elif c in "\"'": q=c
        elif s.startswith("//",i): return s[:i].rstrip(),s[i:]
        i+=1
    return s.rstrip(),""
def parts(b):                      # top-level statements of a line; a { } block stays with its statement
    out=[];q=None;p=br=0;st=0;i=0
    while i<len(b):
        c=b[i]
        if q:
            if c=="\\": i+=1
            elif c==q: q=None
        elif c in "\"'": q=c
        elif c=="(": p+=1
        elif c==")": p-=1
        elif c=="{": br+=1
        elif c=="}": br-=1
        if not q and p==0 and br==0 and c in ";}" and not b[i+1:].lstrip().startswith("else") and (c==";" or b[i+1:].strip() and b[i+1:].strip()[0] not in ";,)"):
            out.append(b[st:i+1].strip()); st=i+1
        if br<0 or p<0: return None
        i+=1
    if b[st:].strip(): out.append(b[st:].strip())
    return out if br==0 and p==0 else None
def block(t):                      # "head { body }" at the end of t
    if not t.endswith("}"): return None
    q=None;d=0;p=0;i=0;start=None
    while i<len(t):
        c=t[i]
        if q:
            if c=="\\": i+=1
            elif c==q: q=None
        elif c in "\"'": q=c
        elif c=="(": p+=1
        elif c==")": p-=1
        elif c=="{" and p==0:
            if d==0: start=i
            d+=1
        elif c=="}" and p==0: d-=1
        i+=1
    return (t[:start].rstrip(),t[start+1:-1].strip()) if d==0 and start is not None else None
def elses(t):                      # split "if {..} else ..": pieces that begin with else
    q=None;d=p=0;i=0;cut=[0]
    while i<len(t):
        c=t[i]
        if q:
            if c=="\\": i+=1
            elif c==q: q=None
        elif c in "\"'": q=c
        elif c in "({": d+=1
        elif c in ")}": d-=1
        elif d==0 and t.startswith("else",i) and t[i-1]==" " and not t[i+4].isalnum(): cut.append(i)
        i+=1
    return [t[a:b].strip() for a,b in zip(cut,cut[1:]+[len(t)])]
def lay(b,ind):
    if len(ind)+len(b)<=MOST: return [ind+b]
    ps=parts(b)
    if ps is None: return None
    if len(ps)>1:
        out=[];cur=""
        for x in ps:
            if len(ind)+len(x)>MOST:
                if cur: out.append(ind+cur);cur=""
                r=lay(x,ind)
                if r is None: return None
                out+=r
            elif cur and len(ind)+len(cur)+1+len(x)>MOST: out.append(ind+cur);cur=x
            else: cur=(cur+" "+x).strip()
        if cur: out.append(ind+cur)
        return out
    t=ps[0]; es=elses(t)
    if len(es)>1:
        out=[]
        for e in es:
            r=lay(e,ind)
            if r is None: return None
            out+=r
        return out
    k=block(t)
    if k and k[1] and not k[0].endswith("=") and "= {" not in t[:len(k[0])+3]:
        r=lay(k[1],ind+"    ")
        if r is None: return None
        return ([ind+k[0],ind+"{"] if not ind else [ind+k[0]+" {"])+r+[ind+"}"]
    return [ind+t]
def do(f):
    out=[];n=0
    for l in open(f).read().split("\n"):
        if len(l)<=MOST or l.lstrip().startswith("//") or l.endswith("\\"): out.append(l);continue
        c,m=scan(l); ind=l[:len(l)-len(l.lstrip())]
        if l.startswith(("u8 ","u64 ","enum","typedef","#")) and "{" in c and "(" not in c.split("{")[0]: out.append(l);continue
        r=lay(c.strip(),ind)
        if r is None: out.append(l);continue
        if m and (len(r)>1 or len(l)>MOST): out.append(ind+m); out+=r
        else: out+=r[:-1]+[r[-1]+("      "+m if m else "")]
        n+=1
    open(f,"w").write("\n".join(out)); print(f,n,"lines opened up, longest now",max(map(len,out)))
for f in sys.argv[1:]: do(f)
