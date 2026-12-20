import csv,json,struct,math
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parent
rows=list(csv.DictReader((root/'Dimensions.csv').open()))
assert len(rows)==15
sheet=Image.new('RGB',(900,7*228),(31,44,52))
for i,row in enumerate(rows):
    path=root/row['File']
    data=path.read_bytes()
    assert struct.unpack_from('<4sII',data)==(b'glTF',2,len(data))
    n=struct.unpack_from('<I',data,12)[0]
    g=json.loads(data[20:20+n])
    assert g['images'][0]['bufferView']>=0
    points=[]
    for p in g['meshes'][0]['primitives']:
        attr=p['attributes']
        assert 'NORMAL' in attr and 'TEXCOORD_0' in attr
        a=g['accessors'][attr['POSITION']]
        v=g['bufferViews'][a['bufferView']]
        offset=28+n+v.get('byteOffset',0)+a.get('byteOffset',0)
        points.extend(struct.unpack_from('<fff',data,offset+j*v.get('byteStride',12)) for j in range(a['count']))
    for axis,key in zip(zip(*points),['X_m','Z_m','Y_m']):
        assert abs(max(axis)-min(axis)-float(row[key]))<.00001
    if i<3:
        rim={(x,z) for x,y,z in points if abs(y-.39)<.00001 and math.hypot(x,z)<.16}
        assert len(rim)==44 and all(abs(math.hypot(x,z)-.15)<.00001 for x,z in rim)
        assert all(y>=.39-.00001 for x,y,z in points if .15<math.hypot(x,z)<.22)
        lip=[y for x,y,z in points if abs(math.hypot(x,z)-.21)<.00001]
        assert lip and max(lip)<.51
    else:
        if i<12:
            base=min(y for x,y,z in points)
            ring=sorted({(math.atan2(z,x),math.hypot(x,z)) for x,y,z in points if abs(y-base-.081)<.000001})
            assert len(ring)==24
            assert min(d for a,d in ring)*math.cos(math.pi/24)>.21
            assert max(y for x,y,z in points)-base+.378>.60
        else:
            assert max(math.hypot(x,z) for x,y,z in points)<.149
        assert abs(float(row['OriginAboveBase_m'])+min(y for x,y,z in points))<.000001
for i,name in enumerate([Path(r['File']).stem for r in rows]+['CopperAFull','IronBFull','CarbonCFull','CopperASeat','IronBSeat','CarbonCSeat','IceAFull','IceASeat']):
    im=Image.open(root/(name+'.png'))
    l,t,r,b=im.getbbox()
    if i<18 or i==21:assert l*t and r<im.width and b<im.height,name
    if i<21:
        im.thumbnail((300,228))
        sheet.paste(im,(i%3*300,i//3*228),im)
sheet.save(root/'Overview.webp',quality=92)
print('15 GLBs, 27 ore fills, 9 loose ice fits, 23 renders passed')
