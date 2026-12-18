"""Blender studio plates. Curved deck of transparent textures over a fixed water card."""
import bpy as b
from pathlib import Path
p=Path(__file__).resolve().parent/'Instruments'
carry=p.parents[2]/'Carryover'
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=1
s.cycles.use_denoising=False
s.cycles.filter_width=.25
s.view_settings.view_transform='Standard'
s.render.resolution_x=1280
s.render.resolution_y=720
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
b.ops.object.camera_add(location=(0,0,1800))
s.camera=b.context.object
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=1280
s.camera.data.clip_end=3000
# One opaque plane with aligned UV sets. The central opening and camera stay fixed.
N=100
mesh=b.data.meshes.new('Visor optical study')
mesh.from_pydata([(1280*(i/N-.5),720*(.5-j/N),0) for j in range(N+1) for i in range(N+1)],[],[(k,k+N+1,k+N+2,k+1) for j in range(N) for i in range(N) for k in [j*(N+1)+i]])
s.collection.objects.link(b.data.objects.new('Glass projection',mesh))
mat=b.data.materials.new('Viewing lab')
mat.use_nodes=True
mesh.materials.append(mat)
nt=mat.node_tree
nt.nodes.clear()
def node(n):return nt.nodes.new('ShaderNode'+n)
def connect(a,d):nt.links.new(a,d)
layers=[]
def layer(file,x=0,y=0,w=1280,h=720,bend=True):
 global color
 uv=mesh.uv_layers.new(name=file.stem)
 layers.append((uv.name,x,y,w,h,bend))
 source=node('UVMap')
 source.uv_map=uv.name
 tex=node('TexImage')
 tex.image=b.data.images.load(str(file))
 tex.extension='CLIP'
 connect(source.outputs[0],tex.inputs[0])
 if len(layers)==1:color=tex.outputs[0]
 else:
    m=node('MixRGB')
    connect(tex.outputs[1],m.inputs[0])
    connect(color,m.inputs[1])
    connect(tex.outputs[0],m.inputs[2])
    color=m.outputs[0]
 return tex
layer(p/'Water.png',bend=False)
layer(carry/'P01-Final/Glass/Scuffs.png')
frost=layer(carry/'Instruments/PNG/Frost-Rime.png')
layer(p/'Trace.png',480,5,320,48)
tile=layer(p/'Visor-Critical.png',24,530,312,190)
layer(carry/'P01-Final/Glass/Seal.png',bend=False)
emit=node('Emission')
connect(color,emit.inputs[0])
connect(emit.outputs[0],node('OutputMaterial').inputs[0])
for name,k in [('Flat',0),('Curved',1),('Cruise',1)]:
 for key,x,y,w,h,bend in layers:
    data=mesh.uv_layers[key].data
    for l in mesh.loops:
        a,r,_=mesh.vertices[l.vertex_index].co
        nx,ny=a/640,r/360
        u=a*(1+.041*ny**2*k*bend)
        v=r*(1+.084*nx**2*k*bend)
        data[l.index].uv=((640+u-x)/w,1-(360-v-y)/h)
 if name=='Cruise':
    tile.image=b.data.images.load(str(p/'Visor-Cooling.png'))
    frost.image=b.data.images.new('Clear pane',width=4,height=4,alpha=True)
    frost.image.generated_color=(0,0,0,0)
 mesh.update()
 s.render.filepath=str(p/(name+'.png'))
 b.ops.render.render(write_still=True)
