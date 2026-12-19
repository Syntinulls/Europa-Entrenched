"""Externalize standalone gallery styles and scripts for the local report policy."""
from pathlib import Path
import re
for group in ['Geology','Displays']:
    page=Path(__file__).parent/group/'gallery.html'
    html=page.read_text(encoding='utf8')
    for tag,ext,link in [('style','css','<link rel="stylesheet" href="gallery.css">'),('script','js','<script src="gallery.js"></script>')]:
        match=re.search(f'<{tag}>(.*?)</{tag}>',html,re.S)
        if match:
            body=match[1]
            if group=='Displays' and tag=='style':
                body+='\n#filterFace{max-width:560px}\n'
            page.with_suffix('.'+ext).write_text(body,encoding='utf8')
            html=html.replace(match[0],link)
    page.write_text(html.replace(' style="max-width:560px"',''),encoding='utf8')
