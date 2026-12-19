"""Blender 5.2.5 background. Model in cm, export in metres."""
import bpy as b, bmesh, math, random
from mathutils import Euler, Vector
from pathlib import Path
from math import sin,cos,tau
root=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.world=b.data.worlds.new("Blue water")
s.world.color=(.23,.32,.44)
s.render.engine='CYCLES'
s.cycles.samples=8
s.cycles.use_denoising=True
s.render.film_transparent=True
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.render.use_persistent_data=True
b.context.preferences.filepaths.save_version=0
r=random.uniform
pick=random.choice
import numpy as np
from mathutils.bvhtree import BVHTree
rng=np.random.default_rng(901)
atlas=b.data.images.new("MineralGrain",1024,1024,alpha=False)
pixels=np.ones((1024,1024,4),dtype=np.float32)
tiles={}
def mat(name,c,metal=0,rough=.48):
    m=b.data.materials.new(name)
    m.use_nodes=True
    m.diffuse_color=(*c,1)
    p=m.node_tree.nodes.get('Principled BSDF').inputs
    p['Base Color'].default_value=m.diffuse_color
    p['Metallic'].default_value=metal
    p['Roughness'].default_value=rough
    i=len(tiles)
    x,y=i%4,i//4
    tiles[m]=(x,y)
    noise=np.zeros((256,256))
    for freq in (6,16,32,64,128,256):
        vals=rng.normal(size=(freq,freq))
        uv=np.arange(256)*freq/256
        rows=[np.interp(uv,np.arange(freq),line) for line in vals]
        noise+=np.array([np.interp(uv,np.arange(freq),line) for line in np.transpose(rows)]).T
    tone=np.clip(.88+.11*noise,.18,1.6)
    tone[abs(noise+1.4)<.17]*=.47
    pixels[y*256:y*256+256,x*256:x*256+256,:3]=(tone[:,:,None]*np.array(c))**.49
    tex=m.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image=atlas
    m.node_tree.links.new(tex.outputs[0],p['Base Color'])
    return m

ice=[mat('Frost',(.53,.78,.84)),mat('BlueIce',(.16,.35,.44),0,.26),mat('Rime',(.28,.54,.61))]
deep=mat('Pocket',(.027,.078,.11))
cu=[mat('Native',(.77,.225,.064),.65,.35),mat('Cut',(.99,.47,.18),.68,.27),mat('Oxide',(.035,.27,.22),.18)]
fe=[mat('Magnetite',(.14,.17,.22),.62,.32),mat('Specular',(.4,.46,.51),.78,.26),mat('Ochre',(.41,.092,.028),.14)]
coal=[mat('Shale',(.018,.021,.033)),mat('Cleat',(.065,.068,.095),.32,.32),mat('Soot',(.005,.006,.011))]
host=[mat('Gneiss',(.095,.084,.074)),mat('Mica',(.24,.219,.175),.18),mat('Dike',(.043,.049,.055))]
atlas.pixels.foreach_set(pixels.ravel())
atlas.pack()
def begin():
    global vs,fs,ms,slots
    vs,fs,ms,slots=[],[],[],[]
    parts.clear()
parts=[]
def face(ids,m):
    fs.append(ids)
    if m not in slots:slots.append(m)
    ms.append(slots.index(m))
def stone(pos,size,palette,angles=(0,0,0),n=7,j=.15,cut=.72):
    rot=Euler(angles).to_matrix()
    offset=len(vs)
    start=len(fs)
    ring=[(i*tau/n+r(-.17,.17)/n,r(1-j,1+j)) for i in range(n)]
    shear=r(-j,j)
    for k,(h,w) in enumerate([(-1,cut),(-.56,1),(.59,.96),(1,cut)]):
        for a,u in ring:
            q=w*u*r(1-j*.3,1+j*.3)
            v=Vector(((q*cos(a)+h*shear)*size[0],q*sin(a)*size[1],(h+r(-j,j))*size[2]))
            vs.append((rot@v+Vector(pos))*.01)
        if k:
            for i in range(n):
                x=offset+(k-1)*n+i
                y=offset+(k-1)*n+(i+1)%n
                face([x,y,y+n,x+n],pick(palette) if k==3 or r(0,1)<.21 else palette[0])
    face(list(reversed(range(offset,offset+n))),palette[0])
    face(list(range(offset+3*n,offset+4*n)),palette[0])
    parts.append((start,len(fs),BVHTree.FromPolygons(vs[offset:],[[i-offset for i in f] for f in fs[start:]])))

def finish(name):
    mesh=b.data.meshes.new(name)
    # Keep only crystals intersecting the main body, directly or via neighbours.
    linked=[parts[0]]
    rest=parts[1:]
    for a in linked:
        for d in rest[:]:
            if a[2].overlap(d[2]):
                linked.append(d)
                rest.remove(d)
    ids=[i for start,end,_ in linked for i in range(start,end)]
    mesh.from_pydata(vs,[],[fs[i] for i in ids])
    for m in slots:mesh.materials.append(m)
    mesh.update()
    uv=mesh.uv_layers.new()
    for f,i in zip(mesh.polygons,ids):
        f.material_index=ms[i]
        x,y=tiles[slots[ms[i]]]
        a,bx=sorted(range(3),key=lambda k:abs(f.normal[k]))[:2]
        for l in f.loop_indices:
            v=vs[mesh.loops[l].vertex_index]
            factor=1.16 if name.endswith('Depleted') else 5.25
            assert max(abs(v[a]),abs(v[bx]))*factor<.49
            uv.data[l].uv=((x+.5+factor*v[a])/4,(y+.5+factor*v[bx])/4)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    o=b.data.objects.new(name,mesh)
    s.collection.objects.link(o)
    return o

