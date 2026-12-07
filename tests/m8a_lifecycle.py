from pathlib import Path
import subprocess as sp, time, os, re
from PIL import Image, ImageChops
root = Path('docs/evidence/m8a')
helper = './build/qa/window-v6'
def action(*args):
    return sp.check_output([helper, 'Painter Engine', *args], text=True).strip()
for mode,flags in [('forward', []), ('reverse', ['--reverse-draw-order'])]:
    log=root/('lifecycle-'+mode+'.log')
    with log.open('w') as f:
        p=sp.Popen(['stdbuf','-oL','./build/debug/painter_engine','--asset','assets/demo/m8a/valley-courtyard.glb','--environment','daylight','--shadow-fit','local','--foliage-mips','ordinary','--lighting','shadow','--art','painterly',*flags],env=dict(os.environ, SDL_VIDEO_DRIVER='x11', VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=sp.STDOUT)
        try:
            for _ in range(100):
                if 'Swapchain:' in log.read_text(): break
                if p.poll() is not None: raise RuntimeError(log.read_text())
                time.sleep(.05)
            win=action('id')
            for width,height in [(880,600),(1024,640),(800,600),(960,600)]:
                action('resize',str(width),str(height))
                time.sleep(.20)
            action('min')
            for _ in range(100):
                if 'Presentation suspended' in log.read_text(): break
                if p.poll() is not None: raise RuntimeError(log.read_text())
                time.sleep(.05)
            assert 'Presentation suspended' in log.read_text(), log.read_text()
            time.sleep(.5)
            action('restore')
            for _ in range(80):
                if 'Presentation resumed' in log.read_text(): break
                time.sleep(.05)
            assert 'Presentation resumed' in log.read_text()
            time.sleep(.25)
            sp.run(['import','-window',win,str(root/('lifecycle-courtyard-'+mode+'.png'))],timeout=5,check=True)
            action('close')
            assert p.wait(timeout=8)==0
            contents = log.read_text()
            assert '[Vulkan validation]' not in contents
            initial = re.search(r'Textures: (\d+) images, (\d+) texture combinations,', contents)
            final = re.search(r'Texture lifetime totals: (\d+) image uploads, (\d+) descriptor allocations, (\d+) descriptor updates', contents)
            assert initial and final and final.groups() == (initial[1], initial[2], initial[2]), contents
            assert contents.count('Swapchain:') >= 3, contents
        finally:
            if p.poll() is None: p.terminate(); p.wait(timeout=5)
    print(log.read_text())
a,b=[Image.open(root/('lifecycle-courtyard-'+n+'.png')).convert('RGB') for n in ['forward','reverse']]
assert a.size==b.size==(960,600)
diff=ImageChops.difference(a,b)
print('Difference bounding box:', diff.getbbox())
