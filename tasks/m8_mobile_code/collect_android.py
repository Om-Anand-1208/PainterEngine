"""Read-only ADB collection from an explicitly selected connected device.
No install, force-stop, settings changes, log clearing or permission changes."""
import argparse, pathlib, subprocess, time, json, re
def collect(serial,package,out,seconds=60,period=15):
    if not re.fullmatch(r"[a-zA-Z0-9_.]+",package):raise ValueError("invalid package")
    if seconds<0 or period<=0:raise ValueError("invalid duration")
    out=pathlib.Path(out);out.mkdir(parents=True,exist_ok=False)
    commands=[]
    def run(name,*args):
        command=["adb","-s",serial,*args]
        r=subprocess.run(command,capture_output=True,text=True,timeout=40)
        (out/(name+".txt")).write_text(r.stdout+"\nSTDERR:\n"+r.stderr)
        commands.append({"name":name,"returncode":r.returncode,"args":args})
        return r.stdout.strip() if r.returncode==0 else ""
    for prop in ("ro.product.model","ro.build.version.sdk","ro.product.cpu.abilist","ro.hardware"):
        run(prop,"shell","getprop",prop)
    run("vulkan_features","shell","pm","list","features")
    pid=run("pid","shell","pidof",package).split()
    start=time.monotonic();i=0
    while True:
        run(f"thermal-{i:03}","shell","dumpsys","thermalservice")
        run(f"memory-{i:03}","shell","dumpsys","meminfo",package)
        if time.monotonic()-start>=seconds:break
        time.sleep(min(period,max(0,seconds-(time.monotonic()-start))));i+=1
    if len(pid)==1 and pid[0].isdigit():
        run("app-log","logcat","-d","--pid="+pid[0],"-v","threadtime")
    else: commands.append({"name":"app-log","skipped":"no unique running app PID"})
    (out/"collection.json").write_text(json.dumps(commands,indent=2))
if __name__=="__main__":
    p=argparse.ArgumentParser()
    for name in ("serial","package","output"):p.add_argument("--"+name,required=True)
    p.add_argument("--seconds",type=int,default=60);p.add_argument("--period",type=int,default=15)
    a=p.parse_args();collect(a.serial,a.package,a.output,a.seconds,a.period)
