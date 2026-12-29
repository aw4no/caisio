import pcbnew, heapq, math, random
from design import *
mm=pcbnew.FromMM; V=lambda x,y: pcbnew.VECTOR2I(mm(x),mm(y))
OX,OY=100.0,40.0
b=pcbnew.NewBoard("graphcalc/graphcalc.kicad_pcb")
nets={}
for p in parts.values():
    for n in p[4].values():
        if n not in nets: nets[n]=pcbnew.NETINFO_ITEM(b,n); b.Add(nets[n])
def circle(owner,x,y,r,layer,w=0.15,fill=False):
    s=pcbnew.PCB_SHAPE(owner) if owner is b else pcbnew.FP_SHAPE(owner)
    s.SetShape(pcbnew.SHAPE_T_CIRCLE); s.SetCenter(V(x,y)); s.SetEnd(V(x+r,y)); s.SetWidth(mm(w)); s.SetFilled(fill); s.SetLayer(layer); owner.Add(s)
def dome(ref):
    f=pcbnew.FOOTPRINT(b)
    f.SetAttributes(pcbnew.FP_SMD|pcbnew.FP_ALLOW_SOLDERMASK_BRIDGES|pcbnew.FP_EXCLUDE_FROM_POS_FILES|pcbnew.FP_EXCLUDE_FROM_BOM)
    for num,s in (("1",-1),("2",1)):
        tr=(parts[ref][0],s) in (("EXP",1),("FORMAT",-1))      # side facing a USB shell tab
        ax,aw,o_,i_,fe=(1.7,0.3,1.85,1.55,1.7) if tr else (1.95,0.4,2.2,1.7,1.95)
        p=pcbnew.PAD(f); p.SetNumber(num); p.SetAttribute(pcbnew.PAD_ATTRIB_SMD); p.SetShape(pcbnew.PAD_SHAPE_CUSTOM)
        ls=pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); p.SetLayerSet(ls)
        p.SetAnchorPadShape(pcbnew.PAD_SHAPE_CIRCLE); p.SetSize(V(aw,aw)); p.SetPos0(V(s*ax,0)); p.SetPosition(V(s*ax,0))
        def rect(x1,y1,x2,y2):
            v=pcbnew.VECTOR_VECTOR2I()
            for x,y in ((x1,y1),(x2,y1),(x2,y2),(x1,y2)): v.append(V(x-s*ax,y))
            p.AddPrimitivePoly(v,0,True)
        rect(min(s*i_,s*o_),-1.8,max(s*i_,s*o_),1.8)
        for y in ((-1.6,0,1.6) if s<0 else (-0.8,0.8)):
            rect(*((-fe,y-0.2,1.2,y+0.2) if s<0 else (-1.2,y-0.2,fe,y+0.2)))
        f.Add(p)
    nm=parts[ref][0]
    m=pcbnew.FP_SHAPE(f); m.SetWidth(mm(0.01)); m.SetFilled(True); m.SetLayer(pcbnew.F_Mask)
    if nm in ("EXP","FORMAT"):
        m.SetShape(pcbnew.SHAPE_T_RECT); xa,xb=(-2.6,1.9) if nm=="EXP" else (-1.9,2.6)
        m.SetStart0(V(xa,-2.1)); m.SetEnd0(V(xb,2.1))
    else:
        m.SetShape(pcbnew.SHAPE_T_CIRCLE); m.SetStart0(V(0,0)); m.SetEnd0(V(3.0,0))
    m.SetDrawCoord(); f.Add(m)
    return f
def pads(n):
    f=pcbnew.FOOTPRINT(b); f.SetAttributes(pcbnew.FP_SMD|pcbnew.FP_EXCLUDE_FROM_POS_FILES)
    for i in range(n):
        q=pcbnew.PAD(f); q.SetNumber(str(i+1)); q.SetAttribute(pcbnew.PAD_ATTRIB_SMD); q.SetShape(pcbnew.PAD_SHAPE_RECT)
        ls=pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.F_Mask); q.SetLayerSet(ls); q.SetSize(V(1.6,2.6))
        xx=(i-(n-1)/2)*2.54; q.SetPos0(V(xx,0)); q.SetPosition(V(xx,0)); f.Add(q)
    return f
