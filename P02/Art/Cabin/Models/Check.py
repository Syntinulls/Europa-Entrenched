"""Report close parallel planes on art parts. Millimetres, Blender world."""
import bpy as b,sys
from pathlib import Path
p=Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(p/('../Pod/Pod.blend' if 'pod' in sys.argv else 'Bays.blend')))
faces=[]
for o in b.context.scene.objects:
 if o.type!='MESH':continue
 if 'pod' in sys.argv and not o.name.startswith(('Louver','Catch','Access door','Filter cradle','Countdown','Captive','Pipe ferrule','Return line','Conduit','Cassette guide','Contact','Filter well','Filter_Socket')):continue
 if o.name.startswith(('Access door','Catch','Louver')): print('LOC',o.name,list(o.location))
 for f in o.data.polygons:
    pts=[o.matrix_world@o.data.vertices[v].co*1000 for v in f.vertices]
    lo,hi=[[round(fn(x),3) for x in zip(*pts)] for fn in (min,max)]
    for k in range(3):
        if hi[k]-lo[k]>.01:continue
        ij=[j for j in range(3) if j!=k]
        direction=(o.matrix_world.to_3x3()@f.normal)[k]>0
        for name,i,l,h,d in faces:
            if d==direction and i==k and abs(lo[k]-l[k])<1.999 and min(min(h[j],hi[j])-max(l[j],lo[j]) for j in ij)>2:
                print('NEAR',name,o.name,k,l[k],lo[k],direction)
        faces.append((o.name,k,lo,hi,direction))
