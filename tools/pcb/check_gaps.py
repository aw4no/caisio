import pcbnew,math,sys
b=pcbnew.LoadBoard('graphcalc/graphcalc.kicad_pcb'); T=pcbnew.ToMM
segs=[]
for t in b.GetTracks():
    via=t.GetClass()=="PCB_VIA"
    a=t.GetStart(); z=t.GetStart() if via else t.GetEnd()
    w=T(t.GetWidth()); L=(0,1) if via else (0 if t.GetLayer()==pcbnew.F_Cu else 1,)
    segs.append((t.GetNetname(),L,(T(a.x),T(a.y)),(T(z.x),T(z.y)),w/2))
def pd(p,a,c):
    dx,dy=c[0]-a[0],c[1]-a[1]; l=dx*dx+dy*dy
    u=0 if l==0 else max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/l))
    return math.hypot(p[0]-a[0]-u*dx,p[1]-a[1]-u*dy)
def cr(a,b_,c,d):
    o=lambda p,q,r:(q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0])
    return o(a,b_,c)*o(a,b_,d)<0 and o(c,d,a)*o(c,d,b_)<0
worst=9
for i,(n,L,a,c,r) in enumerate(segs):
    for n2,L2,d,e,r2 in segs[i+1:]:
        if n==n2 or not set(L)&set(L2): continue
        if min(a[0],c[0])-max(d[0],e[0])>1 or min(d[0],e[0])-max(a[0],c[0])>1: continue
        g=0 if cr(a,c,d,e) else min(pd(a,d,e),pd(c,d,e),pd(d,a,c),pd(e,a,c))
        worst=min(worst,g-r-r2)
print("smallest copper gap between different nets (tracks/vias), mm:",round(worst,3))
