"""Build tileable color, tangent normal and packed roughness maps in Blender."""
import numpy as np
import bpy as b
import struct,zlib
from pathlib import Path
out=Path(__file__).parent/'Route'
n=2048
rng=np.random.default_rng(404)
def write(name,rgb):
    def chunk(name,bits):
        return struct.pack('>I',len(bits))+name+bits+struct.pack('>I',zlib.crc32(name+bits))
    pixels=np.round(255*np.clip(rgb,0,1)).astype('uint8')
    raw=b''.join(b'\0'+r.tobytes() for r in pixels)
    (out/(name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',n,n,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,5))+chunk(b'IEND',b''))
def noise(w,h):
    vals=rng.normal(size=(h,w)).astype('f')
    a=np.arange(n)*w/n
    b=np.arange(n)*h/n
    rows=np.array([np.interp(a,np.arange(w),v,period=w) for v in vals],dtype='f')
    return np.array([np.interp(b,np.arange(h),v,period=h) for v in rows.T],dtype='f').T
def soften(a,s):
    return sum(np.roll(a,(x,y),axis=(0,1)) for x in (-s,0,s) for y in (-s,0,s))/9
im=b.data.images.load(str(out/'Inclusions.png'))
im.colorspace_settings.name='Non-Color'
data=np.empty(n*n*4,dtype='f')
im.pixels.foreach_get(data)
fracture,air=data.reshape(n,n,4)[::-1,:,:2].transpose(2,0,1)
fracture=.54*fracture+.46*soften(fracture,1)
air=.48*air+.52*soften(air,1)
cloud=sum(noise(2**k,2**k)*.73**(k-2) for k in range(2,10))
fine=noise(256,480)*.66+noise(820,820)*.34
y,x=np.mgrid[:n,:n].astype('f')
warp=cloud*19+noise(8,6)*25+fine*1.6
q=(y+warp+x*.125)%n
strata=sum(noise(3*2**k,32*2**k)*.75**k for k in range(5))
strata=strata[q.astype(int),x.astype(int)]
frost=np.clip(.19+.17*cloud+.25*strata+.095*fine,0,1)
band=np.exp(-((q%256-128)/12)**2)
thin=np.exp(-((q%128-64)/2.3)**2)
veil=soften(soften(soften(fracture,1),3),7)
bubbles=air-.66*soften(air,3)
mix=np.clip(frost+.16*band+.09*thin+veil*.95+.68*fracture+bubbles*.94+.04*fine,0,1)
color=np.array([.13,.345,.435])+mix[:,:,None]*np.array([.79,.60,.54])
write('BlueIce',color)
height=.64*cloud+.46*frost+.28*band+.06*fine-.37*fracture-.21*air
dx,dy=[(np.roll(height,1,a)-np.roll(height,-1,a)) for a in [1,0]]
normal=np.stack([dx,-dy,np.ones_like(dx)],-1)
normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
write('Relief',.5+.5*normal)
write('Surface',np.stack([np.ones_like(dx),.2+.5*mix,np.zeros_like(dx)],-1))
