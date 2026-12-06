from pathlib import Path
import os,subprocess as sp,time
from PIL import Image,ImageChops
root=Path('docs/evidence/m7a')
for view,reverse in [('overview',False),('overview',True),('close',False),('grazing',False)]:
    name=view+('-reverse' if reverse else '')
    args=['./build/debug/painter_engine','--asset','assets/demo/m7a/ruined_courtyard.glb','--lighting','shadow','--art','standard','--courtyard-view',view]
    if reverse: args+=['--reverse-draw-order']
    log=root/(name+'.log')
    with log.open('w') as stream:
        p=sp.Popen(['stdbuf','-oL',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=stream,stderr=sp.STDOUT)
        try:
            for i in range(150):
                if 'Swapchain:' in log.read_text(): break
                if p.poll() is not None: raise RuntimeError(log.read_text())
                time.sleep(.05)
            time.sleep(.5)
            win=sp.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip()
            sp.run(['import','-window',win,str(root/(name+'.png'))],check=True,timeout=10)
            sp.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5)
            assert p.wait(timeout=10)==0 and '[Vulkan validation]' not in log.read_text()
        finally:
            if p.poll() is None: p.terminate();p.wait(timeout=5)
a=Image.open(root/'overview.png').convert('RGB');b=Image.open(root/'overview-reverse.png').convert('RGB'); d=ImageChops.difference(a,b)
print('extent',a.size,'difference bbox',d.getbbox(),'pixels',sum(x!=(0,0,0) for x in d.getdata()))
