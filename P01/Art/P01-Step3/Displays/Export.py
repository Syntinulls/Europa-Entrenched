"""Export unlit display layers. Keep live text and CRT treatment separate."""
from pathlib import Path
import re,subprocess,tempfile
from PIL import Image,ImageChops
out=Path(__file__).resolve().parent
src=out.parents[1]/'Instruments'
assets=[src/('Trace-'+s+'.svg') for s in ['Rail','Peak']]+sorted((src/'Interaction').glob('*.svg'))+[src/'Dials/Alert.svg']
with tempfile.TemporaryDirectory() as folder:
    root=Path(folder)
    markup=''
    cuts=[]
    for i,p in enumerate(assets):
        doc=p.read_text(encoding='utf8')
        if 'Trace' in p.name:
            doc=re.sub('<defs>.*?</defs><g mask=.*?>','<g>',doc,flags=re.S)
        w,h=map(int,re.search('width="([0-9]+)" height="([0-9]+)"',doc).groups())
        cuts.append((p.stem,(0,144*i,w,144*i+h)))
        markup+=f'<div style="height:144px">{doc}</div>'
    page=root/'plates.html'
    page.write_text('<!doctype html><body style="margin:0;overflow:hidden">'+markup,encoding='utf8')
    subprocess.run([r'C:/Program Files/Google/Chrome/Application/chrome.exe','--headless','--disable-gpu','--no-first-run','--disable-background-networking','--no-default-browser-check','--user-data-dir='+str(root/'profile'),'--default-background-color=00000000','--window-size=700,1200','--screenshot='+str(root/'all.png'),page.as_uri()],check=True,timeout=35)
    sheet=Image.open(root/'all.png').convert('RGBA')
    for name,box in cuts:
        part=sheet.crop(box)
        a=part.getchannel('A')
        assert a.getextrema()==(0,255),name
        if name=='Trace-Peak':
            diff=ImageChops.difference(a,a.transpose(Image.Transpose.FLIP_LEFT_RIGHT))
            print('Mirror alpha mean error',sum(diff.getdata())/(part.width*part.height))
            assert sum(diff.getdata())<part.width*part.height*2
        part.save(out/(name+'.png'))
        print(name,part.size,a.getbbox())
