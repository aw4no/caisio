set -e
P=graphcalc/graphcalc.kicad_pcb
timeout 560 /usr/bin/python3 -u pcb.py > route.log 2>&1 || { tail -3 route.log; exit 1; }
grep -E "^\*\* Found" drc.txt; grep -E "^\[" drc.txt | sed 's/\]:.*/]/' | sort | uniq -c
python3 sch.py; kicad-cli sch export netlist -o net.net graphcalc/graphcalc.kicad_sch >/dev/null; python3 chk.py
rm -f gerber/* out/*.zip
kicad-cli pcb export gerbers -l F.Cu,B.Cu,F.Mask,B.Mask,F.SilkS,B.SilkS,Edge.Cuts -o gerber/ $P >/dev/null; kicad-cli pcb export drill -o gerber/ $P >/dev/null
(cd gerber && zip -q ../out/graphcalc-67x100-gerbers.zip *); zip -qr out/graphcalc-67x100-kicad.zip graphcalc
kicad-cli sch export pdf -o out/graphcalc-67x100-schematic.pdf graphcalc/graphcalc.kicad_sch >/dev/null
kicad-cli pcb export pdf -l F.Cu,F.Mask,F.SilkS,Edge.Cuts,Cmts.User -o a.pdf $P >/dev/null; kicad-cli pcb export pdf --mirror -l B.Cu,Edge.Cuts -o bk.pdf $P >/dev/null; pdfunite a.pdf bk.pdf out/paper-test-67x100.pdf
kicad-cli pcb export svg -l F.Cu,Cmts.User,Edge.Cuts --page-size-mode 2 --exclude-drawing-sheet -o front.svg $P >/dev/null
kicad-cli pcb export svg -l B.Cu,B.SilkS,Edge.Cuts --page-size-mode 2 --exclude-drawing-sheet -o back.svg $P >/dev/null
rsvg-convert -h 1200 -b white front.svg -o front.png; rsvg-convert -h 1200 -b white back.svg -o back.png
python3 -c "
from PIL import Image
a,b=Image.open('front.png'),Image.open('back.png'); c=Image.new('RGB',(a.width+b.width+40,1200),'white'); c.paste(a,(0,0)); c.paste(b,(a.width+40,0)); c.save('out/preview-67x100.png')"
/usr/bin/python3 -I - <<'PY'
import pcbnew
from PIL import Image,ImageDraw
b=pcbnew.LoadBoard('graphcalc/graphcalc.kicad_pcb')
im=Image.open('out/preview-67x100.png').convert('RGB'); d=ImageDraw.Draw(im); n=0
W=Image.open('front.png').width; s=W/67.1
for f in b.GetFootprints():
    for q in f.Pads():
        if q.GetAttribute()==pcbnew.PAD_ATTRIB_NPTH and q.GetDrillSize().x>pcbnew.FromMM(3):
            x=(pcbnew.ToMM(q.GetPosition().x)-100+33.5)*s; y=pcbnew.ToMM(q.GetPosition().y-pcbnew.FromMM(40))*s; r=2.15*s; n+=1
            for o in (0,W+40): d.ellipse([x+o-r,y-r,x+o+r,y+r],outline=(0,0,0),width=4)
im.save('out/preview-67x100.png'); print('round holes',n)
PY
