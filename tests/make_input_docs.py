"""Imagem sintética 'palco' usada nas imagens do README (sem direitos de terceiros)."""
import numpy as np
from PIL import Image, ImageFilter
W,H=1280,720
rng=np.random.default_rng(7)
y,x=np.mgrid[0:H,0:W].astype(np.float32)
img=np.zeros((H,W,3),np.float32)
# fundo em gradiente roxo -> azul
img+=np.dstack([0.10+0.25*(x/W),0.02+0.05*(y/H),0.25+0.35*(1-y/H)])
# feixes de luz a partir do topo
cols=[(1,0.2,0.6),(0.2,0.6,1),(1,0.7,0.1),(0.4,1,0.6),(0.8,0.3,1),(0.1,0.9,1)]
for i in range(9):
    ox=W*(0.05+0.9*i/8); ang=np.deg2rad(rng.uniform(-25,25))
    dx=x-ox; d=np.abs(dx*np.cos(ang)-y*np.sin(ang))
    width=20+y*0.12
    beam=np.exp(-(d/width)**2)*(0.25+0.75*(1-y/H))
    c=np.array(cols[i%len(cols)])
    img+=beam[...,None]*c*0.55
# bokeh
for _ in range(70):
    cx,cy,r=rng.uniform(0,W),rng.uniform(H*0.4,H),rng.uniform(8,40)
    m=np.clip(1-np.sqrt((x-cx)**2+(y-cy)**2)/r,0,1)**0.3
    img+=m[...,None]*np.array(cols[rng.integers(len(cols))])*rng.uniform(0.15,0.45)
img=np.clip(img,0,1)
im=Image.fromarray((img*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)).convert('RGBA')
im.save('input_docs.png')