# screw-post holes copied from the fx-880BTG board (centres; x from board centre, y from top edge)
PAIRS=[(20.75,10.5),(22.6,32.1),(22.6,52.2),(20.7,87.2),(20.7,97.8)]   # half spacing, y
HOLES=[(s*x,y) for x,y in PAIRS for s in (-1,1)]
HR=2.15; NOTCH=[(x,y) for x,y in HOLES if y>95]
fps={}
for ref,(val,lib,fp,sym,pn,pos,rot,back) in parts.items():
    f=(dome(ref) if fp=="DOME" else pads(int(sym[-2:]))) if lib is None else pcbnew.FootprintLoad(f"/usr/share/kicad/footprints/{lib}.pretty",fp)
    f.SetReference(ref); f.SetValue(val); f.SetFPID(pcbnew.LIB_ID(lib or "graphcalc",fp))
    b.Add(f); f.SetPosition(V(OX+pos[0],OY+pos[1])); f.SetOrientationDegrees(rot)
    if back: f.Flip(f.GetPosition(),True)
    for p in f.Pads():
        n=pn.get(p.GetNumber())
        if n: p.SetNet(nets[n])
    f.Reference().SetVisible(False)
    f.Value().SetVisible(False)
    if ref=="U2":   # no radio: drop antenna keep-out; no through-hole thermal vias (keys are on the other side)
        for z_ in list(f.Zones()): f.Remove(z_)
        for q in list(f.Pads()):
            if q.GetAttribute()==pcbnew.PAD_ATTRIB_PTH: f.Remove(q)
        for g_ in list(f.GraphicalItems()):
            if g_.GetLayer() in (pcbnew.F_CrtYd,pcbnew.B_CrtYd): f.Remove(g_)
    fps[ref]=f
# ---- keep back-side parts from overlapping
def box(f):
    xs=[];ys=[]
    for q in f.Pads():
        bb=q.GetBoundingBox(); xs+= [pcbnew.ToMM(bb.GetLeft())-OX,pcbnew.ToMM(bb.GetRight())-OX]; ys+=[pcbnew.ToMM(bb.GetTop())-OY,pcbnew.ToMM(bb.GetBottom())-OY]
    return (min(xs),min(ys),max(xs),max(ys))
taken=[(-9.9,MY-13.2,9.9,MY+13.5)]+[(x-HR-0.2,y-HR-0.2,x+HR+0.2,(100 if y>95 else y+HR+0.2)) for x,y in HOLES]
taken.append(box(fps["J7"]))
todo=["J3","J4","J5","S1","S2","U1","C3","C2","C4","R3","R4","R5"]+[f"D{k}" for k in range(1,49)]+["C1","R1","R2"]
cand=sorted([(i*0.5,j*0.5) for i in range(-30,31) for j in range(-30,31)],key=lambda c:c[0]**2*1.2+c[1]**2)
for ref in todo:
    f=fps[ref]; x0,y0=parts[ref][5]
    for dx,dy in cand:
        f.SetPosition(V(OX+x0+dx,OY+y0+dy)); a=box(f); a=(a[0]-0.2,a[1]-0.2,a[2]+0.2,a[3]+0.2)
        if a[0]<-32.5 or a[2]>32.5 or a[1]<0.8 or a[3]>99.2: continue
        if any(a[0]<t[2]+0.7 and t[0]<a[2]+0.7 and a[1]<t[3]+0.7 and t[1]<a[3]+0.7 for t in taken): continue
        taken.append(a); break
    else: raise SystemExit("no room for "+ref)
# outline, holes, labels
X0,X1,Y0,Y1=-33.5,33.5,0,100
def edge(a_,b_):
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1))
    s.SetStart(V(OX+a_[0],OY+a_[1])); s.SetEnd(V(OX+b_[0],OY+b_[1])); b.Add(s)
edge((X0,Y0),(X1,Y0)); edge((X1,Y0),(X1,Y1)); edge((X0,Y1),(X0,Y0))
last=(X1,Y1)
for x,y in sorted(NOTCH,reverse=True):      # open notches in the bottom edge, like the fx board
    edge(last,(x+HR,Y1)); edge((x+HR,Y1),(x+HR,y))
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1))
    s.SetArcGeometry(V(OX+x+HR,OY+y),V(OX+x,OY+y-HR),V(OX+x-HR,OY+y)); b.Add(s)
    edge((x-HR,y),(x-HR,Y1)); last=(x-HR,Y1)
