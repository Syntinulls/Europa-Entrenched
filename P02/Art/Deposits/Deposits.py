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
s.cycles.samples=5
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
cu=[mat('Native',(.98,.31,.077),.46,.35),mat('Cut',(1,.57,.23),.48,.27),mat('Oxide',(.035,.27,.22),.18)]
fe=[mat('Magnetite',(.14,.17,.22),.62,.32),mat('Specular',(.4,.46,.51),.78,.26),mat('Ochre',(.41,.092,.028),.14)]
coal=[mat('Shale',(.028,.036,.058)),mat('Cleat',(.13,.16,.205),.32,.32),mat('Soot',(.005,.006,.011))]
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
            factor=0.25 if name.startswith("Bed") else 1.42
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


def bed(k):
    begin()
    n=44
    profile=[]
    for i in range(n):
        a=tau*(i+r(-.27,.27))/n
        u,v=cos(a),sin(a)
        phase=k*2.1
        w=1+.119*sin(3*a+phase)+.076*cos(5*a-phase)+r(-.055,.055)
        x=1.25*u*w
        y=.78*v*w
        bend=[.18*u*u-.075,.14*u*v*2,.16*u-.09*v][k]
        profile.append((a,x,y,bend+r(-.035,.035)))
    # Cut a continuous block, with broken shelves along the exposed edges.
    for j,(rad,h) in enumerate([(0.81,-.39),(1,-.1),(.995,.09),(.95,.115),(.96,.15),(.88,.28),(.83,.295),(.81,.33),(.67,.405),(.48,.455),(.30,.48),(.21,.465),(.175,.405),(.15,.39)]):
        for i,(a,x,y,bend) in enumerate(profile):
            t=rad*r(.978,1.022)
            if j>=11:
                X,Y=rad*cos(a),rad*sin(a)
            else:
                X,Y=t*x,t*y
                if j==10:
                    X,Y=.29*cos(a),.268*sin(a)
            z=h+bend*min(1,rad*1.32) + (.018*sin(x*8+y*4+k) if j<11 else 0)
            if 8<=j<=11:
                z=h+min(1,rad*1.32)*(bend*.48+.046*sin(4*a+2*k)+.035*cos(3*a-k))+.011*sin(15*Y+5*X)
            if j==12:z=.412+.006*sin(4*a+k)
            if j==13:z=.39
            vs.append(Vector((X,Y,z)))
        if j:
            for i in range(n):
                a=(j-1)*n+i
                q=(j-1)*n+(i+1)%n
                m=host[2] if j in (3,6,12) else host[1] if j==4 or (j==7 and i%12<7) else host[0]
                face([a,q,q+n,a+n],m)
    face(list(reversed(range(n))),host[2])
    face(list(range(13*n,14*n)),host[2])
    for axis,width in enumerate([(2.58,1.63),(2.72,1.71),(2.49,1.65)][k]):
        scale=width/(max(v[axis] for v in vs)-min(v[axis] for v in vs))
        for i,v in enumerate(vs):
            if i<10*n:v[axis]*=scale
    parts.append((0,len(fs),None))

def sample(f,k):
    begin()
    if f=='Copper':
        stone((0,0,-3),(5,3.3,2.2),[cu[2],cu[0]])
        heights=[[4,5,6,5,4],[3,4,4,6,5],[5,6,3,4,5]][k]
        for i,h in enumerate(heights):
            a=(i-2)*.415
            for j in range(6):
                d=h if not j else h*r(.48,.97)
                w=1.33 if not j else r(.55,1)
                y=(j%3-1)*1.55+r(-.35,.35)
                stone(((i-2)*1.26+sin(a)*d,y,-4+cos(a)*d),(w,w,d),
                      [cu[0],cu[1],cu[1],cu[0],cu[2]],(-y*.13,a+r(-.09,.09),.68),5,.09,.75)
    elif f=='Iron':
        for i,w in enumerate([[5,4,3,2.8],[4,5,4,3],[4,3,5,4]][k]):
            x,y=[(-2,1),(2,1),(-3,-2),(3,-2)][i]
            stone((x,y,w-5),(w,w*.87,w),fe,(.24,.51+i*.18,.25+k*.45),4,.1,.56)
        for i in range(65):
            x,y=r(-5,5),r(-4,4)
            w=r(.3,1.24)
            stone((x,y,3-.065*(x*x+y*y)),(w,w,w),[pick(fe[:2]),*fe],(.24,.51,.25),4)
    elif f=='Carbon':
        for i in range(13):
            stone((sin(i*.5+k),cos(i*.33),i*.53-3),(r(5,8),r(3,4.6),r(.43,.68)),
                  [coal[0],coal[1],coal[2]],(.13,[-.18,.23,.02][k],i*[.028,-.06,.09][k]),7,.14,.93)
    else:
        n=6+k
        rim=[(cos(i*tau/n)*r(7,9),sin(i*tau/n)*r(4,6)) for i in range(n)]
        for j,(z,w,c) in enumerate([(-4,.64,1),(-2,1,1),(-1.6,1,0),(1,.95,2),(1.3,.95,0),(4,.64,2)]):
            for x,y in rim:vs.append(Vector((x*w+.17*z,y*w,z+x*.12-y*.13))*.01)
            if j:
                for i in range(n):
                    a=(j-1)*n+i
                    q=(j-1)*n+(i+1)%n
                    face([a,q,q+n,a+n],ice[c if i%4 else 0])
        face(list(reversed(range(n))),ice[1])
        face(list(range(5*n,6*n)),ice[0])
        parts.append((0,len(fs),None))

