import json,tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from crown_growth import generate, validate
from motion_probe import poses,compare
for seed in (817,821,941):
    g=generate(seed);validate(g);assert g==generate(seed)
    print('crown deterministic and valid',seed,len(g['positions']),len(g['cards']),g['remaining_targets'])
assert poses(240)==poses(240) and len(poses(240))==240
with tempfile.TemporaryDirectory() as t:
    a=Path(t)/'a';b=Path(t)/'b';a.mkdir();b.mkdir()
    for i in range(2):
        x=np.array([[255,0],[0,0]],dtype=np.uint8);y=x.copy();y[1,1]=255*i
        Image.fromarray(x).save(a/f'{i:03}.png');Image.fromarray(y).save(b/f'{i:03}.png')
    r=compare(a,b);assert r[0][5]==1 and r[1][4]==1 and r[1][5]==.5 and r[1][-1]==1
print('motion path determinism and paired mask metrics PASS (synthetic masks only)')
