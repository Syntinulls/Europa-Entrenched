"""Windows account-bound, local Freesound API v2 access."""
import ctypes as c, hashlib, http.client, json, re, sys
from limits import request
from urllib.parse import urlsplit, urlencode
from pathlib import Path
here=Path(__file__).resolve().parent
vault=here/'freesound.dpapi'
class Blob(c.Structure):
    _fields_=[('length',c.c_ulong),('data',c.c_void_p)]
def crypt(data,save=False):
    buf=c.create_string_buffer(data)
    src=Blob(len(data),c.addressof(buf))
    result=Blob()
    action=c.windll.crypt32.CryptProtectData if save else c.windll.crypt32.CryptUnprotectData
    if not action(c.byref(src),None,None,None,None,1,c.byref(result)):raise c.WinError()
    try:return c.string_at(result.data,result.length)
    finally:c.windll.kernel32.LocalFree(c.c_void_p(result.data))
if '--setup' in sys.argv:
    reply=json.loads((here.parents[2]/'ReviewDesk/Local/ffb1480418e64db99abc64911110a709.json').read_text(encoding='utf-8-sig'))['answer']
    pair=[re.search(label+r':\s*(\w+)',reply,re.I)[1] for label in ['client id','api key']]
    vault.write_bytes(crypt(json.dumps(pair).encode(),True))
    assert json.loads(crypt(vault.read_bytes()))==pair
    print('Encrypted account storage verified.')
client,key=json.loads(crypt(vault.read_bytes()))
def get(path):
    standard = re.fullmatch(r'(search|sounds/[0-9]+)/', urlsplit(path).path)
    return request(lambda: fetch(path), cache_key=path if standard and '--check' not in sys.argv else None,
                   restricted=not standard)

def fetch(path):
    conn=http.client.HTTPSConnection('freesound.org',timeout=20)
    try:
        headers={'User-Agent':'EuropaSoundReview/1.0'}
        if '--query-token' in sys.argv:
            path+=('&' if '?' in path else '?')+urlencode(dict(token=key))
        else:
            headers['Authorization']='Token '+key
        conn.request('GET','/apiv2/'+path,headers=headers)
        response=conn.getresponse()
        return response.status, json.loads(response.read()) if response.status == 200 else None
    finally:conn.close()

def preview(path):
    conn=http.client.HTTPSConnection('cdn.freesound.org',timeout=30)
    try:
        conn.request('GET',path)
        resp=conn.getresponse()
        return resp.status, resp.read() if resp.status == 200 else None
    finally:conn.close()
fields='id,name,username,license,url,duration,previews,description'
if '--check' in sys.argv:
    for path in ['search/?query=piano','sounds/508383/']:
        get(path)
        print(path,'OK')
elif '--search' in sys.argv:
    query=sys.argv[sys.argv.index('--search')+1]
    for r in get('search/?'+urlencode(dict(query=query,fields=fields)))['results']:
        print(r['id'],r['name'],r['duration'],r['license'])
else:
    folder=here/'Library'
    folder.mkdir(exist_ok=True)
    ids=json.loads((here/'shortlist.json').read_text())['sources']
    batch={}
    if '--batch' in sys.argv:
        print('Requesting',len(ids),'sources for 15 sounds',flush=True)
        params=dict(filter='id:('+' OR '.join(ids)+')',page_size=50,fields=fields)
        batch={str(row['id']):row for row in get('search/?'+urlencode(params))['results']}
    for n in ids:
        if (folder/(n+'.json')).exists():continue
        r=batch.get(n) or get('sounds/'+n+'/?fields='+fields)
        assert str(r['id'])==n
        lic=urlsplit(r['license'])
        if lic.hostname!='creativecommons.org' or not re.fullmatch('/(publicdomain/zero/1.0|licenses/by/[34].0)/?',lic.path):
            print(n,'skip license');continue
        print(n,r['duration'],r['license'],flush=True)
        mp3=urlsplit(r['previews']['preview-hq-mp3'])
        assert mp3.scheme=='https' and mp3.hostname=='cdn.freesound.org' and mp3.path.startswith('/previews/')
        data=request(lambda: preview(mp3.path), restricted=False)
        assert 400<len(data)<10000000
        (folder/(n+'.mp3')).write_bytes(data)
        r['sha256']=hashlib.sha256(data).hexdigest()
        (folder/(n+'.json')).write_text(json.dumps(r,indent=2))
