"""Check the live report in a temporary Chrome profile."""
import os,tempfile,subprocess,urllib.request,time,json,base64,struct,socket
from pathlib import Path
root=Path(__file__).resolve().parent
import sys
desk='--desk' in sys.argv
base='http://127.0.0.1:48732/reports/05/' if desk else 'http://127.0.0.1:49205/Reports/Step-05/'
assets=base+'Reports/Step-05/' if desk else base
for p in root.glob('*.wav'):
    assert urllib.request.urlopen(assets+p.name).read()==p.read_bytes()
test="""(async()=>{
 for(let i=0;i<200&&document.readyState!=='complete';i++)await new Promise(r=>setTimeout(r,50))
 const player=document.getElementById('listen')
 let count=0
 for(const mixed of [true,false]){
  document.getElementById('bed').checked=mixed
  for(const a of document.querySelectorAll('#bank a')){
   a.click()
   await player.play()
   for(let i=0;i<100&&!player.currentTime;i++)await new Promise(r=>setTimeout(r,10))
   if(!player.currentTime||player.error||!player.duration)throw Error(player.src+' '+player.error)
   if(mixed?!player.src.endsWith('/Reports/Step-05/'+a.dataset.mix):player.src!==a.href)throw Error('wrong file')
   count++
   document.getElementById('silence').click()
  }
 }
 return count
})()"""
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
    proc=subprocess.Popen([os.environ['ProgramFiles']+'/Google/Chrome/Application/chrome.exe','--headless','--mute-audio','--disable-gpu','--no-first-run','--disable-background-networking','--user-data-dir='+folder,'--autoplay-policy=no-user-gesture-required','--remote-debugging-port=0',base+('#voices' if desk else 'index.html#voices')],stderr=subprocess.DEVNULL)
    try:
        path=Path(folder)/'DevToolsActivePort'
        for i in range(100):
            if path.exists():break
            time.sleep(.05)
        port=int(path.read_text().splitlines()[0])
        time.sleep(1)
        pages=json.load(urllib.request.urlopen(f'http://127.0.0.1:{port}/json'))
        page=next(p for p in pages if p['url'].startswith(base))
        with socket.create_connection(('127.0.0.1',port),60) as sock:
            endpoint=page['webSocketDebuggerUrl'].split(str(port),1)[1]
            key=base64.b64encode(os.urandom(16)).decode()
            sock.sendall(f'GET {endpoint} HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\r\n'.encode())
            stream=sock.makefile('rb')
            assert b'101' in stream.readline()
            while stream.readline().strip():pass
            msg=json.dumps(dict(id=1,method='Runtime.evaluate',params=dict(expression=test,awaitPromise=True,returnByValue=True))).encode()
            mask=os.urandom(4)
            sock.sendall(b'\x81\xfe'+struct.pack('>H',len(msg))+mask+bytes(v^mask[i%4] for i,v in enumerate(msg)))
            size=stream.read(2)[1]&127
            if size==126:size=int.from_bytes(stream.read(2),'big')
            data=json.loads(stream.read(size))
            print(data)
            assert data['result']['result']['value']==80
    finally:
        proc.terminate()
        proc.wait()
