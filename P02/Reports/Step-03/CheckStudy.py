"""Render the local design study and test its illustrative transitions, offline."""
from pathlib import Path
from tempfile import TemporaryDirectory
import base64,subprocess,re,threading
from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
root=Path(__file__).resolve().parent
out=root.parents[1]/'Art/Equipment/Inventory'
with TemporaryDirectory(dir=root) as t:
 file=Path(t)/'test.html'
 source=(root/'index.html').read_text(encoding='utf8')
 file.write_text('<base href="'+root.as_uri()+'/">'+source.replace('<script defer src="../feedback.js"></script>','')+"""
<script>
window.addEventListener('load',()=>setTimeout(()=>{
const results=[];
const ck=ok=>{if(!ok)throw Error('case '+results.length);results.push(true)};
try{
const imgs=[];
ck(ready);
for(const scene of ['normal','packed','conflict','wet','belt','assign']){
 pad=false;init(scene);imgs.push(cv.toDataURL('image/png'));
 ck(load(false)+load(true)===10);
}
init('normal');ck(load(true)===10&&free('locker')===44);
const physical=()=>JSON.stringify(items.map(({a,x,y,v})=>[a,x,y,v]));
const atSlot=a=>hit(fixed[a][0]+8,fixed[a][1]+8);
const act=(i,s)=>{
 const [x,y]=rect(i); actions(i,x+8,y+8);
 const labels=menu.actions.map(([label])=>label);
 ck(!labels.includes('Remove from belt'));
 if(i.a==='hand')ck(labels.includes('Put on belt')&&labels.includes('Stow')&&!labels.includes('Equip'));
 if(belt(i.a))ck(labels.includes('Equip')&&labels.includes('Stow')&&!labels.includes('Put on belt'));
 menu.j=labels.indexOf(s);ck(menu.j>=0);key('Enter')
};
ck(!('left' in fixed));
const initial=physical();
choice='one';drawBelt();ck(physical()===initial);
transfer(items[1],'suit');ck(free('suit')===18&&load(false)===1);
transfer(items[1],'one');ck(free('suit')===20&&load(false)===1&&atSlot('one')===items[1]);
choice='one';drawBelt();ck(!atSlot('one')&&atSlot('hand')===items[1]);
transfer(items[2],'two');choice='two';drawBelt();ck(atSlot('two')===items[1]&&atSlot('hand')===items[2]&&load(false)===2&&free('suit')===20);
transfer(items[0],'mounted');ck(items[8].a==='locker'&&items[8].v===96&&items[0].v===120);
init('wet');equip(items[0]);ck(items[0].a==='suit'&&note.includes('DRY'));
init('conflict');ck(why(drag,target)==='Space occupied');cancel();ck(items[1].a==='locker');
init('normal');actions(items[1],100,100);key('Enter');ck(inspect===items[1]);key('Escape');ck(!inspect);
init('normal');act(items[1],'Put on belt');ck(assigning===items[1]&&radial);
key('ArrowLeft');key('Enter');ck(atSlot('one')===items[1]&&load(true)===9&&free('locker')===46);
init('assign');const before=physical();key('Escape');ck(physical()===before&&!assigning);
init('assign');const src=rect(items[1]);drawBelt();ck(atSlot('one')===items[1]&&hit(src[0]+8,src[1]+8)===items[2]&&load(true)===9);
init('packed');ck(free('suit')===8&&!atSlot('two'));
act(items[2],'Put on belt');key('ArrowRight');key('Enter');
ck(atSlot('two')===items[2]&&!atSlot('hand')&&load(false)===10);
act(items[1],'Equip');ck(atSlot('hand')===items[1]&&!atSlot('one'));
act(items[2],'Equip');ck(atSlot('hand')===items[2]&&atSlot('two')===items[1]);
act(items[2],'Stow');ck(items[2].a==='suit'&&!atSlot('hand')&&free('suit')===6);
act(items[1],'Stow');ck(items[1].a==='suit'&&!atSlot('two')&&free('suit')===4&&load(false)===10);
for(const [side,arrow] of [['one','ArrowLeft'],['two','ArrowRight']]){
 init('normal');transfer(items[1],'hand');
 for(let n=0;n<20;n++)items.push({a:'suit',k:'food',x:n%5,y:Math.floor(n/5)});
 const saved=physical(),mass=load(false);
 const release=()=>cv.onkeyup({key:'x'});
 key('x');release();ck(physical()===saved);
 key('x');key(arrow);key('Escape');release();ck(physical()===saved);
 key('x');key(arrow);release();ck(!occupant('hand')&&occupant(side)===items[1]&&load(false)===mass);
 key('x');key(arrow);release();ck(occupant('hand')===items[1]&&!occupant(side)&&free('suit')===0);
 transfer(items[2],side);key('x');key(arrow);release();ck(occupant('hand')===items[2]&&occupant(side)===items[1]&&free('suit')===0);
 init('normal');const empty=physical();key('x');key(arrow);release();ck(physical()===empty);
}
document.body.textContent='OK '+results.length+' '+imgs.join(' ');
}catch(e){document.body.textContent='FAIL '+e}
},80));
</script>""",encoding='utf8')
 class Demo(BaseHTTPRequestHandler):
  def log_message(self,*a):pass
  def do_GET(self):
   path=(root.parents[1]/self.path.lstrip('/')).resolve()
   if path==root/'index.html':path=file
   if not path.is_relative_to(root.parents[1]) or not path.is_file() or path.suffix not in ['.css','.jpg','.png','.webp','.js','.html','.wav']:return self.send_error(404)
   import mimetypes
   self.send_response(200);self.send_header('Content-Type',mimetypes.guess_type(path)[0]);self.end_headers();self.wfile.write(path.read_bytes())
 with ThreadingHTTPServer(('127.0.0.1',0),Demo) as server:
  threading.Thread(target=server.serve_forever,daemon=True).start()
  file.write_text(file.read_text(encoding='utf8').split('>',1)[1],encoding='utf8')
  proc=subprocess.run([r'C:\Program Files\Google\Chrome\Application\chrome.exe','--headless','--disable-gpu','--no-first-run','--disable-background-networking','--user-data-dir='+str(Path(t)/'profile'),'--dump-dom','--virtual-time-budget=1000',f'http://127.0.0.1:{server.server_port}/Reports/Step-03/index.html'],capture_output=True,timeout=35)
  server.shutdown()
 body=proc.stdout.decode('utf8','replace').split('<body>')[-1]
 assert body.startswith('OK '), (body[:240],proc.stderr[-400:])
 print(body[:6])
 for name,encoded in zip(['Locker','Packed','Conflict','Underwater','Belt','Assign'],re.findall(r'data:image/png;base64,([A-Za-z0-9+/=]+)',body),strict=True):
  (out/(name+'.png')).write_bytes(base64.b64decode(encoded))
