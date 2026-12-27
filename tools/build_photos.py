# STRINX - fotos: se redimensionan a 540x720 y se hornea un borde difuminado con esquinas redondeadas (tarjeta de estudio).
# Orden de los archivos de la galeria del usuario: 60 = viola, 61 = violin, 62 = chelo (si estan al reves, cambia MAP).
import numpy as np, sys
from PIL import Image
SRC=sys.argv[1] if len(sys.argv)>1 else '/mnt/user-data/uploads/'; OUT=sys.argv[2] if len(sys.argv)>2 else '/mnt/user-data/outputs/STRINX/Assets/'
MAP={'viola':'1000694560.jpg','violin':'1000694561.jpg','cello':'1000694562.jpg'}
W,H=540,720; F=84.0; r=64.0
yy,xx=np.mgrid[0:H,0:W].astype(np.float32); d=np.minimum.reduce([xx,W-1-xx,yy,H-1-yy])
cx=np.clip(xx,r,W-1-r); cy=np.clip(yy,r,H-1-r); dc=np.sqrt((xx-cx)**2+(yy-cy)**2)
dist=np.where((xx<r)|(xx>W-1-r),np.where((yy<r)|(yy>H-1-r),r-dc,d),d); t=np.clip(dist/F,0,1); alpha=t*t*(3-2*t)
for name,fn in MAP.items():
    a=np.asarray(Image.open(SRC+fn).convert('RGB').resize((W,H),Image.LANCZOS)).astype(np.float32)/255
    Image.fromarray((np.dstack([a,alpha])*255+0.5).astype(np.uint8),'RGBA').save(f'{OUT}{name}.png',optimize=True); print(name,'ok')
