"""Append an independently generated static add-on to the exact R5 GLB.
Preserves old records, TRS transforms and buffer bytes; never overwrites input.
"""
import argparse, copy, hashlib, json, struct
from pathlib import Path
PIN="7f8b3e29bb67348546d6cd9b1ad73f5180e64c52b625fd226baadd31babdc726"
GROUPS=("bufferViews","accessors","images","samplers","textures","materials","meshes","nodes")
def unpack(b):
    magic,version,length=struct.unpack_from("<4sII",b)
    if (magic,version,length)!=(b"glTF",2,len(b)):raise ValueError("GLB header")
    n,kind=struct.unpack_from("<I4s",b,12)
    if kind!=b"JSON":raise ValueError("JSON chunk")
    d=json.loads(b[20:20+n]);size,kind=struct.unpack_from("<I4s",b,20+n)
    if kind!=b"BIN\0" or 28+n+size!=len(b):raise ValueError("BIN chunk")
    return d,b[28+n:]
def pack(d,raw):
    d["buffers"][0]["byteLength"]=len(raw)
    j=json.dumps(d,separators=(",",":"),sort_keys=True).encode()
    j+=b" "*(-len(j)%4);raw+=b"\0"*(-len(raw)%4)
    payload=struct.pack("<I4s",len(j),b"JSON")+j+struct.pack("<I4s",len(raw),b"BIN\0")+raw
    return struct.pack("<4sII",b"glTF",2,len(payload)+12)+payload
def merge(base,extra):
    d,b=unpack(base);a,raw=unpack(extra)
    for doc in (d,a):
        if len(doc["buffers"])!=1 or doc["buffers"][0].get("uri") or len(doc["scenes"])!=1 or doc.get("scene",0)!=0:raise ValueError("unsupported buffers/scenes")
    if set(a)-set(GROUPS)-{"asset","buffers","scene","scenes"}:raise ValueError("unsupported add-on")
    original=copy.deepcopy(d)
    out=bytearray(b[:d["buffers"][0]["byteLength"]]);out.extend(b"\0"*(-len(out)%4));offset=len(out)
    out.extend(raw[:a["buffers"][0]["byteLength"]])
    shifts={k:len(d.get(k,[])) for k in GROUPS}
    def bump(o,k,group):
        if k in o:o[k]+=shifts[group]
    for v in a["bufferViews"]:
        if v["buffer"]!=0 or "extensions" in v:raise ValueError("view")
        v["byteOffset"]=v.get("byteOffset",0)+offset
    for v in a["accessors"]:
        if "sparse" in v or "extensions" in v:raise ValueError("accessor")
        bump(v,"bufferView","bufferViews")
    for v in a["images"]:
        if "uri" in v:raise ValueError("external image")
        bump(v,"bufferView","bufferViews")
    for v in a["textures"]:bump(v,"source","images");bump(v,"sampler","samplers")
    for v in a["materials"]:
        if set(v)-{"name","pbrMetallicRoughness","alphaMode","alphaCutoff","doubleSided"}:raise ValueError("material")
        p=v["pbrMetallicRoughness"]
        if set(p)-{"baseColorTexture","baseColorFactor","metallicFactor","roughnessFactor"}:raise ValueError("PBR")
        bump(p.get("baseColorTexture",{}),"index","textures")
    for m in a["meshes"]:
        for p in m["primitives"]:
            if set(p)-{"attributes","indices","material","mode"} or p.get("mode",4)!=4:raise ValueError("primitive")
            for k in p["attributes"]:p["attributes"][k]+=shifts["accessors"]
            bump(p,"indices","accessors");bump(p,"material","materials")
    for n in a["nodes"]:
        if set(n)-{"name","mesh","translation","rotation","scale"}:raise ValueError("addon node")
        bump(n,"mesh","meshes")
    for k in GROUPS:d.setdefault(k,[]).extend(a.get(k,[]))
    d["scenes"][0]["nodes"].extend(n+shifts["nodes"] for n in a["scenes"][0]["nodes"])
    for k in GROUPS:
        assert d[k][:shifts[k]]==original.get(k,[])
    assert out[:original["buffers"][0]["byteLength"]]==b[:original["buffers"][0]["byteLength"]]
    assert sum(m.get("name")=="m8b_water_surface" for m in d["meshes"])==1
    result=pack(d,bytes(out))
    if len(result)>=64*1024**2:raise ValueError("asset exceeds existing loader size cap")
    return result
def main():
    p=argparse.ArgumentParser();p.add_argument("--base",type=Path,required=True);p.add_argument("--addon",type=Path,required=True);p.add_argument("--output",type=Path,required=True);a=p.parse_args()
    data=a.base.read_bytes()
    if hashlib.sha256(data).hexdigest()!=PIN:raise SystemExit("unexpected R5 source hash; inspect/rebase deliberately")
    result=merge(data,a.addon.read_bytes())
    if a.output.resolve() in (a.base.resolve(),a.addon.resolve()) or a.output.exists():raise SystemExit("output must be new")
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(result)
    print("composed",len(result),"bytes",hashlib.sha256(result).hexdigest())
if __name__=="__main__":main()
