import bpy, numpy as np
from pathlib import Path
root=Path(__file__).parent
N=1024
y,x=np.mgrid[:N,:N]/N
r=np.random.default_rng(47)
def smooth(v):return v*v*(3-2*v)
def noise(n,m=None):
    if not m:m=n
    a=r.normal(size=(n,m))
    X=x*n;Y=y*m
    i=X.astype(int);j=Y.astype(int)
    dx=smooth(X-i);dy=smooth(Y-j)
    return (a[i,j]*(1-dx)+a[(i+1)%n,j]*dx)*(1-dy)+(a[i,(j+1)%m]*(1-dx)+a[(i+1)%n,(j+1)%m]*dx)*dy
def vor(n):
    xx=x*n+.09*noise(n*4)+.03*noise(n*10); yy=y*n+.08*noise(n*3)+.03*noise(n*17)
    X,Y=r.random((2,n,n))
    d1=x*0+100; d2=d1.copy()
    for i in [-1,0,1]:
        for j in [-1,0,1]:
            I=np.floor(xx).astype(int)+i;J=np.floor(yy).astype(int)+j
            d=np.sqrt((I+X[I%n,J%n]-xx)**2+(J+Y[I%n,J%n]-yy)**2)
            d2=np.minimum(d2,np.maximum(d1,d))
            d1=np.minimum(d1,d)
    return d2-d1
def save(name,arr):
    img=bpy.data.images.new(name,width=N,height=N,alpha=False,float_buffer=False)
    img.colorspace_settings.name='Non-Color'
    img.pixels.foreach_set(np.dstack([np.clip(arr,0,1),np.ones_like(x)]).astype('f').ravel())
    img.filepath_raw=str(root/(name+'.png'))
    img.file_format='PNG'
    img.save()
    bpy.data.images.remove(img)
def pack(name,color,h,rough,metal):
    save(name+'_Color',color)
    dx=(np.roll(h,1,1)-np.roll(h,-1,1))
    dy=(np.roll(h,1,0)-np.roll(h,-1,0))
    n=np.dstack([dx,dy,np.ones_like(h)])
    save(name+'_Normal',.5+.5*n/np.linalg.norm(n,axis=2,keepdims=True))
    save(name+'_ORM',np.dstack([x*0+1,rough,x*0+metal]))
fog=.45*noise(6)+.27*noise(16)+.17*noise(35)+.12*noise(95)+.08*noise(200)+.035*noise(512)
sand=noise(768)
fine=noise(260)
a,b=vor(5),vor(14)
seam=np.exp(-a*64)+.38*np.exp(-b*31)*np.clip(noise(8)+.1,0,1)
vein=np.exp(-a*6)*.33+np.exp(-b*6)*.13
grit=np.clip((fine+sand*.28-1.45)*2,0,1)
bleach=(.2*fog+.43*seam+.37*vein+.21*grit+.03*sand+.06*fine)
c=np.array([.29,.52,.61])+bleach[:,:,None]*[1.03,.81,.67]
pack('Rift',c,1.9*fog+seam+.13*grit+.026*sand,.36+fog*.19+.18*seam+.06*sand,0)
n=noise(9,90)*.21+fog*.76+sand*.14+fine*.18
pack('Basalt',np.array([.22,.24,.25])+(.15*n-.09*seam+.17*grit)[:,:,None],n*.97-.47*seam,.71+n*.21,0)
copper=np.clip(.4+n+seam*.6,0,1)
pack('Veinstone',np.array([.24,.28,.29])+copper[:,:,None]*[.56,.28,.055]+.25*grit[:,:,None],n*.38+.41*seam,.32+n*.14,.28)

