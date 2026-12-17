# Eye-space wearable test. Pose at frame 6 is the raised position.
Y=.35
Z=-.062
def sleeve(x,r,w,m):
    return cyl('Cuff',(x,Y,Z),r,w,m,'X',min(.002,w*.2),48)
if wear:
    # Cloth gathered behind the wrist clamp. Rings follow the folds under compression.
    V=[];F=[];coords=[]
    for j in range(109):
        x=-.466+.37*j/108
        for i in range(64):
            a=i*2*pi/64
            t=47*x+.31*sin(3*a+14*x)+.29*cos(5*a-10*x)
            r=.060+.009*(-x-.1)+.0027*sin(2*t)-.0024*cos(t*4+.3)+.0015*cos(6*a+3*t)
            r=min(r,.048+.0029*(108-j))
            V.append((x,Y+r*cos(a),Z+r*sin(a)))
            if j<108:
                q=64*j+i;l=64*j+(i+1)%64
                F.append((q,l,l+64,q+64))
                coords.extend([(i/32,j/54),((i+1)/32,j/54),((i+1)/32,(j+1)/54),(i/32,(j+1)/54)])
    cloth=mesh('Pressure fabric',V,F,canvas)
    uv=cloth.data.uv_layers.new(name='UVMap')
    for i,q in enumerate(coords):uv.data[i].uv=q
    for face in cloth.data.polygons:face.use_smooth=True
    sleeve(-.121,.067,.026,canvas)
    for x in [-.131,-.111]:sleeve(x,.0678,.0025,rub)
    for x in [-.175,-.181]:sleeve(x,.067,.004,canvas)
    box('Tension strap',(-.120,Y-.066,Z),(.029,.008,.066),canvas,.002)
    for z in [-.030,.030]:
        box('Buckle',(-.12,Y-.074,Z+z),(.043,.008,.005),steel,.001)
    for x in [-.139,-.101]:
        box('Buckle', (x,Y-.074,Z),(.005,.008,.06),alloy,.001)
    box('Tongue',(-.12,Y-.075,Z),(.036,.008,.005),steel,.001)
else:sleeve(-.283,.058,.366,rub)
for j in range(0 if wear else 12):
    sleeve(-.134-j*.016,.059+.002*cos(j),.010,ink if j in (0,1,10) else rub)
sleeve(-.027,.049,.175,rub)
for x in [-.102,-.081,.036,.054]:
    sleeve(x,.056,.013,alloy if x in [-.102,.054] else ink)
sleeve(.068,.047,.019,steel)
sleeve(.08,.044,.012,ink)
arm=join(list(col.objects),'P01_Sleeve')
# A separate wearable with a front-facing graphic plane.
X=-.022
def case(name,dx,y,dz,w,depth,h,m,b=.002):
    return box(name,(X+dx,y,Z+dz),(w,depth,h),m,b)
case('Cuff bed',0,.302,0,.146,.029,.098,rub,.010)
case('Pressure housing',0,.293,0,.14,.027,.092,och,.009)
case('Display seal',-.007,.280,0,.111,.008,.073,ink,.0035)
case('Rim',-.007,.2765,0,.106,.004,.066,steel,.0019)
case('Glass gasket',-.007,.2745,0,.104,.002,.064,rub,.0008)
for dx in [-.062,.062]:
    for z in [-.036,.036]:
        cyl('Washer',(X+dx,.279,Z+z),.0047,.004,ink,'Y',.0006,20)
        cyl('Hex',(X+dx,.276,Z+z),.0034,.003,steel,'Y',.0003,6)
        case('Slot',dx,.2745,z,.0035,.0004,.00075,rub,.0001)
for i in [-1,0,1]:
    case('Key well',.057,.278,i*.019,.017,.006,.016,ink)
    case('Key',.057,.274,i*.019,.013,.006,.012,alloy)
    for j in [-1,0,1]:case('Key ribs',.057,.271,i*.019+j*.0023,.009,.00075,.0009,rub,.0002)
for j in [-1,1]:
    case('Clip',-.071,.297,j*.016,.008,.021,.019,alloy)
    cyl('Hinge',(X-.072,.291,Z+j*.017),.0038,.023,steel,'Z',.0005,20)
if wear:
    for z in [-.045,.045]:
        case('Crash rail',-.007,.285,z,.091,.014,.006,alloy,.002)
    for z in [-.029,-.0095,.0095,.029]:
        case('Raised key guard',.057,.273,z,.018,.012,.0028,och,.0009)
    for z in [-.016,.016]:
        stud(X-.070,.282,Z+z,.0032)
    case('Latch',-.014,.283,-.047,.029,.013,.009,ink)
    case('Release',-.014,.277,-.047,.019,.004,.004,steel,.0007)
    for dx in [-.062,.062]:
        for z in [-.036,.036]:
            case('Cross recess',dx,.2743,z,.00085,.0005,.0036,rub,.0001)
watch=join([o for o in col.objects if o!=arm],'P01_Wrist')
scr=mesh('P01_Screen',[(X+x-.007,.273,Z+z) for x,z in [(-.051,-.031),(.051,-.031),(.051,.031),(-.051,.031)]],[(0,1,2,3)],glass)
uv=scr.data.uv_layers.new(name='Display')
for i,p in enumerate([(0,0),(1,0),(1,1),(0,1)]):uv.data[i].uv=p
# Set the screen plane 29 cm in front of the eye.
for part in (arm,watch,scr):
    for vertex in part.data.vertices:vertex.co.y+=.017
Y+=.017
# Two-bone proof, one eye root and one moving sleeve. No character hand rig in this test.
rigdata=b.data.armatures.new('Suit')
rig=b.data.objects.new('P01_EyeSpace',rigdata)
col.objects.link(rig)
pick(rig)
b.ops.object.mode_set(mode='EDIT')
eye=rigdata.edit_bones.new('Eye')
eye.head=(0,0,0)
eye.tail=(0,.06,0)
bone=rigdata.edit_bones.new('Forearm_L')
bone.head=(-.26,Y,Z)
bone.tail=(.085,Y,Z)
bone.parent=eye
b.ops.object.mode_set(mode='OBJECT')
for ob in (arm,watch,scr):
    if ob!=arm:
        pivot=Vector((X,.319,Z))
        for v in ob.data.vertices:v.co-=pivot
        ob.location=pivot
    ob.parent=rig
    ob.vertex_groups.new(name='Forearm_L').add(list(range(len(ob.data.vertices))),1,'REPLACE')
    ob.modifiers.new('Suit','ARMATURE').object=rig
p=rig.pose.bones['Forearm_L']
S.frame_start=0
S.frame_end=6
for f,t in [(0,1),(2,.73),(4,.24),(6,0)]:
    p.rotation_mode='QUATERNION'
    basis=rigdata.bones['Forearm_L'].matrix_local.to_quaternion()
    p.rotation_quaternion=basis.inverted() @ Quaternion((0,1,0),rad(39)*t) @ Quaternion((0,0,1),rad(32)*t) @ basis
    p.location=basis.inverted() @ Vector((-.05*t,-.085*t,-.075*t))
    p.keyframe_insert(data_path='location',frame=f)
    p.keyframe_insert(data_path='rotation_quaternion',frame=f)
rig.animation_data.action.name='Wrist_Raise_020'
S.frame_set(6)
view=((.04,-.16,.048),(-.03,.305,Z),.30,[((-.2,.1,.25),4,.29,(1,.79,.58)),((.18,.42,.22),7,.26,(.55,.78,1)),((.18,.14,-.25),1.1,.3,(.55,.72,1))])
