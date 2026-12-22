"""Offline Panel Meter art. Run with python -B from the workspace."""
from pathlib import Path
from math import radians, sin, cos
import sys
from PIL import Image, ImageDraw, ImageChops, ImageFilter, ImageFont

out = Path(__file__).resolve().parent
art = out.parents[1]
studio = art/'Cabin/TerminalStudies'
sys.path.insert(0, str(studio))
import Studies as g

carry = art/'Carryover'
g.family = 'A'
g.abc = 0
states = [
    ('Cruise', 148, 45, 0, (100, 78, 65), (0,0,0)),
    ('Low', 50, 64, -1, (32, 21, 29), (1,1,1)),
    ('Frost', 20, 74, -3, (18, 0, 0), (1,2,2)),
    ('Recovery', 92, 73, 2, (9, 67, 57), (2,0,0)),
]
labels = ('HEALTH','FOOD','WATER')

def arc(x,y,rx,ry,w,value,ink):
    if value:
        angles = [radians(153+234*value*j/120) for j in range(121)]
        g.line([(x+rx*cos(a),y+ry*sin(a)) for a in angles],w,ink)

def symbol(i,x,y,s,ink):
    def path(points):
        g.line([(x+a*s,y+b*s) for a,b in points],2.3*s,ink)
    if i==0:
        path([(-10,0),(-5,0),(-2,-8),(2,8),(5,0),(10,0)])
    elif i==1:
        path([(-10,0),(-6,7),(6,7),(10,0),(-10,0)])
        for a in (-4,2):
            path([(a,-4),(a+2,-8)])
    else:
        path([(0,-10),(-6,0),(-6,5),(-3,8),(3,8),(6,5),(6,0),(0,-10)])

def mark(i,state):
    # Transparent apertures in the reverse indicator keep the symbol readable.
    g.start(96,72)
    if state==2:
        g.box(4,2,88,68,248)
    symbol(i,48,36,2.8,0 if state==2 else 201 if not state else 248)
    if state==1:
        for x in (5,85):
            g.box(x,9,6,54,248)
    return g.im.resize((96,72),Image.Resampling.LANCZOS)

def white(mask):
    plate = Image.new('RGBA',mask.size,'white')
    plate.putalpha(mask)
    return plate

def meter(x,y,text,h,width,ink=248,reverse=False):
    g.text(x,y,text,h,width,ink,'c',reverse)

