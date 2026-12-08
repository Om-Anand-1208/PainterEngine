"""Short 1x/3x app-side MotionEvent comparison; no physical-gesture claim."""
import argparse,hashlib,json,re,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);p.add_argument('--repeats',type=int,default=3);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
if not 1<=a.repeats<=3:raise SystemExit('repeats must be 1..3')
def adb(*x):return subprocess.run([a.adb,*x],capture_output=True,check=True,timeout=30).stdout.decode(errors='replace')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def temp():
 b=adb('shell','dumpsys','battery');t=adb('shell','dumpsys','thermalservice');x=re.search(r'^\s*temperature:\s*(\d+)',b,re.M);y=re.search(r'Thermal Status:\s*(\d+)',t)
 if not x or not y:raise RuntimeError('thermal data missing')
 value={'battery_c':int(x[1])/10,'thermal_status':int(y[1])}
 if value['battery_c']>=40 or value['thermal_status']>=3:raise RuntimeError('thermal safety stop')
 return value
runs=[]
try:
 for rep in range(1,a.repeats+1):
  for zoom in (1,3):
   thermal=temp();adb('shell','am','force-stop','org.painterengine.mobile');old=set(x for x in logs() if 'PAINTER_BOOT ' in x)
   cmd=['shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_lighting','shadow','--es','painter_shadow_size','512','--es','painter_atmosphere','daylight','--es','painter_art','standard','--es','painter_daylight_style','anime','--es','painter_effects','off','--es','painter_phase','0']
   if zoom==3:cmd+=['--es','painter_probe','spread3']
   adb(*cmd);deadline=time.monotonic()+50;chosen=None;nexttemp=0
   while time.monotonic()<deadline:
    lines=logs();boots=[(i,x) for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x and x not in old]
    if boots:
     rows=lines[boots[-1][0]:];zoomlog=[x for x in rows if 'PAINTER_ZOOM factor=3.00000' in x]
     threshold=float(zoomlog[-1].split()[0])+5 if zoom==3 and zoomlog else float(boots[-1][1].split()[0])
     values=[]
     for line in rows:
      if 'PAINTER_SUMMARY ' not in line or float(line.split()[0])<threshold:continue
      f=dict(z.split('=',1) for z in line.split('PAINTER_SUMMARY ',1)[1].split() if '=' in z)
      if f.get('kind') in ('gpu','wall') and f.get('n')=='300': values.append({'kind':f['kind'],**{k:float(f[k]) for k in ('median','p95','p99','max','miss','mean')}})
     if (zoom==1 or zoomlog) and {v['kind'] for v in values}=={'gpu','wall'}:
      chosen=[next(v for v in values if v['kind']==k) for k in ('gpu','wall')];break
    if time.monotonic()>=nexttemp:temp();nexttemp=time.monotonic()+5
    time.sleep(.4)
   if not chosen:raise RuntimeError('missing full window after requested zoom')
   runs.append({'repeat':rep,'zoom':zoom,'start_thermal':thermal,'end_thermal':temp(),'windows':chosen})
   (a.output/'runs.json').write_text(json.dumps(runs,indent=2)+'\n');print('measured',zoom,'x run',rep,flush=True)
finally:
 try:adb('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
