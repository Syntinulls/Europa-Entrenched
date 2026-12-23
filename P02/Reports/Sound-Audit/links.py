from pathlib import Path
import wave,json,html
here=Path(__file__).resolve().parent
data=json.loads((here/'shortlist.json').read_text())
selected=json.loads((here/'selection.json').read_text())['ids']
catalog=json.loads((here/'catalog.json').read_text())
assert sorted(selected)==sorted(row[0] for row in data['rows'])
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Europa · Recording shortlist</title><link rel="icon" href="data:,"><style>
body{max-width:1110px;margin:auto;padding:4vw;background:#09141c;color:#e8f0f3;font:16px/1.5 system-ui}
a{color:#94e4d9;text-underline-offset:4px}h1{font-size:clamp(36px,5vw,64px);letter-spacing:-.04em;margin:12px 0}
p{max-width:740px;color:#c5d4de}small,span{color:#ffbd73}section{padding:26px 0;border-top:1px solid #344955}h2{margin:0;font-size:20px}
div{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,265px),1fr));gap:10px}article{background:#142632;padding:18px;border-radius:10px;overflow-wrap:anywhere}
audio{width:min(100%,325px);height:40px;color-scheme:dark;float:right}nav{margin:24px 0}select{background:#142632;color:white;padding:10px;font:inherit}i{color:#9fb5c5;font-size:14px;display:block;font-style:normal;margin-top:4px}
@media(max-width:700px){audio{float:none;display:block;margin-bottom:12px}}</style>
<small>EUROPA / P02 &nbsp; · &nbsp; 15 SELECTED &nbsp; / &nbsp; 32 SOURCES</small>
<h1>Recording shortlist</h1>
<p><span>Downloads pending · 22 December 2026</span><br>Freesound returned HTTP 403. These are search results for review, with proposed edits based on the listings. No new audio has been heard, edited or approved.</p>
<p>Each player is the current game source. A, B and C link to Freesound. Two links in one card indicate a proposed layered sound. Times on cards cover the full recordings. Check the credits and license again when downloading.</p>
<nav><select aria-label="Jump to sound" onchange="location.hash=this.value"><option value="">Jump to sound</option>"""
page+=''.join(f'<option>{k}</option>' for k in selected)+'</select></nav>'
for idx,(key,note,*options) in enumerate(data['rows'],1):
    src=catalog[key]['source']
    with wave.open(str(here.parents[1]/src)) as w: duration=w.getnframes()/w.getframerate()
    page+=f'<section id="{key}"><audio preload="none" aria-label="{key}" controls src="../../{src}"></audio><small>{idx:02} / CURRENT · {duration:g} s</small><h2>{key}</h2><p>{note}.</p><div>'
    for letter,option in zip('ABC',options):
        page+=f'<article><span>{letter}</span>'
        for n in str(option).split('+'):
            item=data['sources'][n]
            assert item['lic'] in ['Creative Commons 0','Attribution 4.0','Attribution 3.0']
            page+='<p><a target="_blank" rel="noopener" href="{url}">{name}</a><i>#{num} · {user} · {duration}<br>{lic}</i></p>'.format(name=html.escape(item['title']),num=n,**item)
        page+='</article>'
    page+='</div></section>'
page+='<a href="#">Back to top</a><script>document.addEventListener("play",e=>document.querySelectorAll("audio").forEach(a=>{if(a!==e.target)a.pause()}),true)</script></html>'
assert page.count('<article>')==45 and page.count('<audio ')==15
(here/'shortlist.html').write_text(page,encoding='utf8')
print(len(selected),'IDs with 45 options and',len(data['sources']),'sources')
