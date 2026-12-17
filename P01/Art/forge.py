"""Run using Blender in background. Units are metres, forward +Y."""
import bpy, bmesh, random, struct, math, wave
import numpy as np
from mathutils import Vector, Euler
from mathutils import noise
from math import sin,cos,pi
from pathlib import Path
root=Path(__file__).resolve().parents[1]
dest=root/'Unreal'/'Content'/'Dive'
dest.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(87)
R=random.uniform
mats=[]
# sRGB, emission, metalness, roughness
palette=[('ink','122032',0,.63,.4),('titanium','556976',0,.74,.37),
 ('ceramic','c6c6ae',0,.3,.42),('rescue','ed541c',0,.35,.4),
 ('rubber','080f18',0,0,.65),('amber','ff6822',5,0,.32),('strip','bcf6ff',4,0,.2),
 ('ice','44728d',0,.08,.49),('frost','91c6cc',0,.03,.35),('basalt','1f3852',0,.1,.69),
 ('polyp','098b92',0,.13,.32),('lure','19ffda',3,0,.3),('bell','7a6aff',2,0,.3),
 ('wing','24485f',0,.13,.35),('vein','52bcff',2,0,.3),('snow','a4d2df',.32,0,.8)]
for name,h,e,metal,rough in palette:
    c=tuple((b/255)**2.2 for b in bytes.fromhex(h))+(1,)
    m=bpy.data.materials.new(name)
    m.diffuse_color=c
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    for prop,v in [('Base Color',c),('Roughness',rough),('Metallic',metal),('Emission Color',c),('Emission Strength',e)]:
        bs.inputs[prop].default_value=v
    mats.append(m)
(dest/'palette.txt').write_text('\n'.join(f'{n} {h} {e} {m} {r}' for n,h,e,m,r in palette))
bm=bmesh.new()
def finish(name):
    global bm
    mesh=bpy.data.meshes.new(name)
    for m in mats: mesh.materials.append(m)
    bm.normal_update()
    bm.to_mesh(mesh)
    bm.free()
    bm=bmesh.new()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    mesh.calc_loop_triangles()
    with open(dest/(name+'.sea'),'wb') as out:
        # Flat triangle list, shared by both runtimes. Positions then normal per corner.
        bymat={}
        for t in mesh.loop_triangles: bymat.setdefault(t.material_index,[]).append(t)
        for mat,ts in bymat.items():
            out.write(struct.pack('<II',mat,len(ts)))
            for t in ts:
                for v in t.vertices:
                    pt=mesh.vertices[v]
                    out.write(struct.pack('<6f',*pt.co,*(pt.normal if t.use_smooth else t.normal)))
def shape(p,s,mat,rot=(0,0,0),level=0,rock=False,bevel=0):
    if level: vs=bmesh.ops.create_icosphere(bm,subdivisions=level,radius=1)['verts']
    else: vs=bmesh.ops.create_cube(bm,size=2)['verts']
    matrix=Euler(rot).to_matrix()
    for v in vs:
        a=v.co
        if rock:
            a=Vector([math.copysign(abs(k)**.61,k) for k in a])
            a*=1+noise.fractal(a*2+Vector(p),.8,2,4)*.17
        v.co=matrix@Vector([k*l for k,l in zip(a,s)])+Vector(p)
    faces={f for v in vs for f in v.link_faces}
    if bevel:
        for f in faces: f.material_index=mat
        edges={e for v in vs for e in v.link_edges}
        faces.update(bmesh.ops.bevel(bm,geom=list(edges),offset=bevel,segments=2,affect='EDGES')['faces'])
    for f in faces:
        if not f.is_valid: continue
        f.material_index=mat
        f.smooth=bool(level and not rock)
def strut(a,b,r,m):
    a,b=Vector(a),Vector(b)
    shape((a+b)/2,(r,r,(b-a).length/2),m,(b-a).to_track_quat('Z','Y').to_euler())
def ring(y,r,w,d,m,n=24):
    for i in range(n):
        t=i*2*pi/n
        shape((r*sin(t),y,r*cos(t)),(r*math.tan(pi/n)+.006,d,w),m,(0,t,0))
# Pressure vessel, composite ribs, floor gratings, cable harness and consoles.
for j in range(5):
    y=-2.4+j*1.2
    for i in range(16):
        a=i*pi/8
        shape((2.12*sin(a),y,2.12*cos(a)),(.417,.587,.12),2 if i%4 else 0,(0,a,0),bevel=.026)
        if i in (2,14,5,11):
            shape((1.98*sin(a),y,1.98*cos(a)),(.10,.46,.034),0,(0,a,0))
            shape((1.94*sin(a),y,1.94*cos(a)),(.037,.41,.01),6 if i in (2,14) else 5,(0,a,0))
    ring(y-.59,1.98,.095,.054,1,16)
    ring(y-.59,2.28,.08,.09,0,16)
for y in [-3,3]:
    for r,m in [(2.22,3),(2.05,1),(1.87,0),(1.69,2),(1.51,3),(1.33,4),(1.15,1)]:
        ring(y,r,.098,.24,m)
    ring(y,1.06,.02,.12,5)
    for i in range(24):
        a=i*pi/12
        shape((1.62*sin(a),y+math.copysign(.25,y),1.62*cos(a)),(.038,.024,.038),0,(0,a,0))
