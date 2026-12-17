from math import *
from mathutils import Vector,Euler
import bpy as b, random,sys
from pathlib import Path
assert b.app.background
base=Path(__file__).parent
b.ops.wm.read_factory_settings(use_empty=True)
S=b.context.scene
def group(name):
    global C
    C=b.data.collections.new(name)
    S.collection.children.link(C)
def material(name):
    mat=b.data.materials.new(name)
    mat.use_nodes=True
    t=mat.node_tree
    p=t.nodes.get('Principled BSDF')
    def tex(key,y):
        node=t.nodes.new('ShaderNodeTexImage')
        node.location=(-880,y)
        img=b.data.images.load(str(base/(name+'_'+key+'.png')))
        if key!='Color':img.colorspace_settings.name='Non-Color'
        img.pack()
        node.image=img
        return node.outputs[0]
    t.links.new(tex('Color',460),p.inputs['Base Color'])
    sep=t.nodes.new('ShaderNodeSeparateColor')
    sep.location=(-360,30)
    t.links.new(tex('ORM',40),sep.inputs[0])
    for i,k in ((1,'Roughness'),(2,'Metallic')):t.links.new(sep.outputs[i],p.inputs[k])
    norm=t.nodes.new('ShaderNodeNormalMap')
    norm.location=(-360,-265)
    norm.inputs[0].default_value=.75
    t.links.new(tex('Normal',-350),norm.inputs['Color'])
    t.links.new(norm.outputs[0],p.inputs['Normal'])
    if name=='Rift':
        p.inputs['Coat Weight'].default_value=.26
        p.inputs['Coat Roughness'].default_value=.21
        p.inputs['Subsurface Weight'].default_value=.1
        p.inputs['Subsurface Scale'].default_value=.13
        p.inputs['Subsurface Radius'].default_value=(.12,.5,.82)
    return mat
ice,basalt,ore=map(material,['Rift','Basalt','Veinstone'])
def flush(name,mat,scale=3,loc=(0,0,0)):
    d=b.data.meshes.new(name)
    d.from_pydata(V,[],F)
    d.update()
    obj=b.data.objects.new(name,d)
    C.objects.link(obj)
    obj.location=loc
    d.materials.append(mat)
    uv=d.uv_layers.new(name='UV0')
    coords=[]
    for poly in d.polygons:
        a,b1,c=poly.normal
        j,k=(0,1) if abs(c)>=max(abs(a),abs(b1)) else ((0,2) if abs(b1)>abs(a) else (1,2))
        for idx in poly.vertices:
            v=V[idx]
            coords.extend((v[j]/scale,v[k]/scale))
    uv.data.foreach_set('uv',coords)
    print(name,len(V),len(d.loop_triangles))
    V.clear();F.clear()
    return obj
V=[];F=[]
random.seed(945)
U=random.uniform
def grid(xs,ys,fn,down=True):
    line=len(xs)
    for j,y in enumerate(ys):
        for i,x in enumerate(xs):
            k=len(V)
            V.append((x,y,fn(x,y)))
            if i*j==0:continue
            for p in [(k-line-1,k-line,k),(k,k-1,k-line-1)]:F.append(p[::-1] if down else p)
def slab(pos,size,rot,n=7):
    origin=Vector(pos)
    mat=Euler(rot).to_matrix()
    k=len(V)
    points=[(cos(2*pi*i/n+U(-.18,.18))*U(.7,1.2),sin(2*pi*i/n+U(-.16,.16))*U(.78,1.17)) for i in range(n)]
    for j,(z,s) in enumerate([(-.83,.51),(-.61,.94),(.41,1),(.86,.61)]):
        for x,y in points:
            V.append(tuple(origin+mat@Vector((size[0]*(x*s+z*.11),size[1]*y*s,size[2]*(z+U(-.19,.19)-x*.18)))))
        if j:
            for i in range(n):
                a=k+n*(j-1)+i;b1=k+n*(j-1)+(i+1)%n
                F.extend([(a,b1,b1+n),(a,b1+n,a+n)])
    F.extend([tuple(reversed(range(k,k+n))),tuple(range(k+n*3,k+n*4))])
def roof(x,y):
    pad=min(1,max(0,max(abs(x)-1.8,abs(y+1.25)-3.3)*.8))
    return 2.44-pad*(.84+.44*sin(x*.37+y*.38)+.32*cos(y*.97-x*.62)+.12*sin(2.2*x+.86*y)+.07*cos(4.4*x+5.53*y))
