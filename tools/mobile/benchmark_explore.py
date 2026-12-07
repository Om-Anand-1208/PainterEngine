"""Nine short interleaved phone runs; reports independent 300-frame windows."""
import argparse,json,re,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
def adb(*args):return subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout.decode(errors='replace')
def log():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def thermal():
 b=adb('shell','dumpsys','battery');t=adb('shell','dumpsys','thermalservice');x=re.search(r'^\s*temperature:\s*(\d+)',b,re.M);y=re.search(r'Thermal Status:\s*(\d+)',t)
 if not x or not y:raise RuntimeError('thermal readings unavailable')
 c=int(x[1])/10;s=int(y[1]);
 if c>=40 or s>=3:raise RuntimeError('thermal safety stop')
 return {'battery_c':c,'thermal_status':s}
rows=[]
try:
 for repeat in range(3):
  for mode in ('control','tps','fps'):
   therm=thermal();adb('shell','am','force-stop','org.painterengine.mobile');started=time.time()
   adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_lighting','shadow','--es','painter_shadow_size','512','--es','painter_atmosphere','daylight','--es','painter_art','standard','--es','painter_run','short','--es','painter_explore','off' if mode=='control' else 'on')
   deadline=time.monotonic()+40;tapped=False; ps=None
   while time.monotonic()<deadline:
    lines=[x for x in log() if re.match(r'^\d+\.\d+',x.lstrip()) and float(x.split()[0])>=started]
    ready=any('PAINTER_SESSION generation=1 first_frame' in x for x in lines)
    if ready and mode=='fps' and not tapped:
     adb('shell','input','tap','1424','166');tapped=True
    if ready and ps is None:
     mem=adb('shell','dumpsys','meminfo','org.painterengine.mobile');m=re.search(r'TOTAL PSS:\s*([\d,]+)',mem);ps=int(m[1].replace(',','')) if m else None
    windows=[]
    for x in lines:
     if 'PAINTER_SUMMARY ' not in x:continue
     d=dict(z.split('=',1) for z in x.split('PAINTER_SUMMARY ',1)[1].split() if '=' in z)
     if d.get('kind') in ('wall','gpu') and int(d.get('n',0))==300:windows.append({k:(v if k=='kind' else float(v)) for k,v in d.items()})
    if len({x['kind'] for x in windows})==2 and (mode!='fps' or any('event=toggle view=first' in x for x in lines)):break
    time.sleep(.25)
   else:raise RuntimeError('missing 300-frame windows or FPS toggle for '+mode)
   row={'repeat':repeat+1,'mode':mode,'pss_kib':ps,**therm,'windows':windows};rows.append(row);(a.output/'runs.json').write_text(json.dumps(rows,indent=2)+'\n');print('measured',repeat+1,mode,flush=True)
except Exception as e:
 (a.output/'failure.txt').write_text(str(e)+'\n');print('FAILED:',e,flush=True);raise
finally:
 try:adb('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