shape((0,-3.18,0),(1.2,.08,1.2),1)
for i in range(40):
    shape((0,-2.95+i*.15,-1.17),(1.55,.068,.095),0 if i%3 else 1)
for side in [-1,1]:
    for r in [1.15,1.29,1.43]:
        shape((side*r,0,1.13),(.055,2.9,.056),3 if r==1.29 else 1)
    shape((side*.85,0,-1.06),(.029,3,.017),3)
    for j in range(3):
        y=-1.9+1.55*j
        shape((side*1.54,y,-.39),(.36,.72,.61),2,bevel=.08)
        shape((side*1.15,y,-.28),(.055,.66,.41),0,bevel=.03)
        for i in range(7):
            shape((side*1.086,y+.3,-.59+i*.08),(.015,.19,.018),1)
        for i in range(9):
            shape((side*1.084,y-.32,-.54+i*.063),(.013,R(.04,.22),.009),5 if i==7 else 11)
    shape((side*2.12,0,0),(.21,2.97,.33),3,bevel=.08)
    for y in [-2.5,0,2.5]:
        shape((side*2.34,y,0),(.05,.27,.11),5)
    for y in [-1.9,1.9]:
        strut((side*1.2,y,-1.4),(side*2,y,-3.3),.12,1)
        shape((side*2,y,-3.3),(.47,.41,.11),3)
for i in range(3):
    shape((0,3.27,1.6+i*.15),(.48,.03,.034),6)
finish('pod')
# Overlapping glacial plates. A canyon separates the shelf from a bright reef.
for j in range(6):
    y=j*27
    if j==0:
        shape((0,0,-8),(16,14,5),7,(.01,0,.03),4,True)
    for side in [-1,1]:
        for k in range(12):
            x=side*R(10,26)+sin(j*2)*2
            z=R(-14,4)
            shape((x,y+R(-14,14),z),(R(2,6),R(3,9),R(4,16)),random.choice([7,7,8,9]),(R(-.3,.3),R(-.3,.3),R(-.3,.3)),3,True)
        for k in range(45):
            shape((side*R(8,14),y+R(-14,14),R(3,12)),(R(.1,1),R(.4,2),R(1,5)),8,(.23,side*.38,.2),2,True)
    for k in range(6):
        shape((R(-12,12),y+R(-14,14),R(13,18)),(9,9,R(2,6)),7,(.14,.23,.31),3,True)
    for k in range(7):
        x=(-1)**k*R(4,7)
        yy=y+R(-12,12)
        z=R(-8,-3)
        shape((x,yy,z-4),(3,3,4.4),9,(0,.13,.3),3,True)
        for i in range(12):
            a=Vector((x+R(-1,1),yy+R(-1,1),z-.45))
            b=a+Vector((R(-.32,.32),R(-.32,.32),R(.65,2)))
            strut(a,b,.025,10)
            shape(b,(.12,.12,.24),10,level=2)
            shape(b+Vector((0,0,.17)),(.095,.095,.11),11 if j%2==0 else 12,level=2)
    finish('reach'+str(j))
# A blind swimmer with articulated, swept fins
for i in range(16):
    w=1-i/17
    shape((0,.65-i*.17,0),(.4*w,.48*w,.25*w),13,level=2)
    for s in [-1,1]:
        shape((s*.36*w,.65-i*.17,.09*w),(.044*w,.05*w,.04*w),14,level=2)
finish('ray')
for s in [-1,1]:
    for i in range(13):
        w=1-i/14
        shape((s*(.23+i*.12),.34-i*.086,0),(.16,.61*w,.085*w),13,(0,0,s*.32),2)
        shape((s*(.23+i*.12),.34-i*.086-.54*w,.028),(.047,.07,.035),11,level=2)
    finish('left' if s<0 else 'right')
for i in range(1300):
    r=R(.002,.014)
    shape((R(-10,10),R(-10,10),R(-10,10)),(r,r,r),15,level=1)
finish('snow')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art'/'Europa.blend'),compress=True)
# Original sound design at 32 kHz mono, seamless periodic ambience.
rng=np.random.default_rng(98)
for name,duration in [('water',18),('call',7),('hull',4),('cabin',12)]:
    t=np.arange(duration*32000)/32000
    p=2*pi*t
    v=lambda f:np.sin(p*f)
    a=np.zeros_like(t)
    for i in range(96):
        a+=v(round(R(40,380)*duration)/duration)*.006
    if name=='call':
        q=p*69+138*np.sin(p/10)+1.5*np.sin(p*2)
        a=(a+.35*np.sin(q)+.19*np.sin(2.02*q)+.1*np.sin(3.04*q))*np.sin(pi*t/duration)**2
    elif name=='hull':
        a=(a+.35*v(44)+.11*v(109)+.08*v(167))*np.exp(-t*1.4)*np.minimum(t*15,1)
    elif name=='cabin':
        a=a*.55+.1*v(55)+.05*v(112)+.03*v(640)*np.maximum(0,v(.5))**32
    else:
        a=a*(1+.4*v(.5))+.075*v(47)+.05*v(47+1/18)
    with wave.open(str(dest/(name+'.wav')),'wb') as f:
        f.setparams((1,2,32000,0,'NONE',''))
        f.writeframes((a*30000).astype('<i2').tobytes())
