"""Structural APK audit only. Use Android zipalign and actual install for final validation."""
import argparse,zipfile,struct,json
from package_assets import SHADERS,SCENES
def elf_load_alignments(data):
    if len(data)<64 or data[:6]!=b"\x7fELF\x02\x01":raise ValueError("Not little-endian ELF64")
    machine=struct.unpack_from("<H",data,18)[0]
    phoff=struct.unpack_from("<Q",data,32)[0]
    entsize,count=struct.unpack_from("<HH",data,54)
    if entsize<56 or phoff+entsize*count>len(data):raise ValueError("Invalid ELF phdrs")
    align=[]
    for i in range(count):
        off=phoff+i*entsize
        if struct.unpack_from("<I",data,off)[0]==1:
            align.append(struct.unpack_from("<Q",data,off+48)[0])
    if not align:raise ValueError("No load segments")
    return machine,align
def audit(path):
    with zipfile.ZipFile(path) as z:
        bad=z.testzip()
        if bad:raise ValueError("Bad ZIP member "+bad)
        names=set(z.namelist())
        required={"lib/arm64-v8a/libmain.so","lib/arm64-v8a/libSDL3.so",
                  *("assets/shaders/"+s+".spv" for s in SHADERS),
                  *("assets/scenes/"+s for s in SCENES)}
        missing=sorted(required-names)
        native=[]
        for n in sorted(names):
            if n.startswith("lib/arm64-v8a/") and n.endswith(".so"):
                m,a=elf_load_alignments(z.read(n));native.append({"path":n,"machine":m,"load_alignments":a,"pass":m==183 and min(a)>=16384})
        return {"missing":missing,"native":native,"pass":not missing and bool(native) and all(x["pass"] for x in native)}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("apk");a=p.parse_args()
    result=audit(a.apk);print(json.dumps(result,indent=2));raise SystemExit(0 if result["pass"] else 1)
