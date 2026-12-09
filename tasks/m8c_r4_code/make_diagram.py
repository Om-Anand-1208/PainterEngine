"""Numerical design diagram, not a rendering."""
import math
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from lake_profile import mesh_height, SURFACE
from planting import layout
OUT=Path(__file__).parent.parent/'m8c_r4_evidence'
im=Image.new('RGB',(1160,660),'#f7f5ef');d=ImageDraw.Draw(im)
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',17)
large=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',25)
def label(x,y,s,color='#263c42',f=font): d.text((x,y),s,fill=color,font=f)
label(30,20,'Jungle lake R4 | shoreline and planting study',f=large)
label(30,58,'Calculated design controls, not engine screenshots')
# Cross section
x0,y0=34,115;w,h=540,420
xy=lambda x,y:(x0+(x+11)/22*w,y0+(2.7-y)/6*h)
old=[];new=[]
for i in range(441):
    x=-11+i*.05;r=abs(x)/8;t=max(0,min(1,(r-.68)/.32));old.append(xy(x,-.14-2.8*(1-t*t*(3-2*t))))
    new.append(xy(x,mesh_height(x,0)))
d.rectangle((x0,y0,x0+w,y0+h),fill='#e9eef1')
for y in [-3,-2,-1,0,1,2]:
    a,b=xy(-11,y),xy(11,y);d.line([a,b],fill='#c7d0d3');label(a[0]+3,a[1]+2,f'{y} m')
# wet fill with actual floor
water_y=xy(0,SURFACE)[1]
wet=[p for p in new if p[1]>water_y]
if wet:d.polygon([(wet[0][0],water_y),*wet,(wet[-1][0],water_y)],fill='#81cfcb')
d.line(old,fill='#b86d45',width=3);d.line(new,fill='#365f45',width=4)
d.line([xy(-8*1.15,SURFACE),xy(8*1.15,SURFACE)],fill='#237d9c',width=2)
label(34,555,'Orange: old terrain  |  Green: new terrain');label(34,581,'Blue: extended water plane, buried at dry edges')
# Top-down placement; actual candidate coordinates
ox,oy,ss=850,329,12
for j in range(39):
    for i in range(39):
        x,z=i-19,j-19
        col='#70b6b6' if mesh_height(x,z)<SURFACE else '#ddc9a3' if mesh_height(x,z)<.55 else '#b1bda0'
        d.rectangle((ox+x*ss-6,oy+z*ss-6,ox+x*ss+6,oy+z*ss+6),fill=col)
for p in layout()['trees']:
    x,y=ox+p['x']*ss,oy+p['z']*ss;r=p['scale']*11;d.ellipse((x-r,y-r,x+r,y+r),fill='#37684b',outline='#294b38')
for p in layout()['understory']:
    x,y=ox+p['x']*ss,oy+p['z']*ss;r=4;d.ellipse((x-r,y-r,x+r,y+r),fill='#ad7dbb' if p['kind']=='flowers' else '#7d9f49')
for x,z in [(-11,-6),(10,-8.5),(12,8)]:d.rectangle((ox+x*ss-8,oy+z*ss-5,ox+x*ss+8,oy+z*ss+5),fill='#886b46')
d.line((ox,oy+12*ss,ox,oy+8*ss),fill='#ffffff',width=4);d.ellipse((ox-5,oy+12*ss-5,ox+5,oy+12*ss+5),fill='#ffffff',outline='#35434b')
label(615,578,'27 trees, 48 understory candidates');label(615,604,'White: preserved approach; brown: ruins')
im.save(OUT/'shoreline-layout.png')
