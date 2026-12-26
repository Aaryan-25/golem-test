import numpy as np
b=open("/tmp/t/out.wav","rb").read()[44:]; r=int.from_bytes(open("/tmp/t/out.wav","rb").read()[24:28],"little"); a=np.frombuffer(b[:len(b)//4*4],"<i2").reshape(-1,2).astype(float)
print("rate",r,"seconds",len(a)/r); n=r//10; last=None
for i in range(0,len(a)-n,n):
    s=a[i:i+n,0]; e=np.abs(s).max(); f=np.abs(np.fft.rfft(s*np.hanning(n))).argmax()*r/n if e>50 else 0; print("%.1f:%d/%d"%(i/r,f,e),end=" ")
print("ears equal:",np.array_equal(a[:,0],a[:,1]))
