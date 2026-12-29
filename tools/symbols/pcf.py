"""Reads X11 .pcf.gz pixel fonts."""
import gzip,struct
def load(path):
    d=gzip.open(path).read(); n=struct.unpack('<I',d[4:8])[0]; T={}
    for i in range(n):
        t,f,s,o=struct.unpack('<4I',d[8+16*i:24+16*i]); T[t]=(f,s,o)
    def E(o): f=struct.unpack('<I',d[o:o+4])[0]; return f,('>' if f&4 else '<')
    o=T[4][2]; f,e=E(o); met=[]
    if f&0x100:
        c=struct.unpack(e+'H',d[o+4:o+6])[0]
        for i in range(c): met.append(tuple(b-128 for b in d[o+6+5*i:o+11+5*i]))
    else:
        c=struct.unpack(e+'I',d[o+4:o+8])[0]
        for i in range(c): met.append(struct.unpack(e+'5h',d[o+8+12*i:o+18+12*i]))
    o=T[8][2]; f,e=E(o); c=struct.unpack(e+'I',d[o+4:o+8])[0]
    off=struct.unpack(e+'%dI'%c,d[o+8:o+8+4*c]); base=o+8+4*c+16; pad=1<<(f&3); msb=f&8; unit=1<<((f>>4)&3); bmsb=f&4
    o=T[32][2]; f,e=E(o); a,b,h1,h2,_=struct.unpack(e+'5h',d[o+4:o+14]); g={}
    k=o+14
    for hi in range(h1,h2+1):
        for lo in range(a,b+1):
            i=struct.unpack(e+'H',d[k:k+2])[0]; k+=2
            if i==0xffff: continue
            l,r,w,asc,desc=met[i]; W=r-l; stride=((W+7)//8+pad-1)//pad*pad; rows=[]
            for y in range(asc+desc):
                rb=bytearray(d[base+off[i]+y*stride:base+off[i]+(y+1)*stride])
                if (not not msb)!=(not not bmsb) and unit>1:
                    for z in range(0,len(rb),unit): rb[z:z+unit]=rb[z:z+unit][::-1]
                rows.append([(rb[x>>3]>>((7-x%8) if msb else x%8))&1 for x in range(W)])
            g[hi*256+lo]=(l,asc,w,rows)
    return g
