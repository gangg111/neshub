import glob, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
S='/tmp/claude-0/s/588001861741/scratchpad'; Image.MAX_IMAGE_PIXELS=None
I=Image.open(glob.glob(S+'/fc/hi*.png')[0]).convert('RGB')
def crop(b, name, alpha=False):
    c=I.crop(b); a=np.array(c).astype(int); nz=np.argwhere(a.min(2)<200); (y0,x0),(y1,x1)=nz.min(0),nz.max(0)+1; c=c.crop((x0,y0,x1,y1))
    if alpha:                                   # the white corner cut out of the plate
        f=c.copy(); w=(255,0,255); ImageDraw.floodfill(f,(c.width-3,3),w,thresh=40); m=(np.array(f)==w).all(2); c=c.convert('RGBA'); c.putalpha(Image.fromarray(np.where(m,0,255).astype(np.uint8)).filter(ImageFilter.MinFilter(5)))
    c.save(S+'/fc/s_%s.png'%name); print(name,c.size,'mm',[round(v/1500*25.4,2) for v in c.size]); return c
p=crop((255,190,955,512),'power'); r=crop((1045,190,1755,512),'reset'); a=crop((4150,70,5410,560),'pad1',True); b=crop((5490,70,6780,560),'pad2',True)
n=crop((330,930,1760,1140),'name')
# our own name in the style of the plate: its red, its white rules
N=np.array(n); W,H=n.size; red=n.crop((4,4,60,H-60)).resize((W,H)).filter(ImageFilter.GaussianBlur(9)); red=Image.new('RGB',(W,H),(150,16,34)); d=ImageDraw.Draw(red)
f=ImageFont.truetype(S+'/bl/chakra.ttf',int(H*.72)); t='NES HUB'; tw=d.textlength(t,font=f); d.text((70,H*.36),t,font=f,fill=(244,240,234),anchor='lm'); y=int(H*.80); d.rectangle((0,y,W,y+int(H*.075)),fill=(244,240,234)); red.save(S+'/fc/s_own.png')
Z=Image.new('RGB',(1500,900),(120,120,120)); q=p.rotate(90,expand=True); Z.paste(q,(10,10)); Z.paste(p.rotate(-90,expand=True),(330,10)); Z.paste(red,(660,20)); Z.paste(a.resize((800,int(800*a.height/a.width))),(660,250),a.resize((800,int(800*a.height/a.width)))); Z.paste(b.resize((800,int(800*b.height/b.width))),(660,570),b.resize((800,int(800*b.height/b.width)))); Z.save(S+'/pv.png')
