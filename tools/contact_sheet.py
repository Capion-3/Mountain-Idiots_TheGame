# contact.py OUT.png COLS SCALE_DIV img1.png img2.png ...  -> grid of downscaled screenshots
import sys, zlib, struct
def readpng(p):
    d=open(p,'rb').read(); i=8; idat=b''
    while i<len(d):
        n=struct.unpack('>I',d[i:i+4])[0]; t=d[i+4:i+8]; c=d[i+8:i+8+n]
        if t==b'IHDR': w,h,bd,ct=struct.unpack('>IIBB',c[:10])
        if t==b'IDAT': idat+=c
        i+=12+n
    raw=zlib.decompress(idat); bpp=4 if ct==6 else 3; s=w*bpp+1; prev=bytearray(w*bpp); rows=[]
    for y in range(h):
        f=raw[y*s]; line=bytearray(raw[y*s+1:(y+1)*s])
        if f:
            for x in range(len(line)):
                a=line[x-bpp] if x>=bpp else 0; b=prev[x]; c=prev[x-bpp] if x>=bpp else 0
                if f==1: line[x]=(line[x]+a)&255
                elif f==2: line[x]=(line[x]+b)&255
                elif f==3: line[x]=(line[x]+(a+b)//2)&255
                elif f==4:
                    p_=a+b-c; pa,pb,pc=abs(p_-a),abs(p_-b),abs(p_-c)
                    line[x]=(line[x]+(a if pa<=pb and pa<=pc else (b if pb<=pc else c)))&255
        rows.append(line); prev=line
    return w,h,bpp,rows
out, cols, div = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); files=sys.argv[4:]
imgs=[readpng(f) for f in files]
w,h=imgs[0][0],imgs[0][1]; W2,H2=w//div,h//div; rowsN=(len(imgs)+cols-1)//cols
canvas=[bytearray(W2*cols*3) for _ in range(H2*rowsN)]
for k,(w_,h_,b_,rows) in enumerate(imgs):
    ox,oy=(k%cols)*W2,(k//cols)*H2
    for y in range(H2):
        r=rows[y*div]
        for x in range(W2): canvas[oy+y][(ox+x)*3:(ox+x)*3+3]=r[x*div*b_:x*div*b_+3]
raw=b''.join(b'\x00'+bytes(r) for r in canvas)
def chunk(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
open(out,'wb').write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',W2*cols,H2*rowsN,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))
