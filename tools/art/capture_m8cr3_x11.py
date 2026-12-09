#!/usr/bin/env python3
"""Capture only the PainterEngine X11 window for local visual comparison."""
import argparse,os,subprocess as sp,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('asset');p.add_argument('output',type=Path);p.add_argument('--view',default='eye',choices=('eye','grazing','overview','underwater'));p.add_argument('--water',action='store_true');p.add_argument('--art',default='standard',choices=('standard','anime'));p.add_argument('--shadow-filter',default='hard',choices=('hard','pcf4'));p.add_argument('--clouds',default='on',choices=('on','off'));p.add_argument('--sky-panorama');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
name=Path(a.asset).stem;log=a.output/(name+'.log')
with log.open('w') as f:
 args=['stdbuf','-oL','./build/debug/painter_engine','--asset',a.asset,'--courtyard-view',a.view,'--lighting','shadow','--art',a.art,'--shadow-filter',a.shadow_filter,'--environment','daylight','--daylight-style','anime','--clouds',a.clouds,'--effect-phase','0']
 if a.water:args+=['--water','on']
 if a.sky_panorama:args+=['--sky-panorama',a.sky_panorama]
 proc=sp.Popen(args,env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=sp.STDOUT)
 try:
  for _ in range(200):
   if 'Swapchain:' in log.read_text():break
   if proc.poll() is not None:raise RuntimeError(log.read_text())
   time.sleep(.05)
  else:raise RuntimeError('startup timeout')
  time.sleep(1)
  win=sp.check_output(['./build/qa/window-v6','Painter Engine','id'],text=True).strip()
  sp.run(['import','-window',win,str(a.output/(name+'.png'))],check=True,timeout=10)
  sp.run(['./build/qa/window-v6','Painter Engine','close'],check=True)
  if proc.wait(timeout=10)!=0 or '[Vulkan validation]' in log.read_text():raise RuntimeError(log.read_text())
  print('Captured',name)
 finally:
  if proc.poll() is None:proc.terminate();proc.wait(timeout=5)
