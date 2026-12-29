import re
from design import *
t=open('net.net').read(); t=t[t.index('(nets'):]
got={}
for blk in t.split('(net (code')[1:]:
    name=re.search(r'\(name "([^"]*)"',blk)[1].lstrip('/')
    nodes=frozenset(re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"',blk))
    if len(nodes)>1 or not name.startswith('unconnected'): got[name]=nodes
want={}
for ref,p in parts.items():
    for pad,n in p[4].items(): want.setdefault(n,set()).add((ref,pad))
bad=[n for n in want if got.get(n)!=frozenset(want[n])]
print("nets",len(want),"mismatched",bad)
