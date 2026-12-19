from pathlib import Path
import hashlib
root=Path(__file__).parent
paths=set()
for pattern in ['Route/*.glb','Geology/*.glb','Geology/Icons/*.png','Audio/*.wav','Displays/Sharp/*.png','Displays/Damage.png','Ice/*.glb','Ice/ice.png','Scanner/*.png']:
    paths.update(root.glob(pattern))
with (root/'Import.csv').open('w',encoding='utf8') as f:
    print('File,Bytes,SHA256',file=f)
    for p in sorted(paths):
        print(p.relative_to(root).as_posix(),p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest().upper(),sep=',',file=f)
print(len(paths),'assets')
