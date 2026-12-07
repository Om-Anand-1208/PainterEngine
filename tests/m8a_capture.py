from pathlib import Path
import os, subprocess as sp, time

out=Path(os.environ.get('M8A_CAPTURE_DIR','docs/evidence/m8a'))
out.mkdir(parents=True,exist_ok=True)
for view in ('eye','overview'):
    modes=[('off',[]),('sky',['--environment','daylight','--fog-density','0']),('fog',['--environment','daylight'])]
    if not os.environ.get('M8A_CAPTURE_MINIMAL'):
        modes += [('local-512',['--environment','daylight','--shadow-fit','local','--shadow-size','512']),('full-512',['--environment','daylight','--shadow-fit','full','--shadow-size','512']),('local-1024',['--environment','daylight','--shadow-fit','local','--shadow-size','1024'])]
    for mode,flags in modes:
        name=f'{view}-{mode}'
        with (out/(name+'.log')).open('w') as f:
            p=sp.Popen(['stdbuf','-oL','./build/debug/painter_engine','--asset','assets/demo/m8a/valley-courtyard.glb','--lighting','shadow','--art','standard','--courtyard-view',view,*flags],stdout=f,stderr=sp.STDOUT,env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'))
            try:
                for _ in range(200):
                    if 'Swapchain:' in (out/(name+'.log')).read_text(): break
                    if p.poll() is not None: raise RuntimeError((out/(name+'.log')).read_text())
                    time.sleep(.05)
                else: raise RuntimeError('swapchain timeout')
                time.sleep(1)
                win=sp.check_output(['./build/qa/window-v6','Painter Engine','id'],text=True).strip()
                sp.run(['import','-window',win,str(out/(name+'.png'))],check=True,timeout=10)
                sp.run(['./build/qa/window-v6','Painter Engine','close'],check=True,timeout=10)
                if p.wait(timeout=10): raise RuntimeError((out/(name+'.log')).read_text())
            finally:
                if p.poll() is None: p.terminate(); p.wait(timeout=5)
        print(name,flush=True)
