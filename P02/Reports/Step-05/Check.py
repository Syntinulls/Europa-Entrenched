"""Offline report smoke test with local Chrome. No feedback submissions."""
import csv, hashlib, wave, subprocess, tempfile, os
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
art=here.parents[1]/'Art/Fabrication'
for row in csv.DictReader((art/'Import.csv').open()):
    p=art/row['File']
    assert len(p.read_bytes())==int(row['Bytes'])
    assert hashlib.sha256(p.read_bytes()).hexdigest().upper()==row['SHA256']
    if p.suffix=='.png':
        with Image.open(p) as im:
            assert im.mode=='RGBA'
            im.verify()
    else:
        with wave.open(str(p)) as f:
            assert f.getparams()[:3]==(1,2,48000)
            print(p.name,f.getnframes()/48000)
test="""<script>
window.addEventListener('load',async()=>{
const check=(ok,msg)=>{if(!ok)throw Error(msg)}
const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms))
try{
check(document.body.scrollWidth<=innerWidth,'width')
check([...document.images].every(i=>i.naturalWidth),'images')
const cues=[], original=play
play=id=>{cues.push(id);original(id)}
el('assemble').click()
el('assemble').click()
el('craft').click()
check(cues.join()==='Select,Denied','only changed selection clicks')
cues.length=0
el('cassetteStart').click()
check(selected==='assemble' && !el('craft').disabled && stock.Medium===1,'preset')
el('craft').click()
el('online').click()
check(cues.join()==='Press,Cycle','start sounds')
cues.length=0
check(!job && !output && stock.carbon===2 && meter.hidden,'reset during assembly')
el('short').click()
hold()
check(cues.pop()==='Denied' && !job && stock.copper===1,'short')
el('add').click()
hold()
await wait(300)
check(!meter.hidden && meter.value>0,'repair progress')
release()
check(stock.copper===2 && !repaired,'interrupt')
hold()
await wait(3200)
check(repaired && stock.iron===1 && !stock.copper,'repair')
el('refine').click()
check(!output && stock.carbon===2,'selection only')
el('craft').click()
check(meter.hidden && !el('hint').textContent,'instant')
check(output==='Medium' && el('assemble').disabled,'medium')
el('collect').click()
el('assemble').click()
check(!job && stock.Medium===1,'assembly selection')
el('craft').click()
el('craft').click()
await wait(250)
check(!el('hint').textContent && el('craft').textContent==='Craft','quiet assembly')
check(!meter.hidden && meter.value>0 && meter.nextElementSibling.nextElementSibling===el('craft') && meter.getBoundingClientRect().bottom<=el('craft').getBoundingClientRect().top,'timed progress')
check(document.body.scrollWidth<=innerWidth,'recipe width')
el('away').click()
await wait(6200)
el('away').click()
el('full').click()
el('collect').click()
check(el('hint').textContent==='Pack full','warning')
check(output==='Cassette' && !stock.Cassette,'full')
el('full').click()
el('collect').click()
el('collect').click()
check(stock.Cassette===1 && !output && Object.values(stock).reduce((a,b)=>a+b)===1,'collect')
check(el('cargo').lastElementChild.textContent.trim()==='× 1','cargo receipt')
check(cues.join()==='Engage,Engage,Lock,Press,Ready,Press,Press,Cycle,Ready,Press','cue order '+cues)
check([...document.querySelectorAll('audio[src]')].every(a=>a.duration>0),'audio')
document.title='PASS'
}catch(e){document.title='FAIL '+e}
})
</script>"""
with tempfile.TemporaryDirectory() as folder:
    page=Path(folder)/'test.html'
    page.write_text((here/'index.html').read_text(encoding='utf8').replace('<head>','<head><base href="'+here.as_uri()+'/">').replace('</body>',test+'</body>'),encoding='utf8')
    for width in (390,1280):
        result=subprocess.run([os.environ['ProgramFiles']+'/Google/Chrome/Application/chrome.exe','--headless','--disable-gpu','--no-first-run','--disable-background-networking','--user-data-dir='+folder+'/profile','--autoplay-policy=no-user-gesture-required','--virtual-time-budget=12000',f'--window-size={width},900','--dump-dom',page.as_uri()],capture_output=True,timeout=35)
        title=result.stdout.partition(b'<title>')[2].partition(b'</title>')[0]
        print(width,title)
        assert title==b'PASS',result.stderr[-500:]

