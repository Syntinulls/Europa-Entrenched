"""Rebuild a worn paint pass on the P01 exterior ID with Python and Pillow."""
import json, random, struct, io
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageFont

dst=Path(__file__).resolve().parent
src=dst.parents[1]/"P01-Final"/"Pod"
old=Image.open(src/"Plate.png").convert("RGB")
W,H=old.size
rng=random.Random(171227)
def noise(step):
    shape=(W//step,H//step)
    return list(Image.frombytes("L",shape,rng.randbytes(shape[0]*shape[1])).resize((W,H),Image.Resampling.BICUBIC).get_flattened_data())
broad,mid,pits,grain=[noise(i) for i in (48,11,3,1)]
ink=old.getchannel("R").point(lambda v:255 if v>115 else 0)
inside=ink.filter(ImageFilter.MinFilter(7))
edges=ImageChops.subtract(ink,inside)
# Clusters of tangential scratches extend from the plate through the marking.
tracks=Image.new("L",old.size)
draw=ImageDraw.Draw(tracks)
for x,y,dx,dy in [(11,161,120,-34),(133,221,85,-76),(201,31,129,57),(307,157,99,-23),(547,152,110,30),(628,80,99,-37),(668,213,136,-64),(896,135,104,10),(920,245,55,-81)]:
    for n in range(rng.randint(4,10)):
        u=rng.uniform(-.2,.5)
        v=u+rng.uniform(.14,.81)
        a,b=rng.gauss(0,5),rng.gauss(0,5)
        draw.line((x+dx*u+a,y+dy*u+b,x+dx*v+a,y+dy*v+b+rng.uniform(-3,3)),rng.randint(120,255),rng.choice([1,1,1,2,3]))
def clamp(f): return min(255,max(0,round(f)))
rgb=[]
lost=total=0
for i,((r,g,b),isink,edge,s) in enumerate(zip(old.get_flattened_data(),ink.get_flattened_data(),edges.get_flattened_data(),tracks.get_flattened_data())):
    x,y=i%W,i//W
    rim=max(0,1-min(x,W-1-x,y,H-1-y)/28)
    a,m,p,t=[(field[i]-127)/128 for field in (broad,mid,pits,grain)]
    score=.22*a+.39*m+.36*p+.24*t+.29*edge/255+.38*rim
    # Several spots where lifting gear scuffed the lettering.
    for cx,cy,radius in [(74,80,37),(164,159,25),(393,102,25),(599,75,25),(696,100,26),(851,207,25)]:
        score+=.42*max(0,1-((x-cx)**2+(y-cy)**2)/radius**2)
    wear=max(0,min(1,(score-.58)*6))
    wear=max(wear,min(1,s/230*(1+.48*t)))
    base=7*a+6*m+5*p+6*t-7*rim
    alloy=[v+base+max(0,s-168)*.45+max(0,score-.79)*64 for v in (39,48,53)]
    if isink:
        total+=1
        lost+=wear>.5
        rgb.append(tuple(clamp((c*(.896-.05*a-.045*m-.032*p)+t*10)*(1-wear)+d*wear) for c,d in zip((r,g,b),alloy)))
    else:
        rgb.append(tuple(clamp(v+(r-37)*.52) for v in alloy))
new=Image.new("RGB",old.size)
new.putdata(rgb)
new.save(dst/"Plate.png",optimize=True)
print("removed paint %",round(100*lost/total,2))
preview=Image.new("RGB",(1088,652),"#091116")
d=ImageDraw.Draw(preview)
font=ImageFont.truetype(str(dst.parents[1]/"Fonts/IBM-Plex-Mono/IBMPlexMono-Medium.ttf"),16)
for i,(picture,label) in enumerate([(old,"01   ORIGINAL"),(new,"02   CHIPPED PAINT")]):
    y=20+i*312
    d.text((32,y),label,font=font,fill="#c1d8d7")
    preview.paste(picture,(32,y+32))
preview.save(dst/"Compare.png")
# Replace a single image view and adjust later alignment. Preserve animation and geometry.
def unpack(data):
    assert data[:4]==b"glTF" and len(data)==struct.unpack_from("<I",data,8)[0]
    k=20+struct.unpack_from("<I",data,12)[0]
    return json.loads(data[20:k]), data[k+8:]
def part(doc,blob,i):
    view=doc["bufferViews"][i]
    k=view.get("byteOffset",0)
    return blob[k:k+view["byteLength"]]
original=(src/"Pod.glb").read_bytes()
doc,blob=unpack(original)
idx=next(v["bufferView"] for v in doc["images"] if v["name"]=="Plate")
assert Image.open(io.BytesIO(part(doc,blob,idx))).convert("RGB").tobytes()==old.tobytes()
view=doc["bufferViews"][idx]
k=view["byteOffset"]
n=view["byteLength"]
data=(dst/"Plate.png").read_bytes()
delta=len(data)-n
pad=(-delta)%4
# If the new PNG needs extra bytes for alignment, keep the old padding too.
blob=blob[:k]+data+b"\0"*pad+blob[k+n:]
doc["buffers"][0]["byteLength"]+=delta+pad
view["byteLength"]=len(data)
for v in doc["bufferViews"]:
    if v.get("byteOffset",0)>k:
        v["byteOffset"]+=delta+pad
def chunk(kind,data,pad):
    data+=pad*((-len(data))%4)
    return struct.pack("<I",len(data))+kind+data
payload=chunk(b"JSON",json.dumps(doc,separators=(",",":")).encode(),b" ")+chunk(b"BIN\0",blob,b"\0")
(dst/"Pod.glb").write_bytes(b"glTF"+struct.pack("<II",2,len(payload)+12)+payload)
a,b=unpack(original)
c,d=unpack((dst/"Pod.glb").read_bytes())
assert part(c,d,idx)==data
changed=[i for i in range(len(a["bufferViews"])) if part(a,b,i)!=part(c,d,i)]
assert changed==[idx]
assert all(a[key]==c[key] for key in a if key not in ("buffers","bufferViews"))
print("Changed buffer views",changed,"of",len(c["bufferViews"]))

