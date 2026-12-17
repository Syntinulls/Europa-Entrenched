"""P01-Diver art study. Blender 5.2.5 background --factory-startup --python-exit-code 1 -P diver.py -- Forearm --wear"""
from pathlib import Path
out=Path(__file__).resolve().parent
studio_path=out.parents[1]/'Studio'
# Reuse the original art library and approved surfaces.
source=(studio_path/'return_swim.py').read_text().split('if wear:exec(')[0]
exec(source.replace('Path(__file__).resolve().parents[1]',"out.parents[1]"))
exec((studio_path/'wear.py').read_text())
from mathutils import Matrix as M
import bmesh
V=Vector
def rv(axis,d):return M.Rotation(rad(d),4,axis)
def tr(x=0,y=0,z=0):return M.Translation((x,y,z))
def aim(pt,tip,axis='Y',up='Z'):
    d=V(tip)-V(pt)
    return M.Translation(pt)@d.to_track_quat(axis,up).to_matrix().to_4x4()
def world(o,m):
    o.matrix_world=m@o.matrix_world
    b.context.view_layer.update()
def orb(p,r,m):
    b.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=p)
    o=finish('Moulded',m)
    o.scale=r
    for poly in o.data.polygons:poly.use_smooth=True
    return o
def ring(p,r,h,m,axis='Z'):
    return cyl('Seal',p,r,h,m,axis,min(h*.22,.003),32)
def B(p,d,m,f=.003):
    return box('Panel',p,d,m,min(f,min(d)*.46))
def limb(a,e,r,m):
    o=orb((V(a)+V(e))*.5,(r,r,(V(a)-V(e)).length*.5+r*.76),m)
    o.rotation_euler=(V(e)-V(a)).to_track_quat('Z','Y').to_euler()
