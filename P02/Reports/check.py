"""Check local report delivery. With --review, submit one synthetic comment to Codex."""
import sys, tempfile, threading, json, urllib.request, urllib.error, re
from pathlib import Path
test="--review" in sys.argv
sys.argv=[sys.argv[0],sys.argv[1]]
import review as r
assert r.cli()
with tempfile.TemporaryDirectory(dir=r.ROOT) as folder:
    r.INBOX=Path(folder)
    server=r.ThreadingHTTPServer(("127.0.0.1",0),r.Handler)
    r.HOST="127.0.0.1:"+str(server.server_port)
    r.ORIGIN="http://"+r.HOST
    threading.Thread(target=server.serve_forever,daemon=True).start()
    def request(path,post=None,key=r.KEY):
        req=urllib.request.Request(r.ORIGIN+path,data=json.dumps(post).encode() if post else None,headers={'Origin':r.ORIGIN,'Content-Type':'application/json','X-Review':key})
        with urllib.request.urlopen(req,timeout=5) as res:return res.read()
    ctx=r.Contents()
    assert len(ctx.features)>0
    page=request(r.PATH).decode()
    assert r.KEY in page
    for path in ctx.files:assert request(path)
    for url in re.findall(r'(?:src|href)="([^"#]+)"',page):
        if not url.startswith(("https:","http:")):assert r.urllib.parse.urljoin(r.PATH,url) in ctx.files,url
    print(len(ctx.features),"features,",len(ctx.files),"files")
    for path,post,key,expected in [("/Reports/review.py",None,r.KEY,404),("/feedback",{"feature":"clock","comment":"test"},"bad",403),("/feedback",{"feature":"bad","comment":"test"},r.KEY,400)]:
        try:request(path,post,key)
        except urllib.error.HTTPError as ex:assert ex.code==expected
        else:raise AssertionError(path)
    print("Request boundaries OK")
    if test:
        row=json.loads(request("/feedback",{"feature":next(iter(ctx.features)),"comment":"Test only. Would a slightly taller heading improve readability? Answer in one sentence."}))
        assert row["status"]=="Reviewing"
        r.WORK.shutdown()
        assert request(r.PATH)
        entry=json.loads(request("/feedback"))[0]
        print(entry["status"],entry["reply"][:300])
        assert entry["status"]=="Reviewed"
    server.shutdown()
    server.server_close()