anchors=dict(start=(0,-2.58,0),hatch_stand=(0,-.96,0),hatch_below=(0,0,-2.225),water_surface=(0,0,-.925),strobe=(.66,.73,-.795),mineral=(-1.6,54,.12),call=(27,105,-30))
group('Anchors')
for name,v in anchors.items():
    a=b.data.objects.new(name,None); a.location=v;C.objects.link(a)
xs=[-95,-55,-28,-22,-17,-14]+[i*.5 for i in range(-22,23)]+[14,17,22,28,55,95]
for j in range(-1,9):
    tag='IceNear' if j<0 else 'Route_%02d'%j
    group(tag)
    grid(xs,[j*27+i*.5 for i in range(55)],roof)
    flush(tag+'_skin',ice,4.2)
    for i in range(41):
        y=27*j+U(.5,26.5)
        x=random.choice([-1,1])*U(3.9,13)
        az=sin(y*.155)*.68+U(-.39,.39)
        for k in range(4):
            slab((x+k*.29,y+k*.48,roof(x,y)),(U(.49,1.72),U(1,2.8),U(.3,1.56)),(U(-.44,.39),U(-.37,.87),az),6)
    for i in range(18):
        x=U(-2.8,2.8);y=j*27+U(.5,26.5)
        if -6<y<4:continue
        slab((x,y,roof(x,y)),(U(.38,1.28),U(.65,1.88),U(.25,.53)),(.14,U(-.25,.42),.46))
    flush(tag+'_laminae',ice)
# Three landmark outcrops, hand-placed. The west face catches the return beam.
for tag,x,y,z in [('ReturnScarp',3.9,8.1,.29),('Chisel',-4.2,36,-.8),('Find',-2.45,54,.84)]:
    group(tag)
    for k in range(13):
        a=x+U(-.56,.48);d=y+U(-1.4,1.3)
        slab((a,d,z+k*.16),(U(.66,1.1),U(.91,1.49),U(.39,.72)),(.13,.25,.44))
    for k in range(108):
        a=x+U(-.85,.8);d=y+U(-1.74,1.88);s=U(.05,.45)
        slab((a,d,z+U(-.31,.43)),(s*.52,s,s*.64),(.2,U(.11,.84),.46),5)
    flush(tag,ice,1.47)
group('Shelf')
def floor(x,y):return -8.8-.2*sin(x+y)-min(98,max(0,y-11+1.4*sin(.4*x))**2*.62)-max(0,abs(x)-6)*2
grid([-42,-21,-11,-9]+[k*.5 for k in range(-16,17)]+[9,11,21,42],[-35,-20,-8]+[k*.5 for k in range(-12,55)],floor,False)
grid([-105,0,105],[-45,0,160,265],lambda x,y:-98.4,False)
flush('BasaltLip',basalt)
for i in range(245):
    x=U(-9,9); y=U(-1,16)
    s=U(.22,1.26)
    slab((x,y,floor(x,y)),(1.3*s,s,U(.25,.82)*s),(.16,.18,.28))
for i in range(560):
    x=U(-7,7);y=U(5,13);s=U(.025,.28)
    slab((x,y,floor(x,y)+.13),(s,s*.8,s*.66),(.2,U(-1,1),U(0,6)),5)
flush('SpalledBlocks',basalt,1.45)
group('Sample')
slab((-.18,0,.08),(.17,.23,.18),(.12,.41,-.9))
for i in range(44):
    s=U(.012,.076)
    slab((U(-.235,-.06),U(-.15,.12),U(-.024,.125)),(s,s*.72,s*1.36),(.1,U(-1,1),.34),6)
for a,d,z,s in [(0,0,0,.094),(.055,-.105,.016,.052),(-.044,-.14,-.06,.051),(.041,.08,-.024,.048),(-.065,.15,.04,.066)]:
    slab((a,d,z),(s*1.62,s,s*.94),(.06,.41,U(-.42,.27)),6)
sample=flush('Loose_Silicate',ore,.45,anchors['mineral'])
b.ops.object.select_all(action='DESELECT')
sample.select_set(True)
b.ops.export_scene.gltf(filepath=str(base/'Inclusion.glb'),export_format='GLB',use_selection=True)
sample.select_set(False)
for ob in S.objects:
    if ob.name!='Loose_Silicate':ob.select_set(True)
b.ops.export_scene.gltf(filepath=str(base/'Barrens.glb'),export_format='GLB',use_selection=True)
b.ops.wm.save_as_mainfile(filepath=str(base/'Barrens.blend'))
