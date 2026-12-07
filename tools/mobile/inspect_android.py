"""Read-only, allowlisted Android hardware snapshot; never saves device IDs or raw dumps."""
import argparse
import json
import re
import subprocess
from pathlib import Path

parser=argparse.ArgumentParser()
parser.add_argument('--adb',default='adb')
parser.add_argument('--output',required=True,type=Path)
a=parser.parse_args()
def shell(*args):
    return subprocess.run([a.adb,'shell',*args],capture_output=True,text=True,timeout=30,check=True).stdout
props={k:shell('getprop',k).strip() for k in ('ro.product.manufacturer','ro.product.model','ro.build.version.release','ro.build.version.sdk','ro.product.cpu.abilist','ro.hardware')}
data=json.loads(shell('cmd','gpu','vkjson'))
if len(data['devices'])!=1: raise RuntimeError('expected one reported physical GPU')
gpu=data['devices'][0]; properties=gpu['properties']; limits=properties['limits']; features=gpu['features']; version=int(properties['apiVersion'])
driver=gpu.get('VK_KHR_driver_properties',{}).get('driverPropertiesKHR',{})
memory={}
for line in shell('cat','/proc/meminfo').splitlines():
    m=re.fullmatch(r'(MemTotal|MemAvailable|SwapTotal):\s+(\d+) kB',line.strip())
    if m: memory[m.group(1)+'_KiB']=int(m.group(2))
battery=shell('dumpsys','battery'); temp=re.search(r'^\s*temperature:\s*(\d+)',battery,re.M)
thermal=shell('dumpsys','thermalservice'); status=re.search(r'Thermal Status:\s*(\d+)',thermal)
surface=shell('dumpsys','SurfaceFlinger'); mode=re.search(r'activeMode=\{[^\n]*resolution=(\d+x\d+), vsyncRate=([0-9.]+) Hz',surface)
result={'properties':props,'gpu':{'name':properties['deviceName'],'vulkan_api':f'{version>>22}.{(version>>12)&1023}.{version&4095}',
 'driver_name':driver.get('driverName'),'driver_info':driver.get('driverInfo'),'driver_version':int(properties['driverVersion']),
 'limits':{k:limits.get(k) for k in ('maxImageDimension2D','maxPushConstantsSize','maxUniformBufferRange','maxBoundDescriptorSets','maxColorAttachments','timestampPeriod')},
 'textureCompressionASTC_LDR':bool(features.get('textureCompressionASTC_LDR')),'textureCompressionETC2':bool(features.get('textureCompressionETC2')),
 'queue_families':gpu.get('queues'),'memory_heaps':gpu['memory']['memoryHeaps'],
 'device_extensions':sorted(x['extensionName'] for x in gpu['extensions'])},
 'memory':memory,'display':{'physical_size':shell('wm','size').strip(),'active_resolution':mode.group(1) if mode else None,'active_refresh_hz':float(mode.group(2)) if mode else None},
 'battery_temperature_c':int(temp.group(1))/10 if temp else None,'thermal_status':int(status.group(1)) if status else None}
a.output.parent.mkdir(parents=True,exist_ok=True)
a.output.write_text(json.dumps(result,indent=2)+'\n')
print('Saved allowlisted hardware fields; no raw dumps or device identifiers.')
