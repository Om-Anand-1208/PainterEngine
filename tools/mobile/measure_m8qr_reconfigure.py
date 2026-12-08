#!/usr/bin/env python3
"""Measure host-observed touch-to-commit latency without changing phone settings."""
import argparse,json,re,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
app='org.painterengine.mobile';pref='files/painter-assets/quality.cfg'
def adb(*args,input=None,binary=False):
    out=subprocess.run([a.adb,*args],input=input,capture_output=True,check=True,timeout=30).stdout
    return out if binary else out.decode(errors='replace')
def lines(mark):return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
def foreground():return any(app+'/' in x and ('topResumedActivity' in x or 'mResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
def wait(fn,timeout=45):
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        value=fn()
        if value:return value
        time.sleep(.1)
    raise RuntimeError('Timed out waiting for app event')
def thermal():
    s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'));t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
    if not s or not t:raise RuntimeError('Missing thermal data')
    result={'status':int(s[1]),'battery_c':int(t[1])/10}
    if result['status']>=3 or result['battery_c']>=40:raise RuntimeError('Thermal stop')
    return result
def pss():
    m=re.search(r'TOTAL PSS:\s*([\d,]+)',adb('shell','dumpsys','meminfo',app))
    if not m:raise RuntimeError('Missing PSS')
    return int(m[1].replace(',',''))
result={'transitions':[]};original=None
try:
    result['start_thermal']=thermal();original=adb('shell','run-as',app,'cat',pref,binary=True)
    adb('shell','am','force-stop',app);mark=time.time()
    adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','pool','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium')
    wait(lambda:foreground() and any('PAINTER_SESSION' in x and 'first_frame' in x for x in lines(mark)))
    wsi=[x.split('PAINTER_WSI generation=',1)[1].strip() for x in lines(mark) if 'PAINTER_WSI generation=' in x][-1]
    adb('shell','input','tap','1032','144');time.sleep(.8)
    for tier,x in (('ultra','1168'),('low','400'),('medium','656')):
        thermal();before=pss();old=sum('PAINTER_QUALITY_COMMIT ' in x for x in lines(mark));start=time.monotonic()
        adb('shell','input','tap',x,'277')
        def committed():
            ls=lines(mark);commits=[x.split('PAINTER_QUALITY_COMMIT ',1)[1].strip() for x in ls if 'PAINTER_QUALITY_COMMIT ' in x]
            qualities=[x.split('PAINTER_QUALITY ',1)[1] for x in ls if 'PAINTER_QUALITY ' in x]
            return commits[-1] if len(commits)>old and qualities and qualities[-1].startswith('tier='+tier+' ') else None
        event=wait(committed);elapsed=(time.monotonic()-start)*1000
        metrics=dict(item.split('=',1) for item in event.split() if '=' in item)
        if not foreground() or metrics.get('wsi')!=wsi:raise RuntimeError('Foreground or swapchain changed')
        result['transitions'].append({'tier':tier,'wsi_generation':int(wsi),'host_touch_to_observed_commit_ms':round(elapsed,2),'native_reconfigure_ms':float(metrics['cpu_ms']),'candidate_image_overlap_bytes':int(metrics['image_peak_bytes']),'pss_before_kib':before,'pss_after_kib':pss()})
    result['end_thermal']=thermal();result['passed']=True
except Exception as e:result['failure']=str(e);print('FAILED:',e,flush=True)
finally:
    try:
        if original is not None:
            adb('shell','run-as',app,'tee',pref,input=original)
            result['preference_restored']=adb('shell','run-as',app,'cat',pref,binary=True)==original
    except Exception as e:result['restoration_error']=str(e);result['passed']=False
    try:adb('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
    (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
if not result.get('passed') or not result.get('preference_restored'):raise SystemExit(1)
print('PASS touch-to-observed-commit measurements and stable WSI')
