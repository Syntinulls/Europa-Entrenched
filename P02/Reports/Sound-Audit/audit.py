import hashlib, json, re, sys, threading, webbrowser
from pathlib import Path
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

here = Path(__file__).resolve().parent
root = here.parents[1]
test = '--test' in sys.argv
port = 49291 if test else 49290
host = f'127.0.0.1:{port}'
url = 'http://' + host
groups = {
    'Fabricator': 'Fab',
    'Storage & gear': 'Locker|Tool|Item',
    'Filter & oxygen': 'Filter|Refill',
    'Hatch & drainage': 'Boot|Controlled|Drip|Pour|Surface|Water|Helmet_(Seal|Release)',
    'Suit & provisions': 'Eat|Drink|Effort|Exert|Recover|Exhale|Inhale|Stroke',
    'Controls & warnings': 'Log|Wrist|Scan|Lamp|Low|Helmet|Shutdown|Pod',
    'Environment': 'Cabin|Current|Depth|Distant|Drift|Hull|FarStrain|IceShift'
}
files = {}
catalog = {}
for asset in sorted((root/'Unreal/Content/P02/Sound').glob('*.uasset')):
    match = re.search(rb'RelativeFilename" : "[^"]*/P02/([^"]+\.wav)".*?"FileMD5" : "(\w+)"',asset.read_bytes())
    path = (root/match[1].decode()).resolve()
    if not path.is_relative_to(root) or hashlib.md5(path.read_bytes()).hexdigest()!=match[2].decode().lower():
        raise ValueError(asset)
    key = asset.stem
    files[key] = path
    catalog[key] = dict(group=next(g for g,r in groups.items() if re.match(r,key)),
                        source=path.relative_to(root).as_posix(),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
if not files:
    raise ValueError('No P02 sound imports')
print(len(files),'verified',flush=True)
if '--check' in sys.argv:
    (here/'catalog.json').write_text(json.dumps(catalog,indent=2))
    sys.exit()
saved = here/'selection.json'
selection = [] if test or not saved.exists() else json.loads(saved.read_text())['ids']
lock = threading.Lock()

class Audit(BaseHTTPRequestHandler):
    def reply(self,data,kind='application/json',status=200):
        self.send_response(status)
        self.send_header('Content-Type',kind)
        self.send_header('Content-Length',str(len(data)))
        self.send_header('Cache-Control','no-store')
        self.send_header('X-Frame-Options','DENY')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.headers.get('Host')!=host:
            return self.send_error(403)
        if self.path=='/':
            return self.reply((here/'index.html').read_bytes(),'text/html; charset=utf-8')
        if self.path=='/catalog':
            return self.reply(json.dumps(dict(groups=list(groups),catalog=catalog,ids=selection,test=test)).encode())
        if self.path.startswith('/wav/') and self.path[5:] in files:
            data=files[self.path[5:]].read_bytes()
            if 'Range' in self.headers:
                m=re.fullmatch(r'bytes=(\d+)-(\d*)',self.headers['Range'])
                if m:
                    start,end=int(m[1]),min(int(m[2] or len(data)),len(data)-1)
                    if start>end:
                        return self.send_error(416)
                    self.send_response(206)
                    self.send_header('Content-Range',f'bytes {start}-{end}/{len(data)}')
                    self.send_header('Content-Type','audio/wav')
                    self.send_header('Content-Length',str(end-start+1))
                    self.end_headers()
                    return self.wfile.write(data[start:end+1])
            return self.reply(data,'audio/wav')
        self.send_error(404)

    def do_POST(self):
        global selection
        if test and self.path.startswith('/result/'):
            print(self.path,flush=True)
            return self.reply(b'{}')
        if self.path!='/submit' or self.headers.get('Host')!=host or self.headers.get('Origin')!=url:
            return self.send_error(403)
        try:
            size=int(self.headers.get('Content-Length',0))
            if not 0<size<16384:
                raise ValueError
            ids=json.loads(self.rfile.read(size))
            if not isinstance(ids,list) or any(k not in files for k in ids) or len(set(ids))!=len(ids):
                raise ValueError
        except (ValueError,TypeError):
            return self.send_error(400)
        with lock:
            record=dict(time=datetime.now(timezone.utc).isoformat(),ids=ids,cues={k:catalog[k] for k in ids})
            if not test:
                tmp=saved.with_suffix('.tmp')
                tmp.write_text(json.dumps(record,indent=2))
                tmp.replace(saved)
            selection=ids
        self.reply(json.dumps(record).encode())

with ThreadingHTTPServer(('127.0.0.1',port),Audit) as server:
    if not test:
        webbrowser.open(url)
    server.serve_forever()
