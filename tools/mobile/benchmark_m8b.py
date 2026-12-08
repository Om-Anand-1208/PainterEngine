#!/usr/bin/env python3
"""Bounded matched controls on one authorized ADB device. No raw logs or IDs saved.
Run only after installing the updated APK. Force-stops PainterEngine only.
"""
import argparse, json, math, re, statistics, subprocess,time
from pathlib import Path
APP='org.painterengine.mobile'
CASES=[('pool','classic','off'),('pool','anime','off'),('pool','anime','clouds'),('pool','anime','water'),('pool','anime','all'),('valley','anime','off'),('valley','anime','clouds')]
def summary(line):
    fields=dict(s.split('=',1) for s in line.split('PAINTER_SUMMARY ',1)[1].split() if '=' in s)
    if fields.get('kind') not in ('gpu','wall'):return None
    vals={k:float(fields[k]) for k in ('median','p95','p99','max','miss','mean')}
    if not all(math.isfinite(v) and v>=0 for v in vals.values()):raise ValueError('invalid timing')
    return dict(kind=fields['kind'],n=int(fields['n']),**vals)
def main():
    p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);p.add_argument('--repeats',type=int,choices=[1,2,3],default=3);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
    def adb(*cmd):return subprocess.run([a.adb,*cmd],capture_output=True,check=True,timeout=25).stdout.decode(errors='replace')
    def thermal():
        s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'));t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
        if not s or not t:raise RuntimeError('Missing thermal data')
        v={'thermal_status':int(s[1]),'battery_c':int(t[1])/10}
        if v['thermal_status']>=3 or v['battery_c']>=40:raise RuntimeError('Thermal stop')
        return v
    runs=[]
    try:
        for rep in range(a.repeats):
            for scene,style,effects in CASES:
                start=thermal();adb('shell','am','force-stop',APP);mark=time.time()
                cmd=['shell','am','start','-n',APP+'/.PainterActivity']
                for k,v in dict(scene=scene,lighting='shadow',shadow_size='512',atmosphere='daylight',art='standard',run='short',explore='off',daylight_style=style,effects=effects,phase='0').items():cmd+=['--es','painter_'+k,v]
                adb(*cmd);deadline=time.monotonic()+90;next_check=0;pss=None
                while time.monotonic()<deadline:
                    lines=[]
                    for line in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines():
                        m=re.match(r'^\s*(\d+\.\d+)\s',line)
                        if m and float(m[1])>=mark:lines.append(line)
                    boot=any(f'PAINTER_BOOT scene={scene} lighting=shadow art=standard atmosphere=daylight shadow=512 run=short' in x for x in lines)
                    config=any(f'PAINTER_EFFECTS mode={effects} style={style}' in x for x in lines)
                    values=[summary(x) for x in lines if 'PAINTER_SUMMARY ' in x];values=[v for v in values if v and v['n']==300]
                    if boot and config and pss is None:
                        mem=adb('shell','dumpsys','meminfo',APP);m=re.search(r'TOTAL PSS:\s*([\d,]+)',mem)
                        if m:pss=int(m[1].replace(',',''))
                    if boot and config and {v['kind'] for v in values}=={'gpu','wall'}:break
                    if time.monotonic()>=next_check:thermal();next_check=time.monotonic()+5
                    time.sleep(.6)
                else:raise RuntimeError('Incomplete window or wrong preset; check device/host clock and logs locally')
                row=dict(scene=scene,style=style,effects=effects,repeat=rep+1,start_thermal=start,end_thermal=thermal(),sampled_pss_kib=pss,windows=values);runs.append(row)
                (a.output/'runs.json').write_text(json.dumps(runs,indent=2)+'\n');print(scene,style,effects,rep+1,flush=True)
        rows=[]
        for scene,style,effects in CASES:
            group=[r for r in runs if (r['scene'],r['style'],r['effects'])==(scene,style,effects)]
            for kind in ('gpu','wall'):
                vals=[next(v for v in r['windows'] if v['kind']==kind) for r in group];rows.append(dict(scene=scene,style=style,effects=effects,kind=kind,median_of_medians=statistics.median(v['median'] for v in vals),p95_min=min(v['p95'] for v in vals),p95_max=max(v['p95'] for v in vals)))
        (a.output/'summary.json').write_text(json.dumps(rows,indent=2)+'\n')
    finally:
        try:adb('shell','am','force-stop',APP)
        except Exception:pass
if __name__=='__main__':main()