def pocket(p):
    begin()
    stone((0,0,-.8),(17,12,2.7),host[:2],n=19,j=.10)
    stone((0,0,1),(8,5.3,1.24),[deep,ice[1]],n=16)
    for i in range(44):
        a=i*2.4
        t=r(.6,1)
        stone((13*cos(a)*t,9*sin(a)*t,r(.4,1.55)),(r(1,4),r(.7,2.4),r(.65,2.2)),
            [pick(host),*host],(r(-.4,.4),r(-.4,.4),a+.35),6,.24)
    for i in range(90):
        a=r(0,tau)
        t=r(.5,1)
        d=r(.13,.74)
        stone((12*cos(a)*t,8*sin(a)*t,2.1),(d*1.7,d,d),ice if i%4 else p,(0,r(-1,1),a),5)
    state=random.getstate()
    stone((0,0,-2.4),(32,21,3.7),host,n=13,j=.11)
    for i in range(30):
        a=i*2.4
        t=r(.68,1.03)
        stone((25*t*cos(a),17*t*sin(a),r(-.6,1.1)),(r(6,13),r(3,6),r(2,5)),
              [pick(host),*host],(r(-.16,.16),r(-.14,.14),.24+r(-.15,.15)),7,.19)
    random.setstate(state)

def ore(name,p):
    begin()
    if name=='Copper':
        stone((0,0,-3),(4.8,2.9,2),[cu[2],cu[0]])
        for x,y,h,a in [(-3,0,4,-.89),(-1,1,5,-.36),(1,.7,5.9,.21),(3,.2,4,.86),(-1,-1.6,3,-.62),(1,-1.3,3.5,.47)]:
            for i in range(5):
                d=h*r(.56,1) if i else h
                w=r(.34,.85) if i else 1.24
                stone((x+sin(a)*d+r(-.7,.7),y+r(-.65,.65),-4+cos(a)*d),(w,w,d),
                      [cu[0],cu[1],cu[0],cu[2]],(r(-.24,.24),a+r(-.1,.1),.7),5,.09,.78)
    elif name=='Iron':
        for x,y,z,w in [(-1,0,0,5.6),(3,1,-1,4.6),(-4,0,-2,3.7),(.7,-3,-2,3),(3,-1,2,2.8)]:
            stone((x,y,z),(w,w*.87,w),[fe[0],fe[1],fe[2]],(.24,.51,.25),4,.11,.56)
        for i in range(48):
            u=r(-5,5)
            v=r(-3,3)
            w=r(.21,1.05)
            stone((u,v,4.5-.068*(u*u+v*v)),(w,w,w),[pick(fe),fe[1]],(.24,.51,.25),4)
    else:
        for i in range(12):
            stone((r(-1,1),r(-.8,.8),i*.53-3),(r(6,8),r(3,4),r(.34,.68)),
                [pick(coal),*coal],(.1,-.18,r(-.24,.24)),7,.16,.91)
    for i in range(80):
        a=i*2.4
        w=r(.08,.56)
        stone((4.2*cos(a),2.6*sin(a),r(-3.7,-1)),(w,w,w*1.7),[pick(p)],(0,a,a),5)
    lo,hi=[Vector([fn(v[i] for v in vs) for i in range(3)]) for fn in (min,max)]
    for v in vs:
        v-=(lo+hi)/2
        v*=.163/max(hi-lo)

def aim(o,pos,target):
    o.location=Vector(pos)+target
    o.rotation_euler=(target-o.location).to_track_quat('-Z','Y').to_euler()
for i,(pos,power,color) in enumerate([((-.39,-.37,.52),8,(1,.9,.78)),((.2,.32,.18),5,(.56,.84,1)),((.45,-.24,.08),2,(.86,.94,1))]):
    b.ops.object.light_add(type='AREA')
    l=b.context.object
    aim(l,pos,Vector())
    l.data.energy=power
    l.data.size=.27
    l.data.color=color
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.type='ORTHO'
cam.data.clip_start=.01
for idx,(name,p) in enumerate(zip(['Copper','Iron','Carbon'],[cu,fe,coal])):
    random.seed(443+idx)
    pocket(p)
    bed=finish(name+'Depleted')
    ore(name,p)
    piece=finish(name+'Loose')
    lift=.016-min(v.z for v in vs)
    for state,objs in [('Source',[bed,piece]),('Depleted',[bed]),('Loose',[piece])]:
        key=name+state
        loose=state=='Loose'
        piece.location.z=0 if loose else lift
        b.ops.object.select_all(action='DESELECT')
        for o in s.objects:
            if o.type=='MESH':
                o.hide_render=o not in objs
                o.select_set(o in objs)
        b.context.view_layer.update()
        b.ops.export_scene.gltf(filepath=str(root/(key+'.glb')),export_format='GLB',use_selection=True,export_animations=False)
        aim(cam,(.29,-1,.51 if loose else .79),Vector((0,0,0 if loose else .03)))
        cam.data.ortho_scale=.218 if loose else .89
        s.render.resolution_x=840
        s.render.resolution_y=700
        s.render.filepath=str(root/(key+'.png'))
        b.ops.render.render(write_still=True)
    piece.location.z=lift
    for o in (bed,piece):o.location.x=(idx-1)*.89
for o in s.objects:o.hide_render=False
cam.data.ortho_scale=2.75
aim(cam,(0,-1,.79),Vector((0,0,.04)))
b.ops.wm.save_as_mainfile(filepath=str(root/'Geology.blend'))
