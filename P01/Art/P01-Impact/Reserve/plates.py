"""Art-only oxygen state plates at the P01 viewing scale."""
from pathlib import Path
import re
import xml.etree.ElementTree as xml

out=Path(__file__).resolve().parent
src=out.parents[1]/'Instruments'
visor=(src/'Return-review.html').read_text(encoding='utf8')
defs=visor.split('<defs>')[1].split('</defs>')[0]
defs=re.sub(r'<g id="(Health|Food|Water|Vital|Thermal)">.*?</g>', '', defs, flags=re.S)
blink='''<style>@keyframes pulse{0%,100%{opacity:1}50%{opacity:.62}}
@media (prefers-reduced-motion:no-preference){.warning{animation:pulse 1.6s ease-in-out infinite}}</style>'''
def write(name,art):
    xml.fromstring(art)
    (out/name).write_text(art,encoding='utf8')

for state,litres,word in [('Low',50,'LOW RESERVE'),('Critical',20,'CRITICAL'),('Empty',0,'O₂ EMPTY')]:
    anim=blink if state=='Critical' else ''
    wrist=(src/'Wrist-TANK.svg').read_text(encoding='utf8')
    wrist=wrist.replace('24 L remaining',f'{litres} L remaining').replace('>024<',f'>{litres:03d}<')
    wrist=wrist.replace('LOW RESERVE',word).replace('<defs>',anim+'<defs>')
    wrist=wrist.replace('id="fault"','id="fault" class="warning" transform="translate(0,-20)"')
    wrist=re.sub(r'    <g id="vitals".*?</g>', '',wrist,flags=re.S)
    wrist=wrist.replace('M12 157h296','').replace('M107 125v24M211 125v24','')
    wrist=wrist.replace('M13 90A69 79 0 0 1 18 60', 'M13 90A69 79 0 0 1 33.21 34.14' if litres==50 else 'M13 90A69 79 0 0 1 16.38 65.59')
    if not litres:
        wrist=wrist.replace('12.0','0.0').replace('M13 90A69 79 0 0 1 16.38 65.59','M13 90')
    write(f'Wrist-{state}.svg',wrist)
    bars=''.join(f'<path transform="rotate({-120+5*i} 50 50)" d="M50 4v7" stroke="#94ff9f" stroke-width="2.8"/>' for i in range(round(49*litres/200)))
    alert='LOW O₂' if state=='Low' else word
    write(f'Visor-{state}.svg',f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 190 186" width="570" height="558">
<title>{alert} at {litres} litres</title>{anim}<defs>{defs}</defs>
<g mask="url(#raster)" filter="url(#glow)" fill="#94ff9f" font-family="IBM Plex Mono,Consolas,monospace" text-anchor="middle">
<g class="warning"><use href="#Alert" x="35" y="10"/><text x="106" y="28" font-size="16">{alert}</text></g>
<g transform="translate(30 45) scale(1.3)"><use href="#Reserve"/>{bars}
<use href="#Oxygen" transform="translate(41 28) scale(.75)"/>
<text x="44" y="68" font-size="19">{litres:03d}</text><text x="71" y="68" font-size="15">L</text>
</g></g></svg>''')
