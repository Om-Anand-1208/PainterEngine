from pathlib import Path
import os, subprocess

out=Path('docs/evidence/m8a')
out.mkdir(parents=True,exist_ok=True)
for run in range(1,4):
    for mode,flags in [('off',[]),('daylight',['--environment','daylight'])]:
        path=out/f'benchmark-{mode}-{run}.log'
        args=['./build/release/painter_engine','--frames','150','--benchmark','--asset','assets/demo/m8a/valley-courtyard.glb','--lighting','shadow','--art','standard','--courtyard-view','eye','--foliage-mips','ordinary',*flags]
        with path.open('w') as f:
            subprocess.run(args,env=dict(os.environ,SDL_VIDEO_DRIVER='wayland'),stdout=f,stderr=subprocess.STDOUT,check=True)
        print(path,flush=True)
