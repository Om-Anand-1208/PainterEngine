import csv,sys
from pathlib import Path
from PIL import Image

for name,maskname in [('uv','uv-order-diff.png'),('stone','stipple-order-diff.png'),('stagger','uv-stagger-diff.png')]:
    with Path(sys.argv[1],name+'-depth.csv').open() as stream:
        rows=list(csv.DictReader(stream))
    gpu={(int(row['x']),int(row['y'])) for row in rows}
    image=Image.open(Path(sys.argv[2],maskname)).convert('L')
    screenshot={(i%image.width,i//image.width) for i,value in enumerate(image.getdata()) if value}
    print(name,'gpu',len(gpu),'screenshot',len(screenshot),'intersection',len(gpu & screenshot),
          'only_gpu',len(gpu-screenshot),'only_screenshot',len(screenshot-gpu))
    if gpu != screenshot:
        raise SystemExit('Mask mismatch')