edge(last,(X0,Y1))
for i,(x,y) in enumerate(h for h in HOLES if h not in NOTCH):
    f=pcbnew.FOOTPRINT(b); f.SetReference(f"H{i+1}"); f.SetAttributes(pcbnew.FP_BOARD_ONLY|pcbnew.FP_EXCLUDE_FROM_POS_FILES|pcbnew.FP_EXCLUDE_FROM_BOM)
    f.SetFPID(pcbnew.LIB_ID("graphcalc","BOSS_4.3"))
    q=pcbnew.PAD(f); q.SetAttribute(pcbnew.PAD_ATTRIB_NPTH); q.SetShape(pcbnew.PAD_SHAPE_CIRCLE); q.SetSize(V(2*HR,2*HR)); q.SetDrillSize(V(2*HR,2*HR)); q.SetLayerSet(q.UnplatedHoleMask()); f.Add(q)
    f.Reference().SetVisible(False); f.Value().SetVisible(False); b.Add(f); f.SetPosition(V(OX+x,OY+y))
def text(t,x,y,layer,size=1.0,mirror=False):
    s=pcbnew.PCB_TEXT(b); s.SetText(t); s.SetPosition(V(OX+x,OY+y)); s.SetLayer(layer); s.SetTextSize(V(size,size)); s.SetTextThickness(mm(0.15)); s.SetMirrored(mirror); b.Add(s); return s
for n,x,y in keys: text(n,x,y,pcbnew.Cmts_User,0.8)
for x,y in HOLES:
    s=pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_CIRCLE); s.SetLayer(pcbnew.Cmts_User); s.SetWidth(mm(0.2)); s.SetStart(V(OX+x,OY+y)); s.SetEnd(V(OX+x+HR,OY+y)); b.Add(s)
text("NOT FOR EXAMS",0,27,pcbnew.B_SilkS,1.4,True)
for ref,names in [("J3",["GND","3V3","SCK","MOSI","CS","DC","RST"]),("J4",["B+","GND"]),("J5",["SW","SW"])]:
    for q in fps[ref].Pads():
        px=pcbnew.ToMM(q.GetPosition().x)-OX; py=pcbnew.ToMM(q.GetPosition().y)-OY
        t=text(names[int(q.GetNumber())-1],px,py+3.0,pcbnew.B_SilkS,0.8,True)
        if ref in ("J3",): t.SetTextAngle(pcbnew.EDA_ANGLE(90,pcbnew.DEGREES_T))
for ref,t_ in (("S1","BOOT"),("S2","RESET")):
    q=fps[ref].GetPosition(); text(t_,pcbnew.ToMM(q.x)-OX,pcbnew.ToMM(q.y)-OY-2.6,pcbnew.B_SilkS,0.8,True)
# ---- hand-made fan-out of the fine-pitch USB pads
jp={}
for q in fps["J7"].Pads():
    jp[q.GetNumber()]=(pcbnew.ToMM(q.GetPosition().x)-OX,pcbnew.ToMM(q.GetPosition().y)-OY)
PY_=jp["A6"][1]; pre=[]; prev_=[]; usbterm={}
def seg(n,*pts):
    for a_,c_ in zip(pts,pts[1:]): pre.append((n,1,a_[0],a_[1],c_[0],c_[1]))
dm1,dm2=sorted([jp["A7"][0],jp["B7"][0]]); dp1,dp2=sorted([jp["A6"][0],jp["B6"][0]])
up=PY_-1.55   # just past the inner end of the pads
mid=(dm1+dm2)/2
for x in (dm1,dm2): seg("USB_DM",(x,PY_),(x,up))
seg("USB_DM",(dm1,up),(dm2,up)); seg("USB_DM",(mid,up),(mid,up-0.9)); usbterm["USB_DM"]=(mid,up-0.9,[1],0.4,0.4)
low=PY_+1.5
for x in (dp1,dp2): seg("USB_DP",(x,PY_),(x,low))
seg("USB_DP",(dp1,low),(dp2,low)); vx=(dp1+dp2)/2; seg("USB_DP",(vx,low),(vx,low+0.8)); prev_.append(("USB_DP",vx,low+0.8)); usbterm["USB_DP"]=(vx,low+0.8,[0,1],0.4,0.4)
for n,pad in (("CC1","A5"),("CC2","B5")):
    x=jp[pad][0]; dx=-0.9 if x<mid else 0.9
    seg(n,(x,PY_),(x,up),(x+dx,up-0.9)); usbterm[n]=(x+dx,up-0.9,[1],0.4,0.4)
