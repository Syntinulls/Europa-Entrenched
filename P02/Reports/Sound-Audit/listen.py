import json, hashlib, threading, webbrowser, sys
from pathlib import Path
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

base = Path(__file__).resolve().parent
root = base.parents[1]
revision = 4 if '--fourth' in sys.argv else 3 if '--third' in sys.argv else 2 if '--second' in sys.argv else 1
if '--fifth' in sys.argv:
    revision = 5
choices = json.loads((base/{1:'mastered.json',2:'second.json',3:'third.json',4:'fourth.json',5:'fifth.json'}[revision]).read_text())
reviews = {1:'review.json',2:'second-review.json',3:'third-review.json',4:'fourth-review.json',5:'fifth-review.json'}
saved = base/reviews[revision]
legacy = base/'picks.json'
lock = threading.Lock()
port = 49291+revision
origin = f'http://127.0.0.1:{port}'
files = {}
valid = {}

def register(url, path, digest):
    path = path.resolve()
    if not path.is_relative_to(root) or hashlib.sha256(path.read_bytes()).hexdigest()!=digest:
        raise ValueError(path)
    files[url] = path

for row in choices:
    cue = row['cue']
    register(row['current'],root/row['source'],row['sha256'])
    valid[cue] = ['keep','redo']
    for opt in row['options']:
        register(opt['audio'],base/opt['audio'][1:],opt['sha256'])
        valid[cue].append(opt['id'])

class Handler(BaseHTTPRequestHandler):
    def reply(self,data,kind='application/json'):
        self.send_response(200)
        self.send_header('Content-Type',kind)
        self.send_header('Content-Length',str(len(data)))
        self.send_header('Cache-Control','no-store')
        self.send_header('X-Frame-Options','DENY')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.headers.get('Host')!=origin[7:]:
            return self.send_error(403)
        if self.path=='/':
            return self.reply((base/'balanced.html').read_bytes(),'text/html; charset=utf-8')
        if self.path=='/choices':
            return self.reply(json.dumps(choices).encode())
        if self.path=='/picks':
            with lock:
                if saved.exists():
                    return self.reply(saved.read_bytes())
                if revision>1:
                    first = json.loads((base/reviews[revision-1]).read_text())
                    first['picks'] = {k:v for k,v in first['picks'].items() if v!='redo' and v in valid.get(k,[])}
                    first['notes'] = {k:v for k,v in first['notes'].items() if k in valid}
                    return self.reply(json.dumps(first).encode())
                picks = json.loads(legacy.read_text()) if legacy.exists() else {}
                return self.reply(json.dumps(dict(picks=picks,notes={})).encode())
        if self.path in files:
            return self.reply(files[self.path].read_bytes(),'audio/wav')
        self.send_error(404)

    def do_POST(self):
        if self.path!='/picks' or self.headers.get('Origin')!=origin or self.headers.get('Host')!=origin[7:]:
            return self.send_error(403)
        try:
            size = int(self.headers.get('Content-Length',0))
            if not 0<size<131072:
                raise ValueError
            review = json.loads(self.rfile.read(size))
            if not isinstance(review,dict) or set(review) != {'picks','notes'}:
                raise ValueError
            picks, notes = review['picks'], review['notes']
            if not isinstance(notes,dict) or any(k not in valid or not isinstance(v,str) or len(v)>1000 for k,v in notes.items()):
                raise ValueError
            if not isinstance(picks,dict) or any(type(v) not in (str,int) or v not in valid[k] for k,v in picks.items()):
                raise ValueError
        except (KeyError,ValueError):
            return self.send_error(400)
        with lock:
            tmp = saved.with_suffix('.tmp')
            tmp.write_text(json.dumps(review,indent=2))
            tmp.replace(saved)
        self.reply(json.dumps(review).encode())

if __name__=='__main__':
    with ThreadingHTTPServer(('127.0.0.1',port),Handler) as server:
        if '--quiet' not in sys.argv:
            webbrowser.open(origin)
        server.serve_forever()
