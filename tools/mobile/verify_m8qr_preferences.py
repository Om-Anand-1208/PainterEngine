#!/usr/bin/env python3
"""Test corruption and save failure using only PainterEngine's private files."""
import argparse, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image

p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
app='org.painterengine.mobile';pref='files/painter-assets/quality.cfg';temp=pref+'.tmp'
def run(*args,input=None,binary=False,check=True):
    r=subprocess.run([a.adb,*args],input=input,capture_output=True,check=check,timeout=30)
    return r.stdout if binary else r.stdout.decode(errors='replace')
def logs(mark):
    return [line for line in run('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',line) and float(line.split()[0])>=mark]
def foreground():return any(app+'/' in x and ('topResumedActivity' in x or 'mResumedActivity' in x or 'ResumedActivity' in x) for x in run('shell','dumpsys','activity','activities').splitlines())
def wait(predicate):
    deadline=time.monotonic()+45
    while time.monotonic()<deadline:
        if predicate():return
        time.sleep(.25)
    raise RuntimeError('Timed out waiting for app event')
def write(data):run('shell','run-as',app,'tee',pref,input=data)
def boot(quality=None):
    run('shell','am','force-stop',app);mark=time.time()
    args=['shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','pool','--es','painter_run','interactive','--es','painter_explore','on']
    if quality:args+=['--es','painter_quality',quality]
    run(*args)
    wait(lambda:foreground() and any('PAINTER_SESSION' in x and 'first_frame' in x for x in logs(mark)))
    return mark
result={};original=None;made_dir=False
try:
    original=run('shell','run-as',app,'cat',pref,binary=True)
    write(b'm8q1 invalid-tier 30 1\n');mark=boot()
    lines=logs(mark)
    result['corrupt_ignored']=any('Ignoring invalid saved quality settings' in x for x in lines) and any('PAINTER_QUALITY tier=custom ' in x for x in lines)
    if not result['corrupt_ignored']:raise RuntimeError('Corrupt preference was not rejected as expected')
    write(original)
    run('shell','run-as',app,'mkdir',temp);made_dir=True
    mark=boot('medium');time.sleep(1)
    run('shell','input','tap','1032','144');time.sleep(.7);run('shell','input','tap','400','277')
    wait(lambda:any('PAINTER_QUALITY tier=low ' in x for x in logs(mark)))
    result['old_file_unchanged']=run('shell','run-as',app,'cat',pref,binary=True)==original
    result['low_committed']=any('PAINTER_QUALITY_COMMIT ' in x for x in logs(mark))
    if not result['old_file_unchanged'] or not result['low_committed']:raise RuntimeError('Save-failure behavior did not match expectations')
    if not foreground():raise RuntimeError('PainterEngine lost foreground')
    raw=run('exec-out','screencap','-p',binary=True);im=Image.open(io.BytesIO(raw)).convert('RGB')
    if im.size!=(1600,720):raise RuntimeError('Unexpected display size')
    im.crop((0,75,1600,675)).save(a.output/'save-failure.png')
    result['passed']=True
except Exception as e:
    result['failure']=str(e);print('FAILED:',e,flush=True)
finally:
    try:
        if made_dir:run('shell','run-as',app,'rmdir',temp)
        if original is not None:write(original)
        result['preference_restored']=original is not None and run('shell','run-as',app,'cat',pref,binary=True)==original
    except Exception as e:result['restoration_error']=str(e);result['passed']=False
    try:run('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
    (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
if not result.get('passed') or not result.get('preference_restored'):raise SystemExit(1)
print('PASS corrupt preference rejected; blocked save retained prior file and committed rendering; original restored')
