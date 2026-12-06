from pathlib import Path
import os, subprocess
root=Path('docs/evidence/m6-refine')
env=dict(os.environ, SDL_VIDEO_DRIVER='wayland')
for run in range(1,4):
    for scene in ('lab-lit','lab-shadow','arch-shadow'):
        for mode in ('standard','painterly','hybrid'):
            args=['./build/final-release/painter_engine','--frames','150','--benchmark','--lighting', 'lit' if scene=='lab-lit' else 'shadow','--art',mode]
            if scene.startswith('lab'): args += ['--scene','art','--art-view','mid']
            else:
                args += ['--asset','assets/demo/m4/arch_stipple.glb']
                if mode!='standard': args += ['--art-profile','stone']
            path=root/f'final-{scene}-{mode}-{run}.log'
            with path.open('w') as f: subprocess.run(args,env=env,stdout=f,stderr=subprocess.STDOUT,check=True)
            print(path,flush=True)
