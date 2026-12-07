"""Measure Android activity launch and point-in-time app PSS; no force-stop."""
import argparse,json,re,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);a=p.parse_args()
def adb(*c):return subprocess.run([a.adb,*c],capture_output=True,text=True,check=True,timeout=45).stdout
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def thermal():
    s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
    t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
    if not s or not t or int(s.group(1))>=3 or int(t.group(1))>=430:
        adb('shell','input','keyevent','KEYCODE_HOME');raise RuntimeError('Thermal reading unavailable or safety stop')
results=[]
for scene in ('arch','tree','temple','valley'):
    thermal()
    old=[x for x in logs() if 'PAINTER_BOOT ' in x]; before=old[-1] if old else None
    start=time.monotonic()
    out=adb('shell','am','start','-W','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene',scene,'--es','painter_lighting','shadow','--es','painter_shadow_size','512','--es','painter_atmosphere','daylight','--es','painter_art','standard','--es','painter_run','short')
    returned_ms=1000*(time.monotonic()-start)
    times={}
    for name,value in re.findall(r'^\s*(ThisTime|TotalTime|WaitTime):\s*(\d+)',out,re.M):times[name+'_ms']=int(value)
    deadline=time.monotonic()+90;pss=None;boot=None;next_thermal=0
    while time.monotonic()<deadline:
        if time.monotonic()>=next_thermal:thermal();next_thermal=time.monotonic()+5
        lines=logs();boots=[i for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x]
        if boots and lines[boots[-1]]!=before:
            boot=lines[boots[-1]:]
            if f'scene={scene} ' not in boot[0]:raise RuntimeError('Unexpected scene')
            if pss is None and any('PAINTER_SURFACE ' in x for x in boot):
                time.sleep(.5);m=re.search(r'TOTAL PSS:\s*([\d,]+)',adb('shell','dumpsys','meminfo','org.painterengine.mobile'))
                if m:pss=int(m.group(1).replace(',',''))
            if sum('PAINTER_SUMMARY kind=wall' in x for x in boot)>=2:break
        time.sleep(.6)
    else:raise RuntimeError('Timed out: '+scene)
    results.append({'scene':scene,'activity_manager':times,'adb_roundtrip_ms':round(returned_ms,2),'point_in_time_pss_kib':pss})
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(results,indent=2)+'\n')
    print(scene,'activity launch',times,'PSS KiB',pss,flush=True);time.sleep(1.5)
