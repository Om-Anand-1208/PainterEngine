#!/usr/bin/env python3
"""Capture and crop phone-rendered entry-ring frames; raw video stays in temporary storage."""
import argparse,subprocess,time,re,io,json
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);args=p.parse_args();A=args.adb;app='org.painterengine.mobile';out=args.output;out.mkdir(parents=True,exist_ok=False)
def adb(*a):return subprocess.run([A,*a],capture_output=True,check=True,timeout=30).stdout.decode(errors='replace')
result={}
try:
 b=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M);t=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not b or not t or int(b[1])>=400 or int(t[1])>=3:raise RuntimeError('unsafe thermal status')
 adb('shell','am','force-stop',app);mark=time.time();adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','jungle-r4','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium');time.sleep(5)
 start=time.time();proc=subprocess.Popen([A,'shell','screenrecord','--time-limit','20','--bit-rate','4000000','/data/local/tmp/painter-r4-splash.mp4'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(1)
 adb('shell','input','swipe','208','547','208','425','12000');proc.wait(timeout=30)
 lines=adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines();events=[]
 for l in lines:
  if 'PAINTER_RIPPLE kind=impact' in l:
   stamp=float(l.split()[0])
   if stamp>=mark:events.append(stamp)
 if not events:raise RuntimeError('No entry event')
 local=Path('/tmp/painter-r4-splash.mp4');subprocess.run([A,'pull','/data/local/tmp/painter-r4-splash.mp4',str(local)],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
 ff=Path('build/tools/ffmpeg-reference/ffmpeg-7.0.2-amd64-static/ffmpeg')
 for i,offset in enumerate((.05,.15,.25,.4,.6)):
  stamp=max(0,events[0]-start+offset);b=subprocess.run([str(ff),'-loglevel','error','-ss',str(stamp),'-i',str(local),'-frames:v','1','-f','image2pipe','-vcodec','png','-'],capture_output=True,check=True).stdout
  im=Image.open(io.BytesIO(b)).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError(f'Unexpected size {im.size}')
  im.crop((0,75,1600,675)).save(out/f'entry-{i}.png')
 result={'passed':True,'event':True,'frames':5,'frame_spacing':'0.05, 0.15, 0.25, 0.4 and 0.6 seconds after event; capture startup alignment approximate'}
except Exception as e:result={'passed':False,'failure':str(e)}
finally:
 (out/'result.json').write_text(json.dumps(result,indent=2)+'\n')
 subprocess.run([A,'shell','am','force-stop',app],capture_output=True)
 subprocess.run([A,'shell','rm','/data/local/tmp/painter-r4-splash.mp4'],capture_output=True)
 Path('/tmp/painter-r4-splash.mp4').unlink(missing_ok=True)
print(json.dumps(result))
if not result['passed']:raise SystemExit(1)
