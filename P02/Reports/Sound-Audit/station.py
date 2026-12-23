from master import base, json, digest, sf, np
import api, sys, re
from urllib.parse import urlencode, urlsplit
folder=base/'Clips'/'Station'
folder.mkdir(exist_ok=True)
def search(query):
    rows=api.get('search/?'+urlencode(dict(query=query,fields=api.fields,page_size=32,filter='duration:[0.2 TO 12]')))['results']
    for r in rows:
        n=str(r['id'])
        if (base/'Library'/(n+'.json')).exists():continue
        lic=urlsplit(r['license'])
        if lic.hostname!='creativecommons.org' or not re.fullmatch('/(publicdomain/zero/1.0|licenses/by/[34].0)/?',lic.path):continue
        print(n,round(r['duration'],2),ascii(r['name'])[:45],flush=True)
        (folder/(n+'.json')).write_text(json.dumps(r))
def read(n):
    row=json.loads((folder/f'{n}.json').read_text())
    path=folder/f'{n}.mp3'
    if not path.exists():
        u=urlsplit(row['previews']['preview-hq-mp3'])
        assert u.scheme=='https' and u.hostname=='cdn.freesound.org' and u.path.startswith('/previews/')
        path.write_bytes(api.request(lambda:api.preview(u.path),restricted=False))
    x,sr=sf.read(path,always_2d=True)
    x=x.mean(1)
    return np.interp(np.arange(0,len(x),sr/48000),np.arange(len(x)),x),row,digest(path)
if __name__=='__main__':
    for arg in sys.argv[1:]:
        if arg.isdigit():
            x,_,_=read(arg)
            levels=np.max(abs(np.pad(x,(0,-len(x)%2400)).reshape(-1,2400)),axis=1)
            print(arg,''.join(' .:-=+*#%@'[int(a)] for a in np.clip(9+4*np.log10(levels/levels.max()+1e-6),0,9)),flush=True)
        else:search(arg)
