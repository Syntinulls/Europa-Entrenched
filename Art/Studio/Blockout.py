# Traversal layout. All units metres. Open trunk on +Y approach.
col.name='Pod'
ice=mat('ice','42617a')
frost=mat('frost','8daab7')
stone=mat('basalt','273844')
ore=mat('silicate','b9afa0')
pane=mat('port_glass','122229',0,.12)
pane.node_tree.nodes['Principled BSDF'].inputs['Transmission Weight'].default_value=.94
water=mat('surface_visual_only','264051',0,.14)
water.node_tree.nodes['Principled BSDF'].inputs['Transmission Weight'].default_value=.76
def deck(n,x0,x1,y0,y1,m=alloy):
    if wear and m==alloy:m=deckplate
    box(n,((x0+x1)/2,(y0+y1)/2,-.065),(x1-x0,y1-y0,.13),m,.006)
# Deck window aft to port, true opening at the escape trunk.
deck('Walkway',-.5,.5,-4,-.5)
deck('Forward sill',-.5,.5,.5,1.5)
deck('Starboard deck',.5,1.25,-4,1.5)
deck('Aft side',-1.25,-.5,-4,-2.15)
deck('Fwd side',-1.25,-.5,-1.08,1.5)
deck('Floor port',-1.25,-.5,-2.15,-1.08,pane)
for s in [-1,1]:
    box('Side base',(1.30*s,-1.25,.385),(.14,5.5,1.03),ink,.025)
    box('Overhead',(1.30*s,-1.25,1.98),(.14,5.5,.48),ink,.02)
    for a,b1 in [(-4,-2.65),(-1.12,-.77),(.51,1.5)]:
        box('Hull',(1.30*s,(a+b1)/2,1.32),(.14,b1-a,.84),alloy,.01)
    for a,b1 in [(-2.65,-1.12),(-.77,.51)]:
        box('Port',(1.30*s,(a+b1)/2,1.32),(.055,b1-a,.84),pane,.005)
        for z in [.915,1.725]:
            box('Rubber sill',(1.23*s,(a+b1)/2,z),(.125,b1-a,.054),rub,.014)
        for y in [a,b1]:
            box('Window mullion',(1.23*s,y,1.32),(.1,.065,.84),rub,.012)
    for y in [-3.75,-2.72,-1,-.81,.62,1.34]:
        box('Hull rib',(1.19*s,y,1.10),(.13,.102,2.2),steel,.02)
        box('Web',(1.04*s,y,1.989),(.13,.102,.46),steel,.014,(0,-s*pi/4,0))
    cyl('Handrail',(.92*s,-1.25,2.11),.027,5.4,och)
    for y in [-3,-1.54,.22]:
        box('Light guard',(.81*s,y,2.138),(.15,1.02,.078),rub,.014)
        box('Lamp',(.81*s,y,2.094),(.083,.98,.018),amber,.008)
    box('Tank locker',(1.006*s,-3.25,.88),(.39,.86,1.74),ink,.045)
    for z in [.46,1.29]:
        box('Locker lid',(.797*s,-3.25,z),(.054,.78,.766),ivory,.024)
        box('Pull',(.76*s,-3.02,z),(.046,.09,.24),rub,.014)
    for a in [0,1]:
        # Rim and trunk faces start exactly at +/- 50 cm.
        def rim(n,off,w,h,z,matl,length):
            box(n,(off*s*(1-a),off*s*a,z),(w,length,h) if not a else (length,w,h),matl,.003)
        rim('Trunk',.54,.08,1.165,-.5825,steel,1 if a else 1.16)
        rim('Threshold',.55,.10,.035,.0175,och,1 if a else 1.20)
        rim('Marker',.535,.04,.01,.037,amber,.37)
        rim('Skirt',.565,.13,.10,-1.115,ink,1 if a else 1.26)
    # External pressure reserves along the keel, leave the floor port exposed.
    cyl('Reserve',(s*.59,-3.08,-.437),.312,1.55,alloy,'Y',.065)
    for y in [-3.55,-2.55]:cyl('Reserve band',(s*.59,y,-.437),.33,.065,och,'Y',.007)
    box('Ice shoe',(s*.91,-1.25,2.36),(.28,5.1,.18),alloy,.037)
box('Roof',(0,-1.25,2.242),(2.74,5.55,.12),alloy,.022)
for y in [-4,1.5]:box('Bulkhead',(0,y,1.02),(2.74,.16,2.32),ink,.04)
for y in [-2.7,-1,.62]:
    box('Roof rib',(0,y,2.16),(2.27,.108,.1),steel,.01)
for x in [-.84,.84]:
    for y in [.91,1.32]:cyl('Grip stand',(x,y,.118),.026,.235,alloy,'Z',.005)
    cyl('Grab bar',(x,1.115,.236),.034,.47,och,'Y',.013)
