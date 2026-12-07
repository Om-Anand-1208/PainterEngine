"""Run bounded, explicitly requested app presets; save only allowlisted metrics.

Uses no force-stop, system setting changes, private file access or log clearing.
Stops and backgrounds the app at severe thermal status or battery >=43 C.
"""
import argparse, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image

parser=argparse.ArgumentParser()
parser.add_argument('--adb',default='adb')
parser.add_argument('--output',type=Path,required=True)
parser.add_argument('--repeats',type=int,default=3)
parser.add_argument('--limit',type=int,default=0,help='Optional maximum number of preset cases')
parser.add_argument('--extra-art',action='store_true',help='Compare hybrid and painterly on arch, tree and temple')
args=parser.parse_args()
if not 1<=args.repeats<=3: raise SystemExit('repeats must be in [1,3]')
args.output.mkdir(parents=True,exist_ok=True)
def adb(*command,binary=False):
    p=subprocess.run([args.adb,*command],capture_output=True,timeout=30,check=True)
    return p.stdout if binary else p.stdout.decode(errors='replace')
def logs(): return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def thermal():
    s=adb('shell','dumpsys','thermalservice'); b=adb('shell','dumpsys','battery')
    status=re.search(r'Thermal Status:\s*(\d+)',s);temp=re.search(r'^\s*temperature:\s*(\d+)',b,re.M)
    if not status or not temp: raise RuntimeError('thermal or battery temperature unavailable')
    result={'thermal_status':int(status.group(1)),'battery_c':int(temp.group(1))/10}
    if result['thermal_status']>=3 or result['battery_c']>=43:
        adb('shell','input','keyevent','KEYCODE_HOME')
        raise RuntimeError('Stopped: severe thermal status or battery temperature >=43 C')
    return result
def app_foreground():
    text=adb('shell','dumpsys','activity','activities')
    return any('org.painterengine.mobile/' in line and ('mResumedActivity' in line or 'topResumedActivity' in line or 'ResumedActivity' in line) for line in text.splitlines())
def screenshot(path):
    if not app_foreground(): return False
    data=adb('exec-out','screencap','-p',binary=True)
    image=Image.open(io.BytesIO(data)).convert('RGB')
    if image.size!=(1600,720):return False
    # Exclude Android status/notification and navigation areas from published evidence.
    image.crop((0,75,1600,675)).save(path)
    return True
def memory():
    text=adb('shell','dumpsys','meminfo','org.painterengine.mobile')
    match=re.search(r'TOTAL PSS:\s*([\d,]+)',text)
    return int(match.group(1).replace(',','')) if match else None
def summaries(lines):
    values=[]
    for line in lines:
        if 'PAINTER_SUMMARY ' not in line:continue
        fields=dict(x.split('=',1) for x in line.split('PAINTER_SUMMARY ',1)[1].split() if '=' in x)
        if fields.get('kind') in ('wall','gpu'):
            values.append({'kind':fields['kind'],'n':int(fields['n']),**{k:float(fields[k]) for k in ('median','p95','p99','max','miss','mean')}})
    return values

cases=[]
for scene in ('arch','tree','temple','valley'):
    for lighting,shadow,atmos in [('lit','512','off'),('shadow','512','off'),('shadow','1024','off'),('shadow','512','daylight')]:
        cases.append((scene,lighting,shadow,atmos,'standard'))
for art in ('hybrid','painterly'):
    cases.append(('valley','shadow','512','daylight',art))
if args.extra_art:
    cases=[(scene,'shadow','512','daylight',art) for scene in ('arch','tree','temple') for art in ('hybrid','painterly')]
if args.limit:
    if args.limit<1: raise SystemExit('limit must be positive')
    cases=cases[:args.limit]
results=[]
try:
 for repeat in range(1,args.repeats+1):
  for scene,lighting,shadow,atmos,art in cases:
    config={'scene':scene,'lighting':lighting,'shadow':shadow,'atmosphere':atmos,'art':art,'repeat':repeat}
    old_boots=[line for line in logs() if 'PAINTER_BOOT ' in line]; before=old_boots[-1] if old_boots else None; start_thermal=thermal()
    command=['shell','am','start','-n','org.painterengine.mobile/.PainterActivity']
    for k,v in [('painter_scene',scene),('painter_lighting',lighting),('painter_shadow_size',shadow),('painter_atmosphere',atmos),('painter_art',art),('painter_run','short')]: command += ['--es',k,v]
    adb(*command); deadline=time.monotonic()+90; boot=None; captured=False; pss=None; last_thermal=start_thermal; next_thermal=0
    while time.monotonic()<deadline:
        lines=logs(); boots=[i for i,line in enumerate(lines) if 'PAINTER_BOOT ' in line]
        if boots and lines[boots[-1]]!=before:
            boot=lines[boots[-1]:]
            expected=f'PAINTER_BOOT scene={scene} lighting={lighting} art={art} atmosphere={atmos} shadow={shadow} run=short'
            if expected not in boot[0]: raise RuntimeError('Unexpected scene launched: '+boot[0])
            if not captured and repeat==1 and any('PAINTER_SURFACE ' in x for x in boot):
                time.sleep(.35)
                captured=screenshot(args.output/f'{scene}-{lighting}-{shadow}-{atmos}-{art}.png')
            if pss is None and any('PAINTER_SURFACE ' in x for x in boot): pss=memory()
            values=summaries(boot)
            if sum(x['kind']=='wall' for x in values)>=2 and sum(x['kind']=='gpu' for x in values)>=2:
                break
        if time.monotonic()>=next_thermal: last_thermal=thermal();next_thermal=time.monotonic()+5
        time.sleep(.6)
    else: raise RuntimeError('Timed out waiting for complete bounded run: '+str(config))
    last_thermal=thermal()
    results.append({**config,'start_thermal':start_thermal,'end_thermal':last_thermal,'pss_kib':pss,'summaries':values,'screenshot_captured':captured})
    (args.output/'short-runs.json').write_text(json.dumps(results,indent=2)+'\n')
    print('completed',scene,lighting,shadow,atmos,art,'run',repeat,'battery C',last_thermal['battery_c'],flush=True)
    time.sleep(1.5)
except Exception as error:
    (args.output/'short-failure.txt').write_text(str(error)+'\n')
    print('STOPPED:',error,flush=True)
    raise
