"""Preserve the supplied Ship sublevel's component transforms, mirror scales and lowest LOD."""
import json,gzip
from make_art import Mesh, add, mul, cross, ROOT, R
items,geometry=json.loads(gzip.decompress((ROOT/'Art/ShipLayout.json.gz').read_bytes()))
tris=[]
def transformed(v,q,s,t):
    v=tuple(c*scale for c,scale in zip(v,s))
    two=mul(cross(q[:3],v),2)
    return add(t,add(v,add(mul(two,q[3]),cross(q[:3],two))))
for name,translation,rotation,scale in items:
    for verts,indices in geometry[name]:
        pts=[transformed(p,rotation,scale,translation) for p in verts]
        for k in range(0,len(indices),3):
            tris.append((name,[pts[j] for j in indices[k:k+3]]))
allp=[p for name,tri in tris for p in tri]
mins=list(map(min,zip(*allp)));maxs=list(map(max,zip(*allp)))
cx,cy=[(a+b)/2 for a,b in zip(mins,maxs)][:2];scale=1980/max(maxs[i]-mins[i] for i in (0,1))
m=Mesh()
for name,tri in tris:
    c='57767a' if 'Rope' in name else '72837c' if 'Mast' in name else '7b8072' if 'Floor' in name else '506d72'
    m.face(*[((y-cy)*scale,(x-cx)*scale,(z-mins[2])*scale) for x,y,z in tri],c)
m.glb('Wreck')
print('Components',len(items),'source meshes',len(geometry),'source bounds',mins,maxs)


