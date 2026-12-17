# +Y points down the beam, hand centered on the rubber grip.
def barrel(n,y,r,h,m,b=.001):
    return cyl(n,(0,y,0),r,h,m,'Y',b,64)
barrel('Body',.033,.029,.192,och,.004)
barrel('Grip',-.008,.031,.102,rub,.004)
for i in range(13):
    barrel('Traction',-.051+.007*i,.032,.0036,rub if wear else ink,.00075)
for y,r,h,m in [(-.066,.034,.018,alloy),(-.076,.033,.007,rub),(-.081,.026,.005,steel),(-.084,.023,.003,ink),(.043,.035,.012,steel),(.053,.036,.009,rub),(.097,.043,.081,och),(.139,.045,.01,alloy),(.147,.047,.007,och),(.16,.049,.023,ink),(.178,.055,.019,alloy),(.191,.056,.009,rub),(.196,.05,.004,steel),(.199,.046,.003,ink),(.201,.043,.003,glass),(.203,.032,.002,ivory),(.205,.021,.003,steel),(.207,.013,.002,mint)]:
    if wear and y>=.201:
        if y==.201:barrel('Glass',y,.042,.003,glass,.001)
        continue
    barrel('Collar',y,r,h,m,min(.002,h*.22))
for j in range(24):
    a=j*pi/12
    box('Bezel lug',(.055*sin(a),.18,.055*cos(a)),(.007,.022,.003),ink,.001,(0,a,0))
for j in range(8):
    a=j*pi/4
    cyl('Fastener',(.047*sin(a),.199,.047*cos(a)),.0016,.002,alloy,'Y',.0003,8)
for angle in [pi/2,pi,pi*1.5]:
    for k in [-.18,.18]:
        a=angle+k
        box('Guard',(.043*sin(a),.096,.043*cos(a)),(.004,.065,.003),alloy,.0008,(0,a,0))
# Angled instrument plate on the upper left of the housing.
def pad(n,x,y,z,d,m,b):
    a=-.56
    return box(n,(x*cos(a)+z*sin(a),y,z*cos(a)-x*sin(a)),d,m,b,(0,a,0))
pad('Socket',0,.097,.042,(.036,.079,.009),och,.003)
pad('Trim',0,.097,.046,(.030,.069,.004),steel,.0016)
pad('Readout',0,.097,.048,(.027,.066,.0025),rub,.001)
for i in range(4):
    led=mint.copy()
    led.name='Charge_'+str(i+1)
    pad('Charge %d'%i,0,.077+.013*i,.0495,(.018,.010,.001),led,.0004)
for x in [-.011,.011]:
    for y in [.061,.133]:
        pad('Screw',x,y,.047,(.003,.003,.002),steel,.0007)
for i in range(6):
    a=i*pi/3
    box('Tail groove',(.034*sin(a),-.065,.034*cos(a)),(.009,.015,.003),rub,.001,(0,a,0))
cyl('Thumb switch seat',(0,.032,.032),.012,.006,och,'Z',.002)
cyl('Switch',(0,.032,.036),.009,.005,rub,'Z',.001)
for i in [-1,0,1]:box('Ridge',(0,.032+i*.003,.039),(.012,.0013,.0012),alloy,.0004)
for x in [-.009,.009]:box('Lanyard mount',(x,-.09,0),(.004,.017,.008),alloy,.001)
cyl('Lanyard pin',(0,-.096,0),.002,.022,steel,'X',.0005)
if wear:
    for y,r,minor,m in [(.202,.049,.005,rub),(.205,.046,.002,steel),(.203,.038,.002,alloy),(.202,.022,.001,steel),(.203,.013,.002,alloy)]:
        b.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=minor,major_segments=64,minor_segments=10,location=(0,y,0))
        finish('Retainer',m,0,(pi/2,0,0))
    barrel('Emitter',.203,.011,.0015,mint,.0006)
    for k in range(6):
        a=(k+.5)*pi/3
        box('Impact guard',(.051*sin(a),.198,.051*cos(a)),(.014,.028,.009),ink,.0018,(0,a,0))
        cyl('Guard bolt',(.051*sin(a),.212,.051*cos(a)),.003,.003,steel,'Y',.0003,6)
    for y in [-.059,.023]:
        barrel('Grip ferrule',y,.033,.006,alloy,.0008)
    for a in [-1.86,-1.26]:
        for y in [.073,.123]:
            cyl('Collar pin',(.045*sin(a),y,.045*cos(a)),.0024,.004,steel,'Z',.0002,6).rotation_euler=(0,a,0)
    box('Equipment ID bed',(-.044,.097,0),(.004,.043,.018),alloy,.0006)
    plaque((-.0461,.097,0),.038,.016,(0,-1,0),(0,0,1))
    for i in range(10):
        a=2*pi*i/10
        box('Grip spine',(.031*sin(a),-.018,.031*cos(a)),(.005,.075,.003),rub,.0008,(0,a,0))
    for x in [-.014,.014]:
        box('Switch guard',(x,.033,.034),(.004,.019,.012),alloy,.001)
lamp=join(list(col.objects),'P01_Lamp_Grip')
view=((-0.39,.39,.32),(0,.055,0),.365,studio)