def face(row,wrist):
    name,air,cap,trend,values,alerts = row
    cold = cap>=73
    warn = {50:'O2 LOW',20:'CRITICAL'}.get(air,'')
    g.start(*( (1280,720) if wrist else (1024,380) ))
    if wrist:
        tank = (267,351,202,181,16)
        meter(267,226,'O2',41,90,201)
        meter(239,295,f'{air:03}',92,265)
        meter(414,339,'L',48,48,201)
        meter(267,460,'24.8 L/MIN',41,396,201)
        meter(267,572,warn or 'SUIT 07',52,420,248 if warn else 134,air<=20)
        g.thermometer(435,148,4.3,cap,trend)
        if cold: meter(617,605,'COLD',40,160)
    else:
        tank = (208,237,113,114,9)
        meter(208,172,'O2',27,76,201)
        meter(191,219,f'{air:03}',44,131)
        g.text(264,237,'L',26,32,201)
        g.thermometer(338,108,2,cap,trend)
        if warn: meter(208,41,warn,28,218,248,air<=20)
        if cold: meter(436,41,'COLD',28,148)
    arc(*tank,1,62)
    arc(*tank,air/200,248)
    stamps = []
    for i,(value,stage) in enumerate(zip(values,alerts)):
        if wrist:
            x,y,r = 871,223+188*i,82
            meter(1100,y-47,labels[i],42,250,201)
            if stage: meter(1100,y+15,'LOW' if stage==1 else ('DANGER','EMPTY','EMPTY')[i],37,237,248,stage==2)
        else:
            x,y,r = 603+161*i,229,65
            meter(x,289,labels[i],24,137,248 if stage else 201,stage==2)
            if stage: meter(x,47,'LOW' if stage==1 else ('DANGER','EMPTY','EMPTY')[i],23,135)
        arc(x,y,r,r,10,1,76)
        arc(x,y,r,r,10,value/100,248)
        meter(x,y-10,str(value),44 if wrist else 34,r*1.65)
        stamps.append((i,stage,x,y-(41 if wrist else 35),56 if wrist else 44))
    mask = g.im.resize((g.W,g.H),Image.Resampling.LANCZOS)
    for i,stage,x,y,w in stamps:
        h = w*3//4
        mask.paste(marks[i,stage].resize((w,h),Image.Resampling.LANCZOS),(x-w//2,y-h//2))
    if wrist:
        header = Image.open(art/'Expedition/Displays/Sharp/Vitals.png').getchannel('A')
        mask = ImageChops.lighter(mask,header)
    return mask

def phosphor(mask):
    glow = mask.filter(ImageFilter.GaussianBlur(4)).point(lambda x:x*.44)
    bright = ImageChops.add(mask,glow)
    raster = Image.new('L',(1,mask.height))
    raster.putdata([round(243+12*cos(y*1.57)) for y in range(mask.height)])
    alpha = ImageChops.multiply(bright,raster.resize(mask.size,Image.Resampling.NEAREST))
    return Image.merge('RGBA',tuple(mask.point(lambda x:a+(b-a)*(x/255)**1.5)
        for a,b in ((48,158),(203,255),(91,158)))+(alpha,))

def bend(layer):
    # Same inverse projection as the approved Glass.py study.
    def sample(x,y):
        return (640+(x-640)*(1+.041*((y-360)/360)**2),
                360+(y-360)*(1+.084*((x-640)/640)**2))
    mesh = [((x,y,x+16,y+16),sample(x,y)+sample(x,y+16)+sample(x+16,y+16)+sample(x+16,y))
            for x in range(0,1280,16) for y in range(0,720,16)]
    return layer.transform(layer.size,Image.Transform.MESH,mesh,Image.Resampling.BICUBIC)

def scene(visor,frost):
    size = (1280,720)
    def fit(path,extent=size):
        return Image.open(path).convert('RGBA').resize(extent,Image.Resampling.LANCZOS)
    glass = carry/'P01-Final/Glass'
    pane = fit(glass/'Scuffs.png')
    if frost: pane.alpha_composite(fit(carry/'Instruments/PNG/Frost-Rime.png'))
    pane.alpha_composite(fit(studio/'Instruments/Trace.png',(320,48)),(480,5))
    # Feathered backing behind the marks.
    shade = Image.new('RGBA',size)
    ImageDraw.Draw(shade).rounded_rectangle((42,535,539,715),48,(0,10,12,214))
    pane.alpha_composite(shade.filter(ImageFilter.GaussianBlur(18)))
    pane.alpha_composite(visor.resize((512,190),Image.Resampling.LANCZOS),(24,530))
    result = fit(studio/'Instruments/Water.png')
    result.alpha_composite(bend(pane))
    result.alpha_composite(fit(glass/'Seal.png'))
    return result.convert('RGB')

if __name__=='__main__':
    (out/'Masks').mkdir(exist_ok=True)
    marks = {}
    for i,label in enumerate(labels):
        for stage,suffix in enumerate(('Normal','Low','Critical')):
            marks[i,stage] = mark(i,stage)
            white(marks[i,stage]).save(out/'Masks'/f'{label.title()}-{suffix}.png')
    sheet = Image.new('RGB',(1120,1090),'#101819')
    pen = ImageDraw.Draw(sheet)
    font = carry/'Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf'
    def title(x,y,t,h=18,color='#edbd7c'):
        pen.text((x,y),t,font=ImageFont.truetype(str(font),h),fill=color)
    title(36,22,'ER 07    /    VITALS',29,'#e6eee8')
    title(206,79,'CURVED VISOR    /    720p')
    title(756,79,'FLAT WRIST    /    320 x 192')
    for j,row in enumerate(states):
        y = 122+239*j
        title(36,y+87,row[0].upper(),21,'#e6eee8')
        title(36,y+122,('Steady','Low stores','Cooling','Warming')[j],16,'#95b6ac')
        wrist = Image.new('RGBA',(1280,768),'#04120a')
        wrist.alpha_composite(phosphor(face(row,True)),(0,24))
        wrist = wrist.convert('RGB')
        view = scene(phosphor(face(row,False)),j>=2)
        sheet.paste(view.crop((18,488,548,712)),(206,y))
        sheet.paste(wrist.resize((320,192),Image.Resampling.LANCZOS),(756,y+16))
        if j==2:
            view.save(out/'Frost-Visor.png')
            wrist.resize((960,576),Image.Resampling.LANCZOS).save(out/'Frost-Wrist.png')
    sheet.save(out/'Comparison.png')
