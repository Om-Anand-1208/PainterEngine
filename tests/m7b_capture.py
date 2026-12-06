from pathlib import Path
import os, subprocess as sp, time
root=Path('docs/evidence/m7b')
for name,path in [('old','assets/demo/m7a/ruined_courtyard.glb')]+[(v,'assets/demo/m7b/courtyard-rock-'+v+'.glb') for v in ('raw','soft','fragmented','moss')]:
 for view in ('overview','close','grazing'):
    log=root/f'{name}-{view}.log';args=['./build/debug/painter_engine','--asset',path,'--lighting','shadow','--art','standard','--courtyard-view',view]
    with log.open('w') as f:
        proc=sp.Popen(['stdbuf','-oL',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=sp.STDOUT)
        try:
            for _ in range(140):
                if 'Swapchain:' in log.read_text(): break
                if proc.poll() is not None: raise RuntimeError(log.read_text())
                time.sleep(.05)
            time.sleep(.4);win=sp.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip()
            sp.run(['import','-window',win,str(root/f'{name}-{view}.png')],check=True,timeout=10)
            sp.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5)
            assert proc.wait(timeout=10)==0 and '[Vulkan validation]' not in log.read_text()
        finally:
            if proc.poll() is None:proc.terminate();proc.wait(timeout=5)
    print(name,view,flush=True)