def cloth(rows,m=canvas):
    verts=[];faces=[];N=36
    for j,(z,w,t) in enumerate(rows):
        for i in range(N):
            a=i*pi*2/N
            q=1+.022*sin(5*a+3*j)+.019*cos(7*a-1.75*j)
            verts.append((q*w*cos(a),q*t*sin(a),z+.003*cos(4*a+.7*j)))
            if j:
                k=(j-1)*N+i;l=(j-1)*N+(i+1)%N
                faces.append((k,l,l+N,k+N))
    faces.extend([tuple(reversed(range(N))),tuple(range(len(verts)-N,len(verts)))])
    ob=mesh('Bellows',verts,faces,m)
    uv=ob.data.uv_layers.new()
    for j,face in enumerate(ob.data.polygons):
        face.use_smooth=j<(len(rows)-1)*N
        for k,l in enumerate(face.loop_indices):
            if not face.use_smooth:
                v=ob.data.vertices[ob.data.loops[l].vertex_index].co
                uv.data[l].uv=(.5+v.x*4,.5+v.y*4)
                continue
            uv.data[l].uv=((j%N+(k in [1,2]))/N*2,(j//N+(k in [2,3]))/len(rows)*2)
    return ob
parts={}
empty='--empty-cabin' in sys.argv
asset='CabinEmpty' if empty else 'Diver'
parent={'Eye':None}
def begin(name,par='Eye'):
    global current
    current=name;parent[name]=par
    group(name)
def end(name=None,mat=None):
    ob=join(list(col.objects),name or current)
    if mat:
        ob.data.transform(mat)
    parts[ob]=current
    return ob
def suit():
    begin('Harness')
    cloth([(-.60,.116,.079),(-.548,.154,.11),(-.50,.16,.11),(-.447,.147,.104),(-.368,.15,.105),(-.30,.164,.109),(-.22,.182,.128),(-.105,.197,.126),(0,.199,.096),(.044,.118,.077)])
    for j in range(6):
        z=-.405+.022*j
        B((0,.083,z),(.252,.067,.026),ink if j%2 else rub,.012)
    B((0,.099,-.161),(.302,.083,.23),ink,.037)
    B((0,.144,-.144),(.208,.028,.134),alloy,.014)
    B((0,.164,-.134),(.182,.016,.097),och,.007)
    for k in range(5):
        B((-.035,.174,-.165+.015*k),(.073,.008,.006),rub)
    plaque((.045,.173,-.132),.066,.033,(-1,0,0),(0,0,1))
    B((0,0,-.438),(.332,.257,.070),rub,.032)
    B((0,.131,-.436),(.107,.017,.061),steel)
    B((0,.142,-.436),(.081,.014,.046),ink)
    for s in [-1,1]:
        B((s*.134,.112,-.208),(.050,.038,.386),rub,.014)
        for z in [-.15,-.238,-.337]:
            B((s*.134,.136,z),(.062,.014,.041),alloy)
            B((s*.134,.145,z),(.036,.005,.021),steel)
        B((s*.123,.121,-.455),(.111,.085,.115),canvas,.016)
        B((s*.123,.164,-.428),(.111,.018,.051),ink,.008)
        B((s*.123,.176,-.449),(.033,.017,.038),alloy)
        # paired tanks secured by retaining hoops
        x=s*.084
        limb((x,-.174,-.36),(x,-.174,-.005),.072,alloy)
        ring((x,-.174,-.183),.071,.336,och)
        for z in [-.316,-.27,-.097,-.044]:ring((x,-.174,z),.076,.023,rub)
        ring((x,-.174,.051),.028,.03,steel)
        ring((x,-.174,.071),.031,.014,ink)
        for i in range(3):
            B((s*.171,-.017,-.48+.022*i),(.024,.101,.013),ink)
        orb((s*.19,.018,-.018),(.084,.102,.095),canvas)
        B((s*.206,.023,.027),(.137,.185,.082),och,.033)
        B((s*.262,.023,-.013),(.028,.148,.089),ink,.013)
        for k in [-1,1]:ring((s*.278,.023+k*.043,-.009),.011,.009,steel,'X')
    for z,r,h,m in [(.051,.129,.059,rub),(.077,.139,.019,och),(.09,.133,.014,steel)]:
        ring((0,0,z),r,h,m)
    end()
    helmet()

exec((out/'helmet.py').read_text())

def legs():
    for s,k in [(-1,'L'),(1,'R')]:
        begin('Thigh_'+k,'Harness')
        cloth([(-.433,.072,.073),(-.402,.079,.077),(-.373,.073,.072),(-.345,.078,.074),(-.309,.081,.083),(-.24,.088,.091),(-.145,.092,.105),(-.05,.091,.108),(.018,.081,.079)])
        orb((0,0,-.411),(.077,.083,.087),rub)
        for z in [-.28,-.128]:ring((0,0,z),.098,.034,ink)
        B((s*.083,.017,-.199),(.061,.146,.193),canvas,.021)
        B((s*.109,.017,-.157),(.021,.125,.064),ink)
        B((s*.121,.017,-.173),(.012,.038,.038),steel)
        B((0,.091,-.21),(.085,.028,.23),rub,.013)
        end()
        begin('Shin_'+k,'Thigh_'+k)
        cloth([(-.401,.062,.064),(-.321,.064,.066),(-.289,.068,.065),(-.27,.061,.065),(-.204,.075,.076),(-.16,.076,.078),(-.131,.073,.077),(-.062,.068,.069),(-.037,.068,.072),(0,.073,.074)])
        B((0,.068,-.018),(.148,.068,.168),ink,.03)
        B((0,.096,-.019),(.13,.042,.14),och,.02)
        for q in [-1,1]:ring((q*.049,.117,-.018),.008,.007,steel,'Y')
        for j in [-1,0,1]:B((0,.118,-.017+.019*j),(.066,.007,.007),rub)
        for z in [-.145,-.273,-.332]:ring((0,0,z),.078,.027,ink)
        B((0,.067,-.205),(.103,.052,.174),alloy,.02)
        B((0,.09,-.202),(.03,.011,.156),ink)
        end()
        begin('Boot_'+k,'Shin_'+k)
        B((0,.056,-.042),(.146,.266,.117),rub,.044)
        B((0,.053,-.092),(.157,.29,.035),ink,.012)
        for j in range(7):B((0,-.07+j*.041,-.109),(.148,.019,.012),rub)
        for z,r,m in [(.03,.077,ink),(.055,.074,steel),(.079,.079,alloy),(.094,.076,rub)]:
            ring((0,0,z),r,.021,m)
        B((0,.122,-.014),(.138,.042,.072),alloy,.02)
        end()
        begin('Fin_'+k,'Boot_'+k)
        # flexible tapered blade, pivot at boot toe
        pts=[(-.07,0),(-.105,.237),(-.115,.351),(-.024,.33),(0,.29),(.024,.33),(.115,.351),(.105,.237),(.07,0)]
        n=len(pts)
        blade=mesh('Blade',[(x,y,z) for z in [-.007,.007] for x,y in pts], [tuple(range(n)),tuple(reversed(range(n,n*2)))]+[(i,i+n,(i+1)%n+n,(i+1)%n) for i in range(n)],rub)
        uv=blade.data.uv_layers.new()
        for j,l in enumerate(blade.data.loops):
            x,y,z=blade.data.vertices[l.vertex_index].co;uv.data[j].uv=(x*4+.5,y*2.7)
        for q in [-1,1]:
            for i in range(3):
                a=(q*(.026+.021*i),0,0);v=(q*(.039+.034*i),.32,.001)
                pipe('Blade rib',a,v,.006 if i<2 else .011,ink if i<2 else och)
        B((0,.013,0),(.154,.052,.041),alloy,.01)
        end()

def gear():
    # Use the approved rigid shell, display and lamp as actual production study props.
    for key,wanted,part in [('Forearm',['P01_Wrist','P01_Screen'],'Forearm_L'),('Lamp',['P01_Lamp_Grip'],'Lamp')]:
        if empty and key=='Lamp':continue
        with b.data.libraries.load(str(root/'Wear-v02'/('P01-'+key+'.blend'))) as (src,dst):dst.objects=wanted
        for ob in dst.objects:
            assert ob
            col.objects.link(ob)
            ob.modifiers.clear();ob.vertex_groups.clear()
            if key=='Forearm':
                delta=ob.location.copy()
                ob.parent=None;ob.location=(0,0,0)
                ob.data.transform(M.Translation(delta-V((-.247,.367,-.062))))
            parts[ob]=part
    begin('Lamp','Hand_R')
    begin('WatchLED','Forearm_L')
    lit=mat('Wrist_Status','ffa041',0,.3,4)
    B((.225,-.073,.038),(.034,.018,.008),ink,.002)
    B((.225,-.082,.038),(.028,.003,.003),lit,.001)
    end()
def arms():
    for s,k in [(-1,'L'),(1,'R')]:
        begin('Bicep_'+k,'Harness')
        cloth([(-.04,.071,.07),(.046,.082,.077),(.092,.073,.077),(.125,.076,.074),(.16,.073,.072),(.207,.068,.07),(.238,.065,.069),(.263,.068,.067),(.30,.06,.063)])
        for i in range(3):ring((0,0,.245+i*.021),.07,.012,rub)
        ring((0,0,.15),.079,.04,ink)
        ring((0,0,.148),.08,.014,och)
        orb((0,0,.30),(.071,.071,.072),ink)
        end()
        begin('Forearm_'+k,'Bicep_'+k)
        cloth([(-.03,.065,.065),(.016,.068,.068),(.045,.062,.063),(.068,.064,.066),(.093,.06,.06),(.106,.064,.063),(.14,.062,.064),(.159,.056,.056),(.18,.049,.047),(.316,.043,.045)])
        ring((0,0,.126),.068,.023,canvas)
        for z in [.115,.137,.171,.301,.32]:ring((0,0,z),.068 if z<.15 else .055,.011,steel if z==.301 else ink)
        ring((0,0,.236),.05,.125,rub)
        if s==1:
            for z in [.193,.212,.231,.25,.269]:ring((0,0,z),.053,.01,ink)
            B((.023,.047,.237),(.064,.026,.109),och,.011)
            B((.025,.062,.237),(.051,.009,.064),ink)
        end(mat=rv('Y',90) if s==-1 else None)
    begin('Hand_L','Forearm_L')
    # Fingers point along +X and the back of the hand faces -Y.
    # On the left glove the radial (thumb and index) side is -Z.
    orb((.039,0,0),(.06,.03,.049),rub)
    B((.051,-.021,-.002),(.074,.022,.083),canvas,.01)
    B((.057,-.032,-.002),(.045,.008,.058),ink)
    for q,z in enumerate([-.033,-.011,.011,.033]):
        x=.087+.005*(q==1)
        a=(.063,-.008,z);c=(x+.023,-.004,z*1.06);e=(x+.055,.006,z*1.15);tip=(x+.076-.009*q,.019+.005*q,z*1.24)
        for u,v in [(a,c),(c,e),(e,tip)]:limb(u,v,.011,rub)
        B((.091,-.018,z),(.027,.012,.017),alloy,.005)
    limb((.019,.007,-.028),(.061,.026,-.069),.018,rub)
    limb((.061,.026,-.069),(.097,.036,-.075),.015,rub)
    glove=end()
    begin('Hand_R','Forearm_R')
    if empty:
        other=glove.copy()
        other.data=glove.data.copy()
        other.name='Hand_R'
        col.objects.link(other)
        other.data.transform(M.Diagonal((1,1,-1,1)))
        other.data.flip_normals()
        parts[other]='Hand_R'
        gear()
        return
    orb((.045,-.017,-.006),(.025,.058,.054),rub)
    orb((.054,-.014,-.01),(.019,.049,.047),canvas)
    limb((.049,-.011,.013),(.026,.013,.043),.019,rub)
    limb((.026,.013,.043),(-.014,.024,.051),.015,rub)
    for i in range(4):
        y=.014-i*.021
        p=[(.046,y,-.011),(.028,y,-.037),(-.006,y,-.043),(-.034,y,-.026),(-.043,y,.001)]
        for a,c in zip(p,p[1:]):limb(a,c,.011,rub)
        B((.056,y,-.021),(.015,.017,.02),alloy,.006)
    end()
    gear()
suit();legs();arms()

for inherited in list(b.data.actions):b.data.actions.remove(inherited)

rd=b.data.armatures.new('Diver')
rig=b.data.objects.new('Diver',rd)
S.collection.objects.link(rig)
pick(rig)
b.ops.object.mode_set(mode='EDIT')
for name,par in parent.items():
    q=rd.edit_bones.new(name)
    q.head=(0,0,0);q.tail=(0,.06,0)
    if par:q.parent=rd.edit_bones[par]
b.ops.object.mode_set(mode='OBJECT')
for ob,name in parts.items():
    ob.parent=rig
    ob.vertex_groups.new(name=name).add(list(range(len(ob.data.vertices))),1,'REPLACE')
    ob.modifiers.new('Diver skin','ARMATURE').object=rig
def pose(swim=0,kick=0,check=0,reach=0,sweep=0,turn=0,seal=1,hatch=0,dry=False,phase=0,crouch=0,sprint=0,stride=1,transit=False,brace=0,pull=0,bend=0):
    # Authored transforms in eye space. The armature is rigid with local segment stretch.
    a={'Eye':M.Identity(4)}
    a['Harness']=T=tr(0,-.075-.012*swim,-.244-.01*swim)@rv('X',-62*swim)
    if dry:
        a['Harness']=T=tr(.023*stride*cos(phase),-.075-.022*crouch,-.244)@rv('X',-4-43*crouch-11*sprint)
        kick=sin(phase)*stride
        turn=.23*kick
    # The socket rides on the collar. Only neck extension changes with posture.
    extension=(4+35*crouch+8*sprint) if dry else 49*swim
    a['Helmet']=T@tr(0,0,.216)@rv('X',extension)@tr(0,.049,.021)
    a['Faceplate']=a['Helmet']@tr(0,-.049,-.021)@rv('X',62*(1-seal))@tr(0,.049,.021)
    for s,k in [(-1,'L'),(1,'R')]:
        if dry:
            # Eye-local in-place stride. Feet follow a stance arc then lift through swing.
            hip=T@tr(.102*s,0,-.536)
            P=phase+(pi if s<0 else 0)
            lift=max(0,sin(P))*stride
            z=-1.565+.60*crouch+(.065+.055*sprint-.030*crouch)*lift+.014*stride*cos(2*P)
            y=-.102-.122*crouch-.027*sprint-(.262-.112*crouch+.056*sprint)*stride*cos(P)
            dy=y-hip.translation.y;dz=hip.translation.z-z
            d=max(.035,math.hypot(dy,dz))
            upper=math.atan2(dy,dz)+math.acos(max(-1,min(1,(.408**2+d*d-.393**2)/(.816*d))))
            knee=hip.translation+V((0,.408*sin(upper),-.408*cos(upper)))
            ankle=V((knee.x,y,z))
            a['Thigh_'+k]=M.Translation(hip.translation)@rv('X',math.degrees(upper))
            a['Shin_'+k]=M.Translation(knee)@rv('X',math.degrees(math.atan2(y-knee.y,knee.z-z)))@M.Diagonal((1,1,(ankle-knee).length/.393,1))
            a['Boot_'+k]=M.Translation(ankle)@rv('X',-lift*(13+sprint*9))
            a['Fin_'+k]=a['Boot_'+k]@M.Scale(.001,4)
            continue
        a['Thigh_'+k]=U=T@tr(.102*s,0,-.536)@rv('X',s*kick*12+6-10*swim+27*bend)@rv('Y',-s*(3-1.8*hatch))
        a['Shin_'+k]=W=U@tr(0,0,-.408)@rv('X',-9-swim*9-9*kick*s-55*bend)
        a['Boot_'+k]=G=W@tr(0,0,-.393)@rv('X',3-swim*59+28*bend)
        a['Fin_'+k]=G@tr(0,.178,-.067)@rv('X',swim*(-9+10*kick*s)+8*(1-swim))
    # Left wrist aimed across the screen for a reading; extend toward mineral for inspection.
    R=rv('Z',turn*3.8)@rv('X',turn*1.7)
    e=V((-.271,.116,-.416+.03*kick)).lerp(V((-.279,.367,-.002)),check).lerp(V((-.256+.118*sweep,.23-.044*sweep,-.415+.021*(2*sweep-1)**2)),reach)
    fore=Quaternion((0,0,1),rad(80+8*kick)).slerp(Quaternion(),check).slerp(Quaternion((0,0,1),rad(87-38*sweep)),reach)
    F=R@M.Translation(e)@fore.to_matrix().to_4x4()@rv('X',-90*min(1,reach*2))@rv('Z',-35*reach)
    def free_arm(side):
        # The arm advances opposite its leg. Elbow flexion lags the shoulder.
        swing=-side*stride*cos(phase)
        upper=-6-20*crouch-17*sprint+(18+12*sprint-9*crouch)*swing
        bend=16+46*crouch+52*sprint-side*stride*(5+6*sprint)*cos(phase-.52)
        joint=T@V((side*.194,.036,.003))+rv('X',upper)@V((.073*side,0,-.29))
        return M.Translation(joint)@rv('X',upper+bend)@rv('Z',-90)@rv('Y',90)
    if dry:F=free_arm(-1)
    if (swim or transit) and not check and not reach:
        # Trail the glove alongside the thigh, palm inward and dial outboard.
        F=T@tr(-.265,.055+.009*kick,-.286)@rv('Z',-90)@rv('Y',84+2*kick)
    if brace or pull:
        shoulder=T@tr(-.194,.036,.003)
        F=shoulder@rv('X',21*brace+54*pull)@tr(-.071-.03*pull,.019,-.289)@rv('Z',-90)@rv('Y',84+49*brace+25*pull)
    a['Forearm_L']=F;a['Hand_L']=F@tr(.327)@rv('Z',reach*(-16+20*sweep**3))
    a['WatchLED']=F
    # Retract the grip during passage without pitching the beam with the lid.
    shift=.06-.045*hatch
    pos=(.16+shift+.06*check+.038*reach,.4-.11*hatch,-.14-.055*hatch-.09*check-.032*reach+.006*kick)
    if dry:pos=(.20+shift,.342+.057*stride*cos(phase),-.216+.021*kick)
    a['Lamp']=a['Hand_R']=P=R@M.Translation(pos)@rv('Z',8-9*check)@rv('X',-3)
    wrist=P@V((.046,-.035,-.031))
    elbow=R@V((.293+shift-.012*hatch,.102-.09*hatch,-.36-.05*hatch+.018*kick))
    if hatch:
        # Keep the upper sleeve at its authored length during retraction.
        shoulder=T@V((.194,.036,.003))
        elbow=shoulder+(elbow-shoulder).normalized()*(V((.159,.141,-.119)).length)
    a['Forearm_R']=aim(elbow,wrist,'Z','Y')@M.Diagonal((1,1,(wrist-elbow).length/.32,1))
    if dry and empty:
        H=free_arm(1)@rv('X',180)
        a['Forearm_R']=H@rv('Y',90)
        a['Lamp']=a['Hand_R']=H@tr(.32)
    for s,k in [(-1,'L'),(1,'R')]:
        shoulder=T@V((.194*s,.036,.003))
        tip=a['Forearm_'+k].translation
        a['Bicep_'+k]=aim(shoulder,tip,'Z','Y')@M.Diagonal((1,1,(tip-shoulder).length/.3,1))
    if transit and not (brace or pull):
        # Keep the elbow in the torso frame through the change in pitch.
        local=tr(0,-.087,-.254)@rv('X',-62)
        origin=local@V((-.194,.036,.003))
        tip=local@V((-.265,.055,-.286))
        a['Bicep_L']=T@local.inverted()@aim(origin,tip,'Z','Y')@M.Diagonal((1,1,(tip-origin).length/.3,1))
    return a
# Preserve a proper anatomical rest skeleton. Local mesh origins remain at joints.
rest=pose()
pick(rig)
b.ops.object.mode_set(mode='EDIT')
for name in parent:
    bone=rd.edit_bones[name]
    loc=rest[name].translation
    bone.head=loc
    bone.tail=loc+V((0,.06,0))
b.ops.object.mode_set(mode='OBJECT')
for ob,name in parts.items():
    ob.data.transform(M.Translation(rest[name].translation))
def key(f,**kw):
    desired=pose(**kw)
    for name,par in parent.items():
        pb=rig.pose.bones[name]
        a=desired[name]
        if par:
            a=M.Translation(rest[par].translation-rest[name].translation)@desired[par].inverted()@a
        pb.matrix_basis=a
        if kw.get('transit'):
            if name in previous and previous[name].dot(pb.rotation_quaternion)<0:
                pb.rotation_quaternion.negate()
            previous[name]=pb.rotation_quaternion.copy()
        for p in ['location','rotation_quaternion','scale']:pb.keyframe_insert(data_path=p,frame=f)
clips={
'Fin_Cruise':[(f,dict(swim=1,kick=sin(pi*f/18))) for f in range(0,37,3)],
'Fin_Sprint':[(f,dict(swim=1,kick=1.17*sin(pi*f/10))) for f in range(0,21,2)],
'Lamp_Grip':[(0,{}),(15,dict(kick=.18)),(30,{})],
'Wrist_Check':[(0,{}),(2,dict(check=.21)),(4,dict(check=.76)),(6,dict(check=1))],
'Inspect':[(f,dict(reach=x,sweep=u)) for f,x,u in [(0,0,0),(4,.50,0),(8,.96,.04),(10,1,.21),(12,1,.43),(14,1,.56),(16,.99,.635),(18,.95,.64),(21,.69,.53),(25,.23,.32),(28,0,0)]],
'Look_Lag':[(f,dict(turn=x)) for f,x in [(0,0),(3,1),(8,0),(12,-1),(19,0)]],
# Table uses absolute 60 fps frames. First hold both arms for the seal.
'Hatch_Dive':[(f/2,dict(seal=s,hatch=h,swim=w,brace=b,bend=k)) for f,s,h,w,b,k in [
    (0,0,0,0,0,0),(18,1,0,0,0,0),(30,1,.34,0,.37,.25),(45,1,1,0,1,0),
    (53,1,1,0,1,0),(60,1,1,0,.91,.09),(70,1,1,0,.93,0),
    (75,1,1,.03,.8,.10),(88,1,.74,.37,.36,0),(107,1,0,1,0,0)]],
'Hatch_Return':[(f/2,dict(seal=s,hatch=h,swim=w,brace=b,pull=p,bend=k)) for f,s,h,w,b,p,k in [
    (0,1,0,1,0,0,0),(16,1,.62,.38,.08,.51,0),(28,1,1,.04,.14,1,0),
    (43,1,1,0,.8,.22,.15),(58,1,.93,0,.9,0,.37),(72,1,.8,0,.68,0,.13),
    (78,1,.76,0,.6,0,.29),(82,1,.66,0,.56,0,1),(89,1,.16,0,.12,0,.28),
    (93,1,0,0,0,0,0),(94,1,0,0,0,0,0),(121,0,0,0,0,0,0)]],
'Helmet_Seal':[(0,dict(seal=0)),(9,dict(seal=1))],
'Helmet_Release':[(0,dict(seal=1)),(13.5,dict(seal=0))],
'Cabin_Crouch':[(f,dict(dry=True,crouch=.5-.5*cos(pi*f/15),seal=0,stride=0)) for f in range(16)]}
for name,duration,squat,run in [('Cabin_Walk',28,0,0),('Cabin_Sprint',20,0,1),('Cabin_CrouchWalk',36,1,0)]:
    clips[name]=[(f,dict(dry=True,phase=2*pi*f/duration,seal=0,crouch=squat,sprint=run)) for f in range(duration+1)]
if empty:clips={n:v for n,v in clips.items() if n.startswith('Cabin_')}
rig.animation_data_create()
def use(name):
    rig.animation_data.action=b.data.actions[name]
    S.frame_start=0;S.frame_end=math.ceil(2*clips[name][-1][0])
for name,frames in clips.items():
    previous={}
    action=b.data.actions.new(name)
    action.use_fake_user=True
    rig.animation_data.action=action
    for frame,args in frames:key(2*frame,transit=name.startswith(('Hatch_', 'Helmet_')),**args)
    # Maintain the original 0.30 s seal and 0.45 s release.
    if name in ('Helmet_Release','Hatch_Return','Helmet_Seal','Hatch_Dive'):
        lifting=name in ('Helmet_Release','Hatch_Return')
        start=94 if name=='Hatch_Return' else 0
        # Sample the circular path at the authored rate. Linear translation
        # between the ends of the arc would pull the glass out of its guides.
        for f in range(start,start+(28 if lifting else 19)):
            S.frame_set(f)
            hinge=rig.pose.bones['Faceplate']
            pivot=V((0,-.049,-.021))
            hinge.location=pivot-hinge.rotation_quaternion.normalized()@pivot
            hinge.keyframe_insert(data_path='location',frame=f)
    if name.startswith('Hatch_'):
        # Sample the offset about the collar as the body pitches into the swim.
        neck=rig.pose.bones['Helmet']
        socket=V((0,-.049,-.021))
        for f in range(int(frames[-1][0]*2)+1):
            S.frame_set(f)
            neck.location=socket-neck.rotation_quaternion.normalized()@socket
            neck.keyframe_insert(data_path='location',frame=f)
use('Cabin_Walk' if empty else 'Lamp_Grip');S.frame_set(0)
S.render.fps=60
b.ops.export_scene.gltf(filepath=str(out/(asset+'.glb')),export_format='GLB',export_animations=True,export_animation_mode='ACTIONS',export_force_sampling=True,export_yup=True)
def camera(p,t,w=None):
    cam.location=p
    cam.rotation_euler=(V(t)-V(p)).to_track_quat('-Z','Y').to_euler()
    cam.data.clip_start=.007
    if w:cam.data.type='ORTHO';cam.data.ortho_scale=w
    else:cam.data.type='PERSP';cam.data.angle=rad(70)
b.ops.object.camera_add()
S.camera=cam=b.context.object
camera((2.7,4,1.15),(0,0,-.79),2.15)
for pos,w,size,color in [((-1,2,.91),81,1.3,(1,.8,.58)),((.65,1,-.8),34,1.5,(.61,.78,1)),((-.65,-1,.35),94,1.1,(.44,.76,1)),((.1,.4,-2.1),18,1,(1,.78,.48))]:
    b.ops.object.light_add(type='AREA',location=pos)
    light=b.context.object
    light.rotation_euler=(V((0,0,-.57))-V(pos)).to_track_quat('-Z','Y').to_euler()
    light.data.energy=w;light.data.size=size;light.data.color=color
S.world=b.data.worlds.new('Under ice');S.world.color=(.008,.014,.024)
S.world.node_tree.nodes.get('Background').inputs[0].default_value=(.006,.016,.025,1)
S.view_settings.look='AgX - Medium High Contrast'
S.render.engine='CYCLES';S.cycles.use_denoising=True;S.cycles.samples=6;S.render.resolution_percentage=100
def frame(name,w,h):
    S.render.resolution_x=w;S.render.resolution_y=h
    S.render.filepath=str(out/(name+'.png'))
    b.ops.render.render(write_still=True)
pick(rig)
S.render.resolution_x=940;S.render.resolution_y=1400
b.context.preferences.filepaths.save_version=0
b.ops.wm.save_as_mainfile(filepath=str(out/(asset+'.blend')))
if '--model-only' in sys.argv:sys.exit(0)
if empty:
    import runpy
    runpy.run_path(str(out/'portrait.py'))['portrait'](out)
    sys.exit(0)
for ob,keyname in parts.items():
    if keyname in ['Faceplate','Helmet']:ob.visible_camera=False
camera((0,0,0),(0,1,0))
# reel.py renders Inspect with its separate mineral target.
for name,clip,f in [('Lamp','Lamp_Grip',0),('Wrist','Wrist_Check',6)]:
    use(clip);S.frame_set(2*f); frame(name,1280,720)
for ob in parts:ob.visible_camera=True
camera((-3,.45,.1),(0,-.646,-.37),2.92)
use('Fin_Cruise')
S.cycles.samples=3
cache=out.parents[2]/'Verification'/'Diver-frames'
cache.mkdir(exist_ok=True)
for i in range(0,36,2):
    S.frame_set(2*i)
    frame(str(cache/f'kick{i:02d}'),832,496)

