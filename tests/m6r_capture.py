from pathlib import Path
import os, subprocess as sp, time
from PIL import Image, ImageChops
root=Path('docs/evidence/m6-refine')
cases=[]
for view in ('close','mid','far','grazing'):
    for mode in ('standard','painterly','hybrid'):
        cases.append((f'lab-{view}-{mode}', ['--scene','art','--art-view',view,'--lighting','shadow','--art',mode]))
for mode in ('standard','painterly','hybrid'):
    args=['--asset','assets/demo/m4/arch_stipple.glb','--lighting','shadow','--art',mode]
    if mode!='standard': args+=['--art-profile','stone']
    cases.append((f'arch-{mode}',args))
for preset in ('neutral','stone','foliage','wood'):
    cases.append((f'profile-hybrid-{preset}', ['--asset','assets/demo/ruined_arch.glb','--lighting','lit','--art','hybrid','--art-profile',preset]))
for name,args in cases:
    log=root/(name+'.log')
    with log.open('w') as stream:
        p=sp.Popen(['stdbuf','-oL','./build/debug/painter_engine',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=stream,stderr=sp.STDOUT)
        try:
            for _ in range(100):
                if 'Swapchain:' in log.read_text(): break
                if p.poll() is not None: raise RuntimeError(log.read_text())
                time.sleep(.05)
            time.sleep(.35)
            win=sp.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip()
            sp.run(['import','-window',win,str(root/(name+'.png'))],check=True,timeout=5)
            sp.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5)
            assert p.wait(timeout=8)==0
            assert '[Vulkan validation]' not in log.read_text()
        finally:
            if p.poll() is None: p.terminate(); p.wait(timeout=5)
for name in ('lab-close','lab-mid','lab-far','lab-grazing','arch'):
    a=Image.open(root/(name+'-standard.png')).convert('RGB'); b=Image.open(root/(name+'-painterly.png')).convert('RGB')
    assert a.size==b.size
    diff=ImageChops.difference(a,b)
    changed=sum(x!=y for x,y in zip(a.getdata(),b.getdata()))
    print(name, 'extent', a.size, 'changed', changed, 'bbox', diff.getbbox())
