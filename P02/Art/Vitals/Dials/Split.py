"""Director placement, 22 December. Render both corners at actual size."""
import Plates as p
from PIL import Image,ImageDraw,ImageFilter
p.marks={(i,j):p.mark(i,j) for i in range(3) for j in range(3)}
def draw(n):
    size=(1280,720)
    def fit(path,extent=size):
        return Image.open(path).convert('RGBA').resize(extent,Image.Resampling.LANCZOS)
    glass=p.carry/'P01-Final/Glass'
    layer=fit(glass/'Scuffs.png')
    if n>=2:layer.alpha_composite(fit(p.carry/'Instruments/PNG/Frost-Rime.png'))
    layer.alpha_composite(fit(p.studio/'Instruments/Trace.png',(320,48)),(480,5))
    shade=Image.new('RGBA',size)
    for x in (42,984):
        ImageDraw.Draw(shade).rounded_rectangle((x,535,x+254,715),48,(0,10,12,214))
    layer.alpha_composite(shade.filter(ImageFilter.GaussianBlur(18)))
    plate=p.phosphor(p.face(p.states[n],False)).resize((512,190),Image.Resampling.LANCZOS)
    layer.alpha_composite(plate.crop((0,0,260,190)),(24,530))
    layer.alpha_composite(plate.crop((260,0,512,190)),(992,530))
    result=fit(p.studio/'Instruments/Water.png')
    result.alpha_composite(p.bend(layer))
    result.alpha_composite(fit(glass/'Seal.png'))
    return result.convert('RGB')
sheet=Image.new('RGB',(1280,896))
for i in range(4):
    view=draw(i)
    sheet.paste(view.crop((0,496,1280,720)),(0,224*i))
    if i==2:view.save(p.out/'SplitFrost.png')
sheet.save(p.out/'Split.png')
