# Preserve the central hatch and route. Service runs follow framing and land at the manifold.
for s in (-1,1):
    for i in range(3):
        z=.33+i*.13
        r=(.046,.032,.045)[i]
        pipe('Return line',(s*1.055,-2.82,z),(s*1.055,.85,z),r,(steel,rub,alloy)[i])
        for y in [-2.63,-1.07,-.76,.62]:
            cyl('Union',(s*1.055,y,z),r+.013,.076,och if i==1 else alloy,'Y',.005,12)
        pipe('End return',(s*1.055,.85,z),(s*1.055,1.43,z+.17),r,alloy)
    for y in [-2.62,-1.08,.60]:
        box('Strut',(s*1.006,y,.436),(.044,.076,.58),ink,.009)
        for z in [.19,.69]:
            cyl('Fixing',(s*.977,y,z),.025,.035,steel,'X',.003,6)
    for z in [.76,.82]:
        cyl('Conduit',(s*1.13,-.95,z),.021,4.0,rub,'Y',.003,12)
    for y in [-2.54,-2.16,-1.78,-1.4,-.58,-.2,.18,.44]:
        for z in [.92,1.73]:
            cyl('Glazing bolt',(s*1.163,y,z),.017,.015,steel,'X',.002,6)
    for z in [1.02,1.61]:
        for y in [-1,-.81,.62]:
            stud(s*1.185,y-.052,z,.026)
    for y in [-1.54,.22]:
        for i in range(6):
            box('Cage',(.81*s,y-.445+i*.178,2.075),(.138,.014,.017),alloy,.003)
        for x in [.753,.867]:
            cyl('Cage rail',(s*x,y,2.079),.008,.986,ink,'Y',.001,8)
    # Anti-slip anchor strips outside the trunk.
    for i in range(5):
        y=-.483+i*.245
        for x in [.57,.925]:
            cyl('Deck bolt',(s*x,y,.036 if x<.6 else .001),.017,.007,steel,'Z',.001,8)
    for j in range(3):
        x=s*(.692+j*.105)
        box('Drain',(x,0,.004),(.078,1.16,.01),ink,.004)
        for i in range(11):
            box('Drain slot',(x,-.50+.100*i,.009),(.053,.044,.006),rub,.002)
    for y in [-.85,-1.48,-2.11,-2.74]:
        box('Deck joint',(0,y,.001),(.98,.018,.004),rub,.001)
        for x in [.437,.263]:
            cyl('Flush fitting',(s*x,y+.034,.003),.012,.005,steel,'Z',0,8)
    for i in range(5):
        # Short worn black markings along the approach rim.
        box('Caution stripe',(s*(.227+.07*i),-.551,.036),(.034,.086,.003),ink,.0006,(0,0,-.32))
    box('Hatch frame',(s*.885,1.363,1.105),(.112,.105,2.135),alloy,.012)
    for z in [.31,.75,1.25,1.8]:
        stud(s*.884,1.308,z,.029)
    box('View port seal',(-.861,-1.61+.46*s,.005),(.698,.052,.012),ink,.002)
    # A warm fixture inside a cage on each forward upright.
    box('Task lamp foot',(s*.927,1.202,1.701),(.17,.146,.366),ink,.021)
    cyl('Task light',(s*.927,1.103,1.701),.053,.245,amber,'Z',.01,20)
    for z in [1.56,1.845]:
        cyl('Cap',(s*.927,1.103,z),.082,.062,alloy,'Z',.006,16)
    for i in range(6):
        a=pi*i/5
        cyl('Lamp guard',(s*.927+.07*cos(a),1.103-.07*sin(a),1.701),.006,.26,ink,'Z',0,8)
# Service plates and isolation valves.
for j in range(4):
    x=-.76+j*.122
    for z in [.43,.68,1.36,1.47]:
        cyl('Hose crimp',(x,1.09,z),.046,.069,och if z==1.36 else steel,'Z',.004,12)
    pipe('Outlet',(x,1.09,1.48),(x,1.32,1.89),.033,rub)
    pipe('Bend',(x,1.32,1.89),(x,1.46,1.89),.033,steel)
for z in [.74,1.27]:
    box('Pipe bracket',(-.574,1.04,z),(.51,.022,.049),alloy,.005)
    for x in [-.79,-.366]:stud(x,1.028,z,.016)
box('Access door',(.31,1.32,.468),(.933,.182,.534),alloy,.035)
for i in range(6):box('Louver',(.226,1.212,.317+i*.051),(.593,.05,.022),ink,.005,(.34,0,0))
for x in [-.08,.692]:
    for z in [.275,.668,.882,1.534]:
        stud(x,1.218 if z<.8 else 1.05,z,.023)
for x in [.572,.627]:
    box('Catch',(x,1.192,.458),(.033,.06,.16),steel,.005)
for x in [.025,.117,.209,.301,.393,.485,.577]:
    box('Vent', (x,1.165,1.668),(.052,.16,.017),rub,.004)
plaque((.327,1.408,1.884),.34,.177,(1,0,0),(0,0,1))
for y in [-2.6,-1.9,-1.2,-.5,.2,.9]:
    box('Roof brace',(0,y,2.12),(.84,.032,.042),steel,.004)
for x in [-.28,-.14,0,.14,.28]:
    cyl('Overhead line',(x,-1.1,2.135),.043,5.07,alloy if x else och,'Y',.004,16)
