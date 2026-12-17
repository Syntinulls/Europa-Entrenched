# Blender materials, fasteners and assembly details for version 02.
canvas=mat('weave','34302b')
plate=mat('tag','222221')
deckplate=mat('tread','353833')
worn=set()
for material in (ink,steel,alloy,och,rub,canvas,plate,deckplate):
    worn.add(material.name)
    nt=material.node_tree
    p=nt.nodes.get('Principled BSDF')
    def tex(role,row):
        t=nt.nodes.new('ShaderNodeTexImage')
        t.location=(-830,row)
        t.image=b.data.images.load(str(base.parent/'Maps'/(material.name+'-'+role+'.png')))
        if role!='Color':t.image.colorspace_settings.name='Non-Color'
        t.image.pack()
        return t.outputs[0]
    nt.links.new(tex('Color',390),p.inputs['Base Color'])
    split=nt.nodes.new('ShaderNodeSeparateColor')
    split.location=(-425,0)
    nt.links.new(tex('ORM',30),split.inputs[0])
    for i,name in [(1,'Roughness'),(2,'Metallic')]:nt.links.new(split.outputs[i],p.inputs[name])
    norm=nt.nodes.new('ShaderNodeNormalMap')
    norm.location=(-430,-350)
    norm.inputs['Strength'].default_value=.8
    nt.links.new(tex('Normal',-330),norm.inputs['Color'])
    nt.links.new(norm.outputs[0],p.inputs['Normal'])
def worn_uv(o,n):
    data=o.data
    uv=data.uv_layers.active
    if not uv:return
    cube=len(data.vertices)==8
    dims=[max(abs(v.co[k]) for v in data.vertices) for k in range(3)]
    var=(len(col.objects)*.617)%1
    for face in data.polygons:
        if cube:
            axis=max(range(3),key=lambda k:abs(face.normal[k]))
            i,j=[k for k in range(3) if k!=axis]
        for l in face.loop_indices:
            v=data.vertices[data.loops[l].vertex_index].co
            if cube:
                u=.5+.496*v[i]/dims[i]
                w=.5+.496*v[j]/dims[j]
                if var>.5:u=1-u
                if .22<var<.68:w=1-w
            elif len(face.vertices)==4:
                u=uv.data[l].uv.x*min(4,max(1,round(pi*dims[0]/dims[2])))+var
                w=.5+.493*v.z/dims[2]
            else:u,w=.5+.49*v.x/dims[0],.5+.49*v.y/dims[1]
            uv.data[l].uv=(u,w)
def plaque(center,w,h,tangent,up):
    c=Vector(center)
    pts=[c+Vector(tangent)*x*w+Vector(up)*z*h for x,z in [(-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5)]]
    tag=mesh('Service plate',pts,[(0,1,2,3)],plate)
    uv=tag.data.uv_layers.new()
    for i,coord in enumerate([(0,0),(1,0),(1,1),(0,1)]):uv.data[i].uv=coord
def stud(x,y,z,r):
    cyl('Bolt washer',(x,y,z),r,r*.32,ink,'Y',r*.08,16)
    cyl('Hex head',(x,y-r*.21,z),r*.76,r*.48,steel,'Y',r*.05,6)
    cyl('Recess',(x,y-r*.468,z),r*.34,r*.08,rub,'Y',0,6)
def pipe(n,a,c,r,m):
    a=Vector(a);c=Vector(c)
    tube=cyl(n,(a+c)*.5,r,(a-c).length,m,'Z',r*.06,16)
    tube.rotation_euler=(c-a).to_track_quat('Z','Y').to_euler()
    return tube
