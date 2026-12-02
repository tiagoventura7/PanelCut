import subprocess, numpy as np, sys, os
from PIL import Image, ImageDraw
W,H=640,360
src=Image.open('input.png').convert('RGBA').resize((W,H))
open('/tmp/in.rgba','wb').write(np.flipud(np.array(src)).tobytes())
cases=[
 ("default (Arch, Continuous)",{}),
 ("Rect + Roundness 0.4, var 0",{0:1,8:0.4,3:0}),
 ("Ellipse, Per Panel, count 4",{0:2,10:1,1:4,3:0.3}),
 ("Diamond, Slice, count 8",{0:3,10:2,1:8}),
 ("Triangle, Center",{0:4,7:1,1:7}),
 ("Reveal 0.5 Left (Rise)",{11:0.5}),
 ("Reveal 0.5 Center Out",{11:0.5,12:2,1:9}),
 ("Reveal 0.5 Fade Random",{11:0.5,13:1,12:4,1:9}),
 ("Reveal 0.5 Scale",{11:0.5,13:2,1:7}),
 ("Outline red + Dimmed bg",{17:0.15,18:0,19:1,20:1,21:1,22:2}),
 ("Transparent bg + Slice 16",{22:1,10:2,1:16,6:0.1}),
 ("Count 32 Top, seed 7",{1:32,7:2,4:7,6:0.3}),
]
tiles=[]
for name,ps in cases:
    args=['./testhost','../build/libPanelCut.so','/tmp/in.rgba',str(W),str(H),'/tmp/o.rgba']+[f'{k}={v}' for k,v in ps.items()]
    r=subprocess.run(args,env=dict(os.environ,EGL_PLATFORM='surfaceless'),capture_output=True,text=True)
    if r.returncode: print(name,r.stderr); continue
    if r.stderr.strip(): print(name, r.stderr.strip())
    a=np.flipud(np.frombuffer(open('/tmp/o.rgba','rb').read(),np.uint8).reshape(H,W,4))
    im=Image.fromarray(a.copy(),'RGBA')
    chk=Image.new('RGBA',(W,H),(60,60,60,255)); d=ImageDraw.Draw(chk)
    for y in range(0,H,20):
        for x in range(0,W,20):
            if (x//20+y//20)%2: d.rectangle([x,y,x+19,y+19],fill=(90,90,90,255))
    im=Image.alpha_composite(chk,im)
    ImageDraw.Draw(im).rectangle([0,0,W,22],fill=(0,0,0,255)); ImageDraw.Draw(im).text((6,5),name,fill=(255,255,0,255))
    tiles.append(im)
cols=3; rows=(len(tiles)+cols-1)//cols
sheet=Image.new('RGBA',(cols*W+(cols+1)*8,rows*H+(rows+1)*8),(20,20,20,255))
for i,t in enumerate(tiles): sheet.paste(t,(8+(i%cols)*(W+8),8+(i//cols)*(H+8)))
sheet.convert('RGB').save(sys.argv[1] if len(sys.argv)>1 else 'sheet.png')
