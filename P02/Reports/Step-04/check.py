"""Exercise the served report in isolated Chrome profiles. No feedback submission."""
import sys,subprocess,tempfile,threading,re,base64,csv,hashlib
from pathlib import Path
here=Path(__file__).resolve().parent
art=here.parents[1]/'Art/Expedition'
for row in csv.DictReader((art/'Import.csv').open()):
    data=(art/row['File']).read_bytes()
    assert len(data)==int(row['Bytes']) and hashlib.sha256(data).hexdigest().upper()==row['SHA256']
sys.path.insert(0,str(here.parent))
sys.argv=['check','4']
import review as r
test=b"""
window.addEventListener('load',()=>setTimeout(()=>{
 let n=0;
 function check(v){if(!v)throw Error('check '+n);n++}
 try{
 const frames=Array.from(document.querySelectorAll('iframe'),f=>f.contentDocument);
 check(frames.length===2);
 for(const doc of [document,...frames]){
  check(doc.images.length>5);
  for(const im of doc.images)check(im.complete&&im.naturalWidth);
  check(doc.documentElement.scrollWidth<=doc.documentElement.clientWidth+1);
 }
 check(document.querySelectorAll('textarea').length===8);
 check(frames[1].querySelectorAll('#views button').length===8);
 check(frames[0].querySelector('dialog'));
 const b=scope.getBoundingClientRect();
 check(Math.abs((b.left+b.right)/2-innerWidth/2)<10);
 check(Math.abs(b.width/b.height-16/9)<.01);
 for(const rock of [source,loose]){
  const positions=Array.from({length:101},(_,i)=>front(rock===source,i/100));
  check(positions.every((p,i)=>!i||p>positions[i-1]));
  const w=rock===source?464:396,h=w*rock.naturalHeight/rock.naturalWidth;
  fx.clearRect(0,0,1280,720);
  fx.drawImage(rock,640-w/2,(rock===source?360:322)-h/2,w,h);
  check(fx.getImageData(640,360,1,1).data[3]>200);
 }
 byId('reset').click();draw(160);
 const handle=ctx.getImageData(1140,568,1,1).data.join();
 begin();advance(1);check(progress===.5);
 stop();advance(.1);check(progress>0&&progress<.5);
 begin();advance(.3);draw(160);const shot=scope.toDataURL();
 check(handle===ctx.getImageData(1140,568,1,1).data.join());
 const row=Math.floor(front(false,progress));
 const edge=fx.getImageData(400,row,480,1).data;
 check(edge.some((v,i)=>i%4===3&&v>180));
 check(edge.every((v,i)=>i%4!==3||v<=masks.get(loose)[row*480*4+i]));
 advance(2);check(known&&identified&&!held);
 byId('large').click();check(known&&!identified&&flash===.24);
 begin();check(!held);
 byId('reset').click();byId('take').click();check(taken&&!known&&large);
 byId('small').click();begin();advance(2);check(known);
 byId('reset').click();byId('large').click();begin();advance(3.9);check(!known);advance(.11);check(known);
 document.body.textContent='PASS '+n+' '+shot;
 }catch(e){document.body.textContent='ERROR '+e+' '+n}
},350))
"""
class Check(r.Handler):
    def send(self,code,data,mime='application/json'):
        if self.path.endswith('/study.js'):data+=test
        super().send(code,data,mime)
with r.ThreadingHTTPServer(('127.0.0.1',0),Check) as server:
    r.HOST='127.0.0.1:'+str(server.server_port)
    threading.Thread(target=server.serve_forever,daemon=True).start()
    for w,h in [(1280,720),(1920,1080),(390,844)]:
        with tempfile.TemporaryDirectory() as tmp:
            proc=subprocess.run([r'C:\Program Files\Google\Chrome\Application\chrome.exe','--headless','--disable-gpu','--no-first-run','--disable-background-networking','--user-data-dir='+tmp,'--dump-dom',f'--window-size={w},{h}','--virtual-time-budget=3000','http://'+r.HOST+r.PATH],capture_output=True,timeout=50)
            result=proc.stdout.split(b'<body>')[-1]
            print(w,result[:55])
            assert result.startswith(b'PASS'),proc.stderr[-200:]
            if w==1280:
                (here/'Scan.png').write_bytes(base64.b64decode(result.split(b'base64,')[1].split(b'<')[0]))
    server.shutdown()
