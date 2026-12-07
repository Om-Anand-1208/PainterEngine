from pathlib import Path
from PIL import Image, ImageChops
import os, subprocess as sp, time, sys

old=Path(sys.argv[1]).resolve()
out=Path('docs/evidence/m8a/historical')
out.mkdir(parents=True,exist_ok=True)
cases=[('legacy','assets/demo/m4/arch_stipple.glb','legacy','standard')]
cases += [(f'{lighting}-{art}','assets/demo/m7b-foliage-v6/v6-courtyard.glb',lighting,art) for lighting in ('lit','shadow') for art in ('standard','hybrid','painterly')]
for case,asset,lighting,art in cases:
    for version,exe in [('before',old),('current',Path('./build/debug/painter_engine').resolve())]:
        log=out/f'{case}-{version}.log'
        args=[str(exe),'--asset',asset,'--lighting',lighting,'--art',art]
        if case!='legacy': args += ['--courtyard-view','eye']
        with log.open('w') as f:
            p=sp.Popen(['stdbuf','-oL',*args],stdout=f,stderr=sp.STDOUT,env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'))
            try:
                for _ in range(200):
                    if 'Swapchain:' in log.read_text(): break
                    if p.poll() is not None: raise RuntimeError(log.read_text())
                    time.sleep(.05)
                else: raise RuntimeError('swapchain timeout')
                time.sleep(.7)
                win=sp.check_output(['./build/qa/window-v6','Painter Engine','id'],text=True).strip()
                sp.run(['import','-window',win,str(out/f'{case}-{version}.png')],check=True,timeout=10)
                sp.run(['./build/qa/window-v6','Painter Engine','close'],check=True,timeout=10)
                if p.wait(timeout=10): raise RuntimeError(log.read_text())
            finally:
                if p.poll() is None:p.terminate();p.wait(timeout=5)
        if '[Vulkan validation]' in log.read_text(): raise RuntimeError(log.read_text())
    a=Image.open(out/f'{case}-before.png').convert('RGB'); b=Image.open(out/f'{case}-current.png').convert('RGB')
    if a.size!=b.size: raise RuntimeError('capture size mismatch')
    bbox=ImageChops.difference(a,b).getbbox()
    print(case,'identical' if bbox is None else 'DIFFERENT '+str(bbox),flush=True)
    if bbox is not None: raise RuntimeError('historical output changed')
