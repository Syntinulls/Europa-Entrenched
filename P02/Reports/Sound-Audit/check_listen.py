import subprocess, tempfile, threading
import listen

done = threading.Event()
class Test(listen.Handler):
    def log_message(self,*args):
        pass

    def do_GET(self):
        if self.path=='/':
            script = """<script>
            (async()=>{
              const ctx=new AudioContext();
              for(let i=0;i<100 && document.querySelectorAll('audio').length<60;i++)
                await new Promise(r=>setTimeout(r,50));
              const players=[...document.querySelectorAll('audio')];
              if(players.length!==60 || new Set(players.map(p=>p.src)).size!==60) return;
              for(const p of players){
                const buffer=await ctx.decodeAudioData(await (await fetch(p.src)).arrayBuffer());
                if(!buffer.duration) return;
                p.muted=true;
                await p.play();
                p.pause();
              }
              const boxes=document.querySelectorAll('textarea');
              if(boxes.length!==15) return;
              const target = document.querySelector('input[value*="+"]');
              if(!target) return;
              if(location.hash==='#reload'){
                if(boxes[1].value==='Soft click — no buzz' && target.checked) await fetch('/pass');
                return;
              }
              if(document.querySelectorAll(':checked').length !== EXPECTED) return;
              target.click();
              boxes[1].value='Soft click — no buzz';
              boxes[1].dispatchEvent(new Event('input'));
              document.querySelector('#save').click();
              for(let i=0;i<50;i++){
                await new Promise(r=>setTimeout(r,100));
                if((await (await fetch('/picks')).json()).notes.Fab_Cycle==='Soft click — no buzz'){
                  location.hash='reload';
                  location.reload();
                  break;
                }
              }
            })()</script>""".replace('EXPECTED',str({1:15,2:4,3:11,4:0,5:0}[listen.revision]))
            if listen.revision>=4:
                script = (script.replace('60','8').replace('!==15','!==2')
                          .replace('value*="+"','value^="Fab_Engage-"')
                          .replace('notes.Fab_Cycle','notes.Filter_Seat')
                          .replace('for(const p of players)', 'if(players.filter(p=>p.loop).length!==3) return; for(const p of players)'))
            return self.reply((listen.base/'balanced.html').read_bytes()+script.encode(),'text/html; charset=utf-8')
        if self.path=='/pass':
            done.set()
            return self.reply(b'{}')
        super().do_GET()

with tempfile.TemporaryDirectory(dir=listen.base,ignore_cleanup_errors=True) as tmp:
    listen.saved = listen.Path(tmp)/'test.json'
    with listen.ThreadingHTTPServer(('127.0.0.1',0),Test) as server:
        listen.origin = 'http://127.0.0.1:'+str(server.server_port)
        threading.Thread(target=server.serve_forever,daemon=True).start()
        chrome = subprocess.Popen([r'C:\Program Files\Google\Chrome\Application\chrome.exe','--headless','--disable-gpu','--no-first-run','--user-data-dir='+tmp,'--autoplay-policy=no-user-gesture-required',listen.origin],stderr=subprocess.DEVNULL)
        try:
            assert done.wait(45), 'Playback or save failed'
            print(len(listen.choices)*4,'distinct clips decoded and played muted, isolated save passed')
        finally:
            chrome.terminate()
            chrome.wait()
            server.shutdown()