# the two contacts beside the USB tabs leave upwards, between the tab and the key
esc={}
for k,(n,x,y) in enumerate(keys):
    if n in ("EXP","FORMAT"):
        s_,num=(1,"2") if n=="EXP" else (-1,"1")
        px,end=x+s_*1.7,y-3.5
        pre.append((parts[f"SW{k+1}"][4][num],0,px,y,px,end)); esc[(f"SW{k+1}",num)]=(px,end,[0],0.4,0.4)
NPTH=[(pcbnew.ToMM(q.GetPosition().x)-OX,pcbnew.ToMM(q.GetPosition().y)-OY) for q in fps["J7"].Pads() if q.GetAttribute()==pcbnew.PAD_ATTRIB_NPTH]
# ---------- two layer A* router ----------
G=0.2; NX=int((X1-X0)/G)+1; NY=int((Y1-Y0)/G)+1; N=NX*NY
HW=0.125; CLR=0.2; VR=0.3
import ctypes as C
R=C.CDLL('./r.so'); A=C.c_int*N
R.stamp.argtypes=[C.c_void_p,C.c_int,C.c_int]+[C.c_double]*8+[C.c_int]
def copy(a): b_=A(); C.memmove(b_,a,C.sizeof(A)); return b_
def idx(x,y): return int(round((y-Y0)/G))*NX+int(round((x-X0)/G))
def mark(a,i,net):
    if a[i]==0: a[i]=net
    elif a[i]!=net: a[i]=-1
def stamp(a,x1,y1,x2,y2,r,net): R.stamp(a,NX,NY,X0,Y0,G,x1,y1,x2,y2,r,net)
def stamp_rect(a,cx,cy,w,h,r,net):
    for j in range(max(0,int((cy-h/2-r-Y0)/G)),min(NY-1,int((cy+h/2+r-Y0)/G)+1)+1):
        for i in range(max(0,int((cx-w/2-r-X0)/G)),min(NX-1,int((cx+w/2+r-X0)/G)+1)+1):
            ex=max(abs(X0+i*G-cx)-w/2,0); ey=max(abs(Y0+j*G-cy)-h/2,0)
            if ex*ex+ey*ey<r*r: mark(a,j*NX+i,net)
width={n:(0.4 if n in("3V3","GND","BAT+","BAT_SW") else 0.25) for n in nets}
code={n:i+1 for i,n in enumerate(nets)}
def tm(n): return CLR+0.02     # margin around copper, track half width added per net
items=[]   # obstacle list: (kind, layer(s), geometry, net)
terms={n:[] for n in nets}
for ref,f in fps.items():
    for p in f.Pads():
        net=p.GetNetname(); c=code.get(net,-1)
        pos=p.GetPosition(); x=pcbnew.ToMM(pos.x)-OX; y=pcbnew.ToMM(pos.y)-OY
        th=p.GetAttribute()==pcbnew.PAD_ATTRIB_PTH
        if ref.startswith("SW"):
            layers=[0]; w,h=(0.3 if p.GetSize().x<mm(0.35) else 0.5),3.6
        else:
            bb=p.GetBoundingBox(); w,h=pcbnew.ToMM(bb.GetWidth()),pcbnew.ToMM(bb.GetHeight()); ox_=pcbnew.ToMM(bb.GetCenter().x)-OX; oy_=pcbnew.ToMM(bb.GetCenter().y)-OY
            layers=[0,1] if th else ([1] if p.IsOnLayer(pcbnew.B_Cu) else [0])
        items.append((layers,x if ref.startswith('SW') else ox_,y if ref.startswith('SW') else oy_,w,h,c,th))
        if ref=="J7" and net in usbterm: continue
        if (ref,p.GetNumber()) in esc: terms[net].append(esc[(ref,p.GetNumber())]); continue
        if net: terms[net].append((x if ref.startswith("SW") else ox_,y if ref.startswith("SW") else oy_,layers,w,h))
