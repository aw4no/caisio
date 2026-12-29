import re, uuid, subprocess
from design import *
U=lambda: str(uuid.uuid4())
def block(txt,name):
    i=txt.index(f'(symbol "{name}" '); d=0
    for j in range(i,len(txt)):
        if txt[j]=='(': d+=1
        elif txt[j]==')':
            d-=1
            if d==0: return txt[i:j+1]
libs={}
for p in parts.values():
    lib,name=p[3].split(":")
    if p[3] not in libs:
        s=block(open(f"/usr/share/kicad/symbols/{lib}.kicad_sym").read(),name)
        assert "(extends" not in s
        libs[p[3]]=s.replace(f'(symbol "{name}" ',f'(symbol "{p[3]}" ',1)
def pins(s):
    return {m[3]:(float(m[0]),float(m[1]),int(m[2])) for m in re.findall(r'\(pin \w+ \w+ \(at ([-\d.]+) ([-\d.]+) (\d+)\).*?\(number "([^"]+)"',s,re.S)}
root=U(); out=[]
def place(ref,X,Y):
    val,lib,fp,sym,nets=parts[ref][:5]
    P=pins(libs[sym])
    full=f"{lib}:{fp}" if lib else f"graphcalc:{fp}"
    pu=" ".join(f'(pin "{n}" (uuid {U()}))' for n in P)
    out.append(f'''(symbol (lib_id "{sym}") (at {X} {Y} 0) (unit 1) (in_bom yes) (on_board yes) (uuid {U()})
 (property "Reference" "{ref}" (at {X} {Y-(22.86 if "01x20" in sym else 5.08)} 0))
 (property "Value" "{val}" (at {X} {Y+(22.86 if "01x20" in sym else 5.08)} 0))
 (property "Footprint" "{full}" (at {X} {Y} 0) (effects (font (size 1.27 1.27)) hide))
 {pu} (instances (project "graphcalc" (path "/{root}" (reference "{ref}") (unit 1)))))''')
    for n,(px,py,a) in P.items():
        x,y=round(X+px,3),round(Y-py,3); la=(a+180)%360
        if n in nets:
            j="right" if la in (180,270) else "left"
            out.append(f'(global_label "{nets[n]}" (shape passive) (at {x} {y} {la}) (effects (font (size 1.27 1.27)) (justify {j})) (uuid {U()}))')
        else: out.append(f'(no_connect (at {x} {y}) (uuid {U()}))')
g=2.54
for k in range(1,49):
    r,c=divmod(k-1,7); X=g*16+c*g*22; Y=g*12+r*g*10
    place(f"SW{k}",X,Y); place(f"D{k}",X+g*9,Y)
others=[r for r in parts if not re.match(r"(SW|D)\d",r)]
for i,ref in enumerate(["U2","J3","J4","J5","U1","J7","S1","S2"]):
    place(ref,g*24+i*g*26,g*110)
for i,ref in enumerate(["C1","C2","C3","C4","R1","R2","R3","R4","R5"]):
    place(ref,g*16+i*g*16,g*134)
open("graphcalc/graphcalc.kicad_sch","w").write(f'''(kicad_sch (version 20230121) (generator eeschema) (uuid {root}) (paper "A2")
(title_block (title "Graphing calculator - ESP32-S3-WROOM-1, 48 keys") (rev "E"))
(lib_symbols {" ".join(libs.values())})
{chr(10).join(out)}
(sheet_instances (path "/" (page "1"))))''')
