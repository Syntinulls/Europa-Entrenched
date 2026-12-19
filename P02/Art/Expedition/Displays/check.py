"""Local Chrome study checks. Python -B with Pillow on Windows."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory
from PIL import Image
root = Path(__file__).resolve().parent
for mask in (root/'Sharp').glob('*.png'):
    im = Image.open(mask)
    assert im.mode=='RGBA' and im.getbbox() and im.size==Image.open(root/'Preview'/mask.name).size
    assert im.getextrema()[:3] == ((255,255),)*3
assert not Image.open(root/'Damage.png').crop((146,84,1298,732)).getbbox()
footers=list((root/'Preview').glob('Controls*.png'))
assert len(footers)==5
for path in footers:
    alpha=Image.open(path).getchannel('A')
    x,y,r,b=alpha.getbbox()
    assert x>=38 and y>=34 and b<=64 and r<1360 and alpha.getextrema()==(0,255)
    assert alpha.getpixel((55,37))==0 or alpha.getpixel((55,41))==0
    print(path.stem,alpha.getbbox())
test = """
<script>
async function check(){
 let n=0
 function ok(b){if(!b)throw Error('check '+n);n++}
 async function loaded(){
    await Promise.all([...document.images].map(i=>new Promise((resolve,reject)=>{
        if(i.complete&&i.naturalWidth)resolve()
        else {i.onload=resolve;i.onerror=()=>reject(Error(i.src))}
    })))
 }
 await loaded()
 ok(document.querySelectorAll('figure').length===31)
 ok(document.documentElement.scrollWidth<=innerWidth)
 for(let i=0;i<5;i++){
    state(i);await loaded()
    ok(el('damage').hidden===(i>=2))
    ok(el('cell').hidden===(i===4))
    ok(el('cells').src.endsWith(['Cells','Cells','Cells-A','Cells-B','Cells-Stable'][i]+'.png'))
 }
 for(const b of el('filters').children){b.click();await loaded();ok(el('filterFace').naturalWidth===896)}
 const q=()=>document.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyQ'}))
 for(let i=0;i<3;i++){
    view(i);await loaded()
    ok(el('strip').src.endsWith(i===2?'Controls-Inventory.png':'Controls.png'))
    q();await loaded()
    ok(current===3&&el('strip').src.endsWith('Controls-Wrist.png'))
    ok(el('bg').src.endsWith(i===1?'Vitals-Low.png':'Vitals.png'))
    el('wristTarget').click();await loaded()
    ok(current===4)
    el('wristTarget').dispatchEvent(new MouseEvent('contextmenu'));await loaded()
    ok(current===3)
    ok(el('warning').hidden===(i!==1))
    q();await loaded();ok(current===i)
 }
 for(const [i,s] of [[5,'Scanner'],[6,'Lamp']]){view(i);await loaded();ok(el('strip').src.endsWith('Controls-'+s+'.png'));q();q();ok(current===i)}
 state(0);view(7);ok(!el('aim').hidden);state(5);ok(el('cell').src.endsWith('Cell-Craft.png'));attempt();ok(el('cell').src.endsWith('Cell-Short.png'));state(6);ok(el('cell').src.endsWith('Cell-Craft.png'));attempt();ok(el('cell').src.endsWith('Cell-Ready.png'));state(4);ok(el('aim').hidden)
 el('beltError').click();ok(el('aim').src.endsWith('Belt-Empty.png'));view(0);ok(el('aim').hidden)
 document.title='PASS '+n
}
check().catch(e=>document.title='FAILED '+e)
</script>"""
with TemporaryDirectory(dir=root,ignore_cleanup_errors=True) as work:
    page=Path(work)/'study.html'
    page.write_text((root/'gallery.html').read_text(encoding='utf8').replace('<title>', '<base href="../"><title>')+test,encoding='utf8')
    for width in [1280,390]:
        result=subprocess.run([r'C:\Program Files\Google\Chrome\Application\chrome.exe',
            '--headless','--disable-gpu','--disable-background-networking','--no-first-run',
            '--user-data-dir='+str(Path(work)/'profile'),'--window-size='+str(width)+',920',
            '--virtual-time-budget=9000','--dump-dom',page.as_uri()],capture_output=True,timeout=35)
        title=result.stdout.partition(b'<title>')[2].partition(b'</title>')[0]
        print(width,title)
        if not title.startswith(b'PASS'):
            raise RuntimeError(result.stderr[-400:])