def fill(f):
    # Work relative to the bottom of the removable ore. Its shoulder overlaps the lip.
    low,high=[Vector([fn(v[i] for v in vs) for i in range(3)]) for fn in (min,max)]
    for v in vs:
        v-=(low+high)*.5
        v.x*=.485/(high.x-low.x)
        v.y*=.39/(high.y-low.y)
        v.z=(v.z/(high.z-low.z)+.5)*dict(Copper=.305,Iron=.265,Carbon=.21)[f]+.024
    # Rebuild the intersection trees following the change of units.
    for i,(a,q,_) in enumerate(parts):
        parts[i]=(a,q,BVHTree.FromPolygons(vs,fs[a:q]))
    p=dict(Copper=cu,Iron=fe,Carbon=coal)[f]
    start=len(fs)
    offset=len(vs)
    n=24
    for j,(rad,h) in enumerate([(.15,0),(.197,.032),(.234,.081),(.222,.11),(.148,.143)]):
        for i in range(n):
            a=i*tau/n
            d=rad*r(.985,1.055)
            vs.append(Vector((d*cos(a),d*sin(a),h+(r(-.012,.012) if j>=3 else 0))))
            if j:
                x=offset+(j-1)*n+i
                y=offset+(j-1)*n+(i+1)%n
                face([x,y,y+n,x+n],pick([p[0],p[0],p[1],p[2]]))
    face(list(reversed(range(offset,offset+n))),p[0])
    face(list(range(offset+4*n,offset+5*n)),p[0])
    parts.insert(0,(start,len(fs),BVHTree.FromPolygons(vs,fs[start:])))

def aim(o,pos,target):
    o.location=Vector(pos)+target
    o.rotation_euler=(target-o.location).to_track_quat('-Z','Y').to_euler()
for i,(pos,power,color) in enumerate([((-.39,-.37,.52),8,(1,.9,.78)),((.2,.32,.18),5,(.56,.84,1)),((.45,-.24,.08),2,(.86,.94,1))]):
    b.ops.object.light_add(type='AREA')
    l=b.context.object
    aim(l,Vector(pos)*6,Vector())
    l.data.energy=power*36
    l.data.size=1.62
    l.data.color=color
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.type='ORTHO'
cam.data.clip_start=.01

import csv
models={}
rows=[]
for family in ['Bed','Copper','Iron','Carbon','Ice']:
    for k,letter in enumerate('ABC'):
        name=family+letter
        random.seed(777+k)
        if family=='Bed': bed(k)
        else: sample(family,k)
        if family not in ('Bed','Ice'):fill(family)
        obj=models[name]=finish(name)
        mesh=obj.data
        if family!='Bed':
            low,high=[Vector([fn(v.co[i] for v in mesh.vertices) for i in range(3)]) for fn in (min,max)]
            for v in mesh.vertices:
                if family=='Ice':v.co=(v.co-(high+low)*.5)*(.24/max(high-low))
                else:v.co.z-=high.z*.5
            if family!='Ice':assert high.z>.20
        bm=bmesh.new()
        bm.from_mesh(mesh)
        assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
        assert bm.calc_volume(signed=True)>0
        bm.free()
        mesh.update()
        b.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        b.context.view_layer.update()
        rows.append([name+'.glb',*map(lambda x:round(x,5),obj.dimensions),round(-min(v.co.z for v in mesh.vertices),6),len(mesh.polygons)])
        b.ops.export_scene.gltf(filepath=str(root/(name+'.glb')),export_format='GLB',use_selection=True,export_animations=False)
with (root/'Dimensions.csv').open('w',newline='') as file:
    csv.writer(file).writerows([['File','X_m','Y_m','Z_m','OriginAboveBase_m','Triangles'],*rows])
for name,obj in models.items():
    large=name.startswith('Bed')
    for o in models.values():o.hide_render=o!=obj
    aim(cam,(.51,-4,3.3 if large else 2.38),Vector((0,0,.08 if large else 0)))
    cam.data.ortho_scale=3.1 if large else (.314 if name.startswith('Ice') else .65)
    s.render.resolution_x=1000
    s.render.resolution_y=760
    s.render.filepath=str(root/(name+'.png'))
    b.ops.render.render(write_still=True)
for i,(name,o) in enumerate(models.items()):
    o.hide_render=False
    o.location=((i%3-1)*3.2,0 if i<3 else -1.35-.37*(i//3),0)
aim(cam,(0,-6,8),Vector((0,-1,0)))
cam.data.ortho_scale=10
b.ops.wm.save_as_mainfile(filepath=str(root/'Deposits.blend'))