for j in range(4):
    box('Filter bank',(-.76+.122*j,1.265,.93),(.104,.3,1.64),steel,.03)
    cyl('Hose',(-.76+.122*j,1.09,.91),.032,1.25,ink,'Z',.007)
box('Filter case',(.34,1.257,1.21),(.94,.334,.83),och,.052)
box('Filter seal',(.325,1.077,1.21),(.827,.06,.72),rub,.023)
box('Diagnostic',(.318,1.035,1.29),(.704,.032,.40),glass,.012)
for j in range(6):box('Key',(.038+j*.109,1.016,.985),(.082,.039,.07),amber if j==4 else alloy,.01)
for j in range(3):box('Filter line',(.19,1.012,1.38-.09*j),(.3-.066*j,.012,.012),amber if j==2 else mint)
for s in [-1,1]:
    box('Strobe cage',(s*.66,.57,-.795),(.16,.21,.24),ink,.016)
    box('Approach pilot',(s*.66,.685,-.795),(.125,.045,.18),amber,.018)
if wear:exec((Path(__file__).parent/'pod_detail.py').read_text())
group('Waterline_NoCollision')
mesh('TrunkSurface',[(-.5,-.5,-.925),(.5,-.5,-.925),(.5,.5,-.925),(-.5,.5,-.925)],[(0,1,2,3)],water)
group('Anchors')
for name,p in dict(start=(0,-2.58,0),hatch_stand=(0,-.96,0),hatch_below=(0,0,-2.225),water_surface=(0,0,-.925),strobe=(.66,.73,-.795),mineral=(-1.6,54,.12),call=(27,105,-30)).items():
    anchor(name,p)
# Continuous, downward-facing ceiling. Share samples at adjacent section edges.
def roof(x,y):
    if -4.5<=y<=2 and abs(x)<=1.75:return 2.44
    return 1.64+.58*sin(x*.7+y*.38)+.33*cos(y*1.7-x*.65)+.26*sin(3*x+1.6*y)
def patch(n,xs,ys,height,m,down=False):
    v=[(x,y,height(x,y)) for y in ys for x in xs]
    w=len(xs)
    f=[]
    for j in range(len(ys)-1):
        for i in range(w-1):
            k=j*w+i
            for tri in [(k,k+1,k+w),(k+1,k+1+w,k+w)]:f.append(tri[::-1] if down else tri)
    return mesh(n,v,f,m)
random.seed(27)
xs=[-95,-54,-29,-20,-16,-12,-9,-7,-5,-3.5,-2,-1.5,-1,0,1,1.5,2,3.5,5,7,9,12,16,20,29,54,95]
for j in range(-1,9):
    group('IceNear' if j==-1 else 'Route_%02d'%j)
    ys=[27*j+k*.75 for k in range(37)]
    patch('Ceiling',xs,ys,roof,ice,True)
    for k in range(13):
        x=random.choice([-1,1])*random.uniform(5,19)
        y=27*j+random.uniform(.4,26.6)
        h=random.uniform(.6,2.6)
        b.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1,location=(x,y,roof(x,y)))
        ob=finish('Ice flake',frost if k%5==0 else ice)
        ob.scale=(random.uniform(.5,1.6),random.uniform(1,3),h)
        ob.rotation_euler[1]=random.uniform(-.45,.45)
group('Shelf')
patch('Lip',[-42,-21,-11,-7,-4,-2,0,2,4,7,11,20,42],[-35,-11,-5,0,3,5,7,9,10,11,12,13,14,15,17,20,25,38],lambda x,y:-8.8-.2*sin(x+y)-min(98,max(0,y-11+1.4*sin(.4*x))**2*.62)-max(0,abs(x)-6)*2,stone)
patch('Floor',[-105,0,105],[-45,0,160,265],lambda x,y:-98.4,stone)
group('Sample')
for j in range(5):
    b.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=.23,location=(-1.6+.12*cos(j),54+.17*sin(j),.4+j*.34))
    ob=finish('Loose inclusion',ore)
    ob.scale=(1.1,1.45,1.75)
bake([o for o in S.objects if o.type=='MESH'])
b.ops.object.select_all(action='DESELECT')
view=((.24,-2.6,1.64),(0,.23,.69),0,[((0,-1.34,2),52,1.5,(1,.64,.37)),((-.1,.66,1.94),35,.72,(1,.73,.53)),((.04,-.03,-.52),8,.51,(.48,.83,1))])
if wear:
    view=(*view[:3],[((-.89,-.68,1.96),30,.69,(1,.65,.34)),((.85,.25,1.84),30,.51,(1,.71,.45)),((.04,-.03,-.56),4,.48,(.44,.74,1)),((.47,-1.91,1.95),16,.75,(.52,.7,1))])