for n,t_ in usbterm.items(): terms[n].append(t_)
def build(hw):
    t=[A(),A()]; v=A()
    for layers,x,y,w,h,c,th in items:
        for l in layers: stamp_rect(t[l],x,y,w,h,CLR+hw+0.01,c)
        stamp_rect(v,x,y,w,h,CLR+VR+0.01,c)
        if th: stamp_rect(v,x,y,w,h,VR+0.1,-1)
    for n,x,y in keys:      # keep vias and foreign tracks out of the key contacts
        k=[i for i,(nn,xx,yy) in enumerate(keys) if (xx,yy)==(x,y)][0]+1
        stamp(v,x,y,x,y,3.3,-1)
        stamp(t[0],x,y,x,y,3.0+hw+0.05,-2 if False else -1)
    for l in range(2):
        for i in range(N):
            x=X0+(i%NX)*G; y=Y0+(i//NX)*G
            if x<X0+0.7 or x>X1-0.7 or y<Y0+0.7 or y>Y1-0.7: t[l][i]=-1; v[i]=-1
    for hx,hy in HOLES+[(x,y+1.2) for x,y in NOTCH]:
        for l in range(2): stamp(t[l],hx,hy,hx,hy,HR+0.65+hw,-1)
        stamp(v,hx,hy,hx,hy,HR+0.95,-1)
    for n,l,x1,y1,x2,y2 in pre:
        stamp(t[l],x1,y1,x2,y2,0.125+hw+CLR+0.01,code[n]); stamp(v,x1,y1,x2,y2,0.125+VR+CLR+0.01,code[n])
    for n,x,y in prev_:
        for l in range(2): stamp(t[l],x,y,x,y,VR+hw+CLR+0.01,code[n])
        stamp(v,x,y,x,y,2*VR+CLR+0.01,-1)
    for x,y in NPTH:
        for l in range(2): stamp(t[l],x,y,x,y,0.33+0.25+hw,-1)
        stamp(v,x,y,x,y,0.33+0.55,-1)
    return t,v
import numpy as np, time, os
base={hw:build(hw) for hw in (0.125,0.2)}
cnt=[np.zeros(N,np.int16) for _ in range(5)]; hist=[np.zeros(N,np.float32) for _ in range(5)]; pf=0.6
# inside each key, the key's own two nets may use the front layer
for hw,(t,v) in base.items():
    for k,(n,x,y) in enumerate(keys):
        for s,net in ((-1,parts[f"SW{k+1}"][4]["1"]),(1,parts[f"SW{k+1}"][4]["2"])):
            off=1.7 if (parts[f"SW{k+1}"][0],s) in (("EXP",1),("FORMAT",-1)) else 1.95
            for j in range(int((y-Y0-0.3)/G),int((y-Y0+0.3)/G)+1):
                for i in range(int(round((x+s*off-X0-(0 if s>0 else 1.4))/G)),int(round((x+s*off-X0+(1.4 if s>0 else 0))/G))+1):
                    t[0][j*NX+i]=code[net]
for layers,x,y,w,h,c,th in items:   # through-hole tabs stay clear even where they sit beside a key
    if th:
        for hw,(t,v) in base.items():
            for l in (0,1): stamp_rect(t[l],x,y,w,h,CLR+hw+0.012,c)
if os.environ.get("DBG"):
    for net in ("COL4","KEY46"):
        t,v=base[HW]; c=code[net]
        def free(l,i): return t[l][i] in (0,c)
        cellsof=lambda x,y,ls:[(l,idx(x,y)) for l in ls]
        comp={}
        for k,term in enumerate(terms[net]):
            x,y,ls,w,h=term
            st=[(l,idx(x,y)) for l in ls]; seen=set()
            print(net,k,(round(x,2),round(y,2)),ls,"cell",[t[l][i] for l,i in st],"code",c)
            st=[s for s in st if free(*s)]; seen=set(st)
            while st:
                l,i=st.pop()
                nb=[(l,i+1),(l,i-1),(l,i+NX),(l,i-NX),(l,i+NX+1),(l,i+NX-1),(l,i-NX+1),(l,i-NX-1)]
                if v[i] in (0,c) and free(1-l,i): nb.append((1-l,i))
                for q in nb:
                    if 0<=q[1]<N and q not in seen and free(*q): seen.add(q); st.append(q)
            print("   reach",len(seen), "terms reached",[j for j,tm_ in enumerate(terms[net]) if any((l,idx(tm_[0],tm_[1])) in seen for l in tm_[2])])
    raise SystemExit
tracks=[]; vias=[]   # (net,layer,x1,y1,x2,y2) / (net,x,y)
def route(net,order_seed):
    hw=width[net]/2; t,v=base[0.125 if hw<0.15 else 0.2]; c=code[net]
    t=[copy(t[0]),copy(t[1])]; v=copy(v)
    k=0 if hw<0.15 else 1
    pen=[(hist[i]+1.0)*(1.0+pf*cnt[i].astype(np.float32))-1.0+hist[i]*0 for i in (2*k,2*k+1,4)]
    pen=[np.ascontiguousarray(x,dtype=np.float32) for x in pen]
    PP=[x.ctypes.data_as(C.POINTER(C.c_float)) for x in pen]
    def cells(term):
        x,y,layers,w,h=term; out=[]
        rx=max(w/2-0.1,G/2+0.01); ry=max(h/2-0.1,G/2+0.01)
        if w==0.5 and h==3.6: rx,ry=0.3,0.25
        for j in range(int(math.ceil((y-ry-Y0)/G)),int((y+ry-Y0)/G)+1):
            for i in range(int(math.ceil((x-rx-X0)/G)),int((x+rx-X0)/G)+1):
                for l in layers:
                    if t[l][j*NX+i] in (0,c): out.append(l*N+j*NX+i)
        return out
    pend=terms[net][:]
    first=pend.pop(0)
    tree={s:first for s in cells(first)}
    if not tree: raise RuntimeError(net)
    newt=[]; newv=[]
    while pend:
        goal={}
        for k,tm_ in enumerate(pend):
            for s in cells(tm_): goal[s]=k
        flags=C.create_string_buffer(2*N)
        for g in goal: flags[g]=b'\x01'
        st=(C.c_int*len(tree))(*tree); out=(C.c_int*(2*N))()
        n_=R.astar2(PP[0],PP[1],PP[2],t[0],t[1],v,NX,NY,c,st,len(tree),flags,out)
        if not n_: raise RuntimeError(net)
        path=list(out[:n_])[::-1]; found=path[-1]
        term=pend.pop(goal[found])
        def xy(s): l,i=divmod(s,N); return l,round(X0+(i%NX)*G,3),round(Y0+(i//NX)*G,3)
        P=[xy(s) for s in path]
        # stubs to pad centres
        l,x,y=P[0]; tx,ty=tree[path[0]][0],tree[path[0]][1]
        if tree[path[0]] is not None and (abs(x-tx)>1e-6 or abs(y-ty)>1e-6): newt.append((net,l,tx,ty,x,y))
        l,x,y=P[-1]
        if abs(x-term[0])>1e-6 or abs(y-term[1])>1e-6: newt.append((net,l,x,y,term[0],term[1]))
        a=0
        for k in range(1,len(P)):
            l0,x0,y0=P[k-1]; l1,x1,y1=P[k]
            if l0!=l1:
                if k-1>a: newt.append((net,l0,P[a][1],P[a][2],x0,y0))
                newv.append((net,x1,y1)); a=k
            elif k+1<len(P):
                l2,x2,y2=P[k+1]
                if l2!=l1 or abs((x1-x0)-(x2-x1))>1e-6 or abs((y1-y0)-(y2-y1))>1e-6:
                    newt.append((net,l1,P[a][1],P[a][2],x1,y1)); a=k
            else: newt.append((net,l1,P[a][1],P[a][2],x1,y1))
        # every cell of the path becomes a start point for the next pad
        for s in path: tree.setdefault(s,None)
        for s in cells(term): tree.setdefault(s,term)
        tree={s:(tm2 if tm2 is not None else (xy(s)[1],xy(s)[2])) for s,tm2 in tree.items()}
    tracks.extend(newt); vias.extend(newv)
span=lambda n: (max(p[0] for p in terms[n])-min(p[0] for p in terms[n]))+(max(p[1] for p in terms[n])-min(p[1] for p in terms[n]))
order=sorted([n for n in nets if len(terms[n])>1],key=span)
done={}   # net -> (tracks, vias, footprint maps)
def footprint(net,tr,vi):
    m=[A() for _ in range(5)]
    for k,hw in enumerate((0.125,0.2)):
        for n2,l,x1,y1,x2,y2 in tr: stamp(m[2*k+l],x1,y1,x2,y2,width[net]/2+hw+CLR+0.01,1)
        for n2,x,y in vi:
            for l in range(2): stamp(m[2*k+l],x,y,x,y,VR+hw+CLR+0.01,1)
    for n2,l,x1,y1,x2,y2 in tr: stamp(m[4],x1,y1,x2,y2,width[net]/2+VR+CLR+0.01,1)
    for n2,x,y in vi: stamp(m[4],x,y,x,y,2*VR+CLR+0.01,1)
    return [np.frombuffer(a,dtype=np.int32).astype(bool).copy() for a in m]
def clash(net):
    tr,vi,_=done[net]; own=done[net][2]; k=0 if width[net]/2<0.15 else 1
    other=[cnt[i]-own[i].astype(np.int16) for i in range(5)]
    bad=[]
    for n2,l,x1,y1,x2,y2 in tr:
        L=max(abs(x2-x1),abs(y2-y1)); s=int(L/G)+1
        for q in range(s+1):
            x=x1+(x2-x1)*q/s; y=y1+(y2-y1)*q/s; j=idx(x,y)
            if other[2*k+l][j]>0: bad.append((2*k+l,j))
    for n2,x,y in vi:
        j=idx(x,y)
        if other[4][j]>0: bad.append((4,j))
    return bad
pf=0.6
T0=time.time(); PFG=float(os.environ.get("PFG","1.15")); HI=float(os.environ.get("HI","1.0")); rs=random.Random(int(os.environ.get("SEED","1")))
for it in range(400):
    if time.time()-T0>500: break
    todo_=order if it==0 or it%12==11 else [n for n in order if n in conflicted]
    if it and it%4==3: todo_=rs.sample(todo_,len(todo_))
    for n in todo_:
        if n in done:
            for i in range(5): cnt[i]-=done[n][2][i]
            del done[n]
        tracks.clear(); vias.clear()
        try: route(n,it)
        except RuntimeError: print("hard fail",n); continue
        done[n]=(tracks[:],vias[:],footprint(n,tracks,vias))
        for i in range(5): cnt[i]+=done[n][2][i]
    conflicted={}
    for n in order:
        b_=clash(n) if n in done else [None]
        if b_:
            conflicted[n]=b_
            for q in b_:
                if q: hist[q[0]][q[1]]+=HI
    print("iter",it,"conflicting nets",len(conflicted),sorted(conflicted) if it%10==9 else "",flush=True)
    if not conflicted: break
    pf*=PFG
    if pf>60: pf=60
tracks.clear(); vias.clear()
for n in done: tracks.extend(done[n][0]); vias.extend(done[n][1])
tracks.extend(pre); vias.extend(prev_)
for n,l,x1,y1,x2,y2 in tracks:
    if (x1,y1)==(x2,y2): continue
    s=pcbnew.PCB_TRACK(b); s.SetStart(V(OX+x1,OY+y1)); s.SetEnd(V(OX+x2,OY+y2)); s.SetWidth(mm(width[n])); s.SetLayer(pcbnew.F_Cu if l==0 else pcbnew.B_Cu); s.SetNet(nets[n]); b.Add(s)
for n,x,y in vias:
    s=pcbnew.PCB_VIA(b); s.SetPosition(V(OX+x,OY+y)); s.SetDrill(mm(0.3)); s.SetWidth(mm(0.6)); s.SetNet(nets[n]); b.Add(s)
b.BuildConnectivity()
# drop 0.2 mm stubs with a free end
from collections import Counter
ends=Counter()
segs=[t for t in b.GetTracks()]
for t in segs:
    for p in ([t.GetPosition()] if t.GetClass()=="PCB_VIA" else [t.GetStart(),t.GetEnd()]): ends[(t.GetNetname(),p.x,p.y)]+=1
for f_ in b.GetFootprints():
    for p in f_.Pads(): ends[(p.GetNetname(),p.GetPosition().x,p.GetPosition().y)]+=1
for t in segs:
    if t.GetClass()=="PCB_TRACK" and t.GetLength()<=mm(0.21) and (ends[(t.GetNetname(),t.GetStart().x,t.GetStart().y)]==1 or ends[(t.GetNetname(),t.GetEnd().x,t.GetEnd().y)]==1): b.Remove(t)
pcbnew.SaveBoard("graphcalc/graphcalc.kicad_pcb",b)
b=pcbnew.LoadBoard("graphcalc/graphcalc.kicad_pcb")
pcbnew.WriteDRCReport(b,"drc.txt",pcbnew.EDA_UNITS_MILLIMETRES,True)
