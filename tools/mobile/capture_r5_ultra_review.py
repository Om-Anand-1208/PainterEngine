#!/usr/bin/env python3
"""Capture phone-rendered R5 art review views, checking foreground and temperature."""
import argparse
import io
import json
import re
import subprocess
import time
from pathlib import Path

from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument('--adb', default='adb')
parser.add_argument('--output', required=True, type=Path)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=False)
app = 'org.painterengine.mobile'
result = {'scene': 'jungle-r5-art', 'quality': 'ultra', 'fps_cap': 30,
          'water_style': 'clear', 'wind': 'breeze', 'captures': []}

def adb(*arguments, binary=False):
    data = subprocess.run([args.adb, *arguments], capture_output=True, check=True, timeout=40).stdout
    return data if binary else data.decode(errors='replace')

def safe():
    battery = re.search(r'^\s*temperature:\s*(\d+)', adb('shell', 'dumpsys', 'battery'), re.M)
    thermal = re.search(r'Thermal Status:\s*(\d+)', adb('shell', 'dumpsys', 'thermalservice'))
    if not battery or not thermal:
        raise RuntimeError('Thermal readings unavailable')
    c, status = int(battery[1]) / 10, int(thermal[1])
    if c >= 40 or status >= 3:
        raise RuntimeError('Thermal safety stop')
    return {'battery_c': c, 'thermal_status': status}

def logs(mark):
    lines = adb('logcat', '-d', '-v', 'epoch', '-s', 'PainterEngine:I', '*:S').splitlines()
    return [line for line in lines if re.match(r'^\s*\d+\.\d+', line) and float(line.split()[0]) >= mark]

def foreground():
    return any(app + '/' in line and ('topResumedActivity' in line or 'mResumedActivity' in line)
               for line in adb('shell', 'dumpsys', 'activity', 'activities').splitlines())

def capture(name, description):
    thermal = safe()
    if not foreground():
        raise RuntimeError('PainterEngine lost foreground before ' + name)
    im = Image.open(io.BytesIO(adb('exec-out', 'screencap', '-p', binary=True))).convert('RGB')
    if im.size != (1600, 720):
        raise RuntimeError('Unexpected screen size: ' + str(im.size))
    im.crop((0, 75, 1600, 675)).save(args.output / (name + '.png'))
    result['captures'].append({'image': name + '.png', 'description': description, **thermal})
    (args.output / 'captures.json').write_text(json.dumps(result, indent=2) + '\n')
    print('Captured', name, flush=True)

def swipe(x0, y0, x1, y1, milliseconds=350):
    safe()
    adb('shell', 'input', 'swipe', str(x0), str(y0), str(x1), str(y1), str(milliseconds))
    time.sleep(.6)

def reset():
    adb('shell', 'input', 'tap', '1152', '166')
    time.sleep(.7)

try:
    result['start_thermal'] = safe()
    adb('shell', 'am', 'force-stop', app)
    mark = time.time()
    adb('shell', 'am', 'start', '-n', app + '/.PainterActivity', '--es', 'painter_scene', 'jungle-r5-art',
        '--es', 'painter_run', 'interactive', '--es', 'painter_explore', 'on', '--es', 'painter_quality', 'ultra',
        '--es', 'painter_fps_cap', '30', '--es', 'painter_water_style', 'clear', '--es', 'painter_wind', 'breeze')
    deadline = time.monotonic() + 70
    while time.monotonic() < deadline:
        lines = logs(mark)
        if foreground() and any('PAINTER_POSE event=first_frame' in x for x in lines) and any('PAINTER_QUALITY tier=ultra' in x for x in lines):
            break
        time.sleep(.5)
    else:
        raise RuntimeError('Ultra scene did not render in foreground')
    result['quality_log'] = next(x.split('PainterEngine:', 1)[-1].strip() for x in lines if 'PAINTER_QUALITY tier=ultra' in x)
    result['scale_log'] = next((x.split('PainterEngine:', 1)[-1].strip() for x in lines if 'PAINTER_SCALE requested=' in x), 'not logged')
    result['initial_pose'] = next(x.split('PainterEngine:', 1)[-1].strip() for x in lines if 'PAINTER_POSE event=first_frame' in x)
    time.sleep(1)
    capture('01-lake-spawn', 'Initial lake, shoreline, temple and distant mountains')
    swipe(1100, 280, 1350, 280)
    capture('02-look-side', 'First side view from the starting shore')
    reset()
    swipe(1250, 280, 1000, 280)
    capture('03-look-other-side', 'Opposite side view from the starting shore')
    reset()
    swipe(1300, 300, 1300, 150)
    capture('04-look-up', 'Sky and upper silhouettes from the shore')
    reset()
    swipe(1300, 200, 1300, 370)
    capture('05-look-down', 'Near shore, ground and nearby foliage')
    reset()
    swipe(208, 547, 208, 425, 6500)
    capture('06-water-entry', 'Shore and water after forward movement')
    swipe(208, 547, 208, 425, 6000)
    capture('07-lake-surface', 'Water surface looking toward far shore')
    adb('shell', 'input', 'tap', '1008', '547')
    time.sleep(1.5)
    capture('08-underwater', 'View after requesting dive')
    adb('shell', 'input', 'tap', '1200', '547')
    time.sleep(1.5)
    swipe(208, 547, 208, 425, 9000)
    capture('09-far-shore', 'Water surface and far shore after resurfacing')
    swipe(208, 547, 208, 425, 9000)
    capture('10-ruin-approach', 'View of ruins from water near the opposite shore')
    swipe(1300, 300, 1300, 150)
    capture('11-ruin-look-up', 'Upper ruin and skyline looking up from water near the opposite shore')
    result['end_thermal'] = safe()
    result['completed'] = True
except Exception as exc:
    result['completed'] = False
    result['failure'] = str(exc)
    print('Capture stopped:', exc, flush=True)
finally:
    (args.output / 'captures.json').write_text(json.dumps(result, indent=2) + '\n')
if not result['completed']:
    raise SystemExit(1)
