"""Diving bell with a single internally retracting HUD window. Loaded by diver.py."""
def helmet():
    # Profiles below are in millimetres, measured from the temple axle.
    def surface(name,rows,m,loop=True):
        n=len(rows[0])
        faces=[]
        for j in range(len(rows)-1):
            for i in range(n if loop else n-1):
                k=j*n+i;l=j*n+(i+1)%n
                faces.append((k,k+n,l+n,l))
        ob=mesh(name,[tuple(.001*t for t in p) for row in rows for p in row],faces,m)
        uv=ob.data.uv_layers.new()
        for f in ob.data.polygons:
            f.use_smooth=True
            for k in f.loop_indices:
                v=ob.data.vertices[ob.data.loops[k].vertex_index].co
                uv.data[k].uv=(.5+v.x*3+v.y*1.25,.5+v.z*3+v.y*1.2)
        return ob
    def power(v,n):return math.copysign(abs(v)**n,v)
    def profile(w,h,y,z=-15,n=.6):
        return [(w*power(cos(t),n),y,z+h*power(sin(t),n)) for t in [2*pi*i/64 for i in range(64)]]
    def arc(x,z,r):
        a=z/r
        return (x,-49+r*cos(a),-21+r*sin(a))
    def rim(name,outline,m):
        rows=[[arc(x,z,r) for x,_,z in profile(w,h,0,0,.42)] for w,h,r in outline]
        surface(name,rows,m)
    def pane(w,h,r,m):
        rows=[]
        for j in range(41):
            z=h*(j/20-1)
            width=w*(1-.985*abs(z/h)**4.76)**.21
            rows.append([arc(width*(i/16-1),z,r) for i in range(33)])
        surface('Optic',rows,m,False)

    begin('Helmet','Harness')
    # Continuous hard shell around a real opening, with a recessed rubber hood.
    surface('Bell',[profile(*p) for p in [(1,1,-198),(80,89,-175),(124,135,-126),
        (143,148,-67),(144,145,-14),(133,129,57),(119,113,100),(115,108,106),
        (108,101,106),(104,98,90)]],alloy)
    surface('Liner',[profile(*p) for p in [(107,101,95),(100,97,90),(92,92,79),
        (80,91,64),(74,91,47),(70,85,30),(52,72,16),(1,1,-20)]],rub)
    surface('Seal',[profile(*p) for p in [(125,119,83),(123,116,101),(117,111,109),
        (106,100,109),(102,98,103),(102,98,86)]],ink)
    for side in [-1,1]:
        for x,r,m in [(.135,.072,rub),(.145,.065,och),(.157,.050,steel),(.17,.039,ink)]:
            ring((side*x,-.049,-.021),r,.015,m,'X')
        for a in range(6):
            ring((side*.18,-.049+.03*cos(a*pi/3),-.021+.03*sin(a*pi/3)),.004,.005,steel,'X')
        ring((side*.181,-.049,-.021),.018,.008,alloy,'X')
        B((side*.126,.036,-.066),(.028,.071,.064),ink,.011)
        for j in range(4):B((side*.141,.03,-.085+j*.012),(.005,.042,.005),steel)
        ring((side*.079,.076,-.117),.024,.042,alloy,'Y')
        ring((side*.079,.1,-.117),.019,.01,rub,'Y')
        ring((side*.079,.106,-.117),.012,.006,steel,'Y')
    B((0,.08,-.132),(.107,.06,.039),alloy,.014)
    for j in range(-3,4):B((.011*j,.11,-.132),(.005,.005,.025),rub)
    # Deep, light-absorbing recess. No head mesh behind the lip.
    void=mat('Hood_shadow','010203',0,1)
    void.node_tree.nodes.get('Principled BSDF').inputs['Specular IOR Level'].default_value=0
    surface('Cavity',[profile(*p) for p in [(121,98,100),(100,94,95),
        (82,80,85),(67,65,75),(1,1,59)]],void)
    rim('Recess',[(134,101,186),(119,90,186),(108,81,171),(96,76,139)],rub)
    pane(115,89,165,void)
    # The crown wraps the swept arc. End walls close the guide channels.
    def housing(name,outline,a,b,m):
        rows=[]
        for j in range(49):
            theta=rad(a+(b-a)*j/48)
            rows.append([arc(x,theta*r,r) for x,r in outline])
        surface(name,rows,m)
        for row in (rows[0],rows[-1]):
            cap=mesh(name+' end',[tuple(t*.001 for t in p) for p in row],[tuple(range(len(row)))],ink)
            uv=cap.data.uv_layers.new()
            for i,(x,y,z) in enumerate(row):
                uv.data[i].uv=(.5+x*.003,.04+(math.hypot(y+49,z+21)-110)*.008)
    housing('Crown',[(-145,158),(-145,189),(-141,204),(-130,213),(-108,218),
        (108,218),(130,213),(141,204),(145,189),(145,158),(136,151),(133,207),
        (-133,207),(-136,151)],22,107,alloy)
    housing('Backstop',[(-134,115),(-134,171),(-122,200),(122,200),(134,171),(134,115)],105,120,ink)
    for side in [-1,1]:
        housing('Guide',[(side*x,r) for x,r in [(134,130),(149,138),(149,197),(144,213),(134,214)]],-28,80,ink)
        housing('Wear rail',[(side*x,r) for x,r in [(103,217),(105,221),(114,221),(116,215)]],29,103,rub)
        B((side*.146,.058,-.021),(.016,.194,.041),alloy,.006)
        B((side*.155,.058,-.021),(.006,.124,.009),rub,.002)
    rim('Fixed surround',[(146,112,210),(146,112,220),(141,106,224),
        (124,90,224),(120,86,221),(120,86,210),(146,112,210)],och)
    rim('Lip',[(125,91,221),(123,89,226),(116,83,226),(113,79,219),(113,79,208),(125,91,208)],ink)
    for side in [-1,1]:
        for a in [-.31,0,.31]:
            ring((side*.134,-.049+.225*cos(a),-.021+.225*sin(a)),.005,.006,steel,'Y')
    end()
    begin('Faceplate','Helmet')
    smoked=mat('HUD_tint','0a222c',.49,.19)
    pane(132,102,201,smoked)
    # Narrow lower edge travels with the glass into the crown.
    housing('Sill',[(-123,198),(-123,204),(123,204),(123,198)],-28,-26,steel)
    end()
