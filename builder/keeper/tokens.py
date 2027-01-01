# tokens.py OLD NEW FILES...: are these scripts the same, except for spaces, line ends and comments?
import sys
def tok(t):
    out=[];i=0
    while i<len(t):
        c=t[i]
        if t.startswith("//",i): i=t.find("\n",i); i=len(t) if i<0 else i; continue
        if c in "\"'":
            j=i+1
            while t[j]!=c: j+=2 if t[j]=="\\" else 1
            out.append(t[i:j+1]); i=j+1; continue
        if c.isspace(): i+=1; continue
        if c.isalnum() or c=="_":
            j=i
            while j<len(t) and (t[j].isalnum() or t[j]=="_"): j+=1
            out.append(t[i:j]); i=j; continue
        # braces added around one block are not allowed: everything must match
        out.append(c); i+=1
    return out
bad=0
for f in sys.argv[3:]:
    a,b=tok(open(sys.argv[1]+"/"+f).read()),tok(open(sys.argv[2]+"/"+f).read())
    if a!=b: bad+=1; print("DIFFERENT",f)
print("all the same" if not bad else f"{bad} differ")
