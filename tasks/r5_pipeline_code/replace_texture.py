"""Explicit per-mesh base-colour substitution in static GLB. No geometry edits.
Never edits input. Preserve alpha mode/cutoff/sampler and base factor by default.
"""
import argparse, copy, hashlib, io, json
from pathlib import Path
from PIL import Image
from compose import unpack,pack
def replace(blob, mesh_name, png, reset_factor=False):
    d,b=unpack(blob)
    if mesh_name=="m8b_water_surface":raise ValueError("protected water")
    matches=[m for m in d["meshes"] if m.get("name")==mesh_name]
    if len(matches)!=1:raise ValueError("mesh name must be unique")
    mesh=matches[0]
    if len(mesh["primitives"])!=1:raise ValueError("one primitive required")
    p=mesh["primitives"][0];mat=copy.deepcopy(d["materials"][p["material"]])
    pbr=mat["pbrMetallicRoughness"];info=pbr["baseColorTexture"]
    if info.get("texCoord",0)!=0 or "TEXCOORD_0" not in p["attributes"]:raise ValueError("unsupported UV")
    if len(d["buffers"])!=1 or d["buffers"][0].get("uri"):raise ValueError("embedded buffer only")
    with Image.open(io.BytesIO(png)) as im:
        if im.format!="PNG" or im.width>2048 or im.height>2048 or im.mode not in ("RGB","RGBA"):
            raise ValueError("use RGB/RGBA PNG <=2048")
        if mat.get("alphaMode","OPAQUE")=="MASK" and im.mode!="RGBA":raise ValueError("MASK needs explicit alpha")
        im.load()
    raw=bytearray(b[:d["buffers"][0]["byteLength"]]);raw.extend(b"\0"*(-len(raw)%4))
    view=len(d["bufferViews"]);d["bufferViews"].append(dict(buffer=0,byteOffset=len(raw),byteLength=len(png)));raw.extend(png)
    im=len(d["images"]);d["images"].append(dict(bufferView=view,mimeType="image/png"))
    tx=copy.deepcopy(d["textures"][info["index"]]);tx["source"]=im
    info["index"]=len(d["textures"]);d["textures"].append(tx)
    if reset_factor:pbr["baseColorFactor"]=[1,1,1,1]
    mat["name"]=mat.get("name","material")+"-paint-"+mesh_name
    p["material"]=len(d["materials"]);d["materials"].append(mat)
    result=pack(d,bytes(raw))
    if len(result)>=64*1024**2:raise ValueError("loader size limit")
    return result
def main():
    a=argparse.ArgumentParser();a.add_argument('--input',type=Path,required=True);a.add_argument('--output',type=Path,required=True);a.add_argument('--mesh',required=True);a.add_argument('--png',type=Path,required=True);a.add_argument('--expected-sha256',required=True);a.add_argument('--reset-factor',action='store_true');v=a.parse_args()
    b=v.input.read_bytes()
    if hashlib.sha256(b).hexdigest()!=v.expected_sha256:raise SystemExit("unexpected source hash")
    if v.output.exists() or v.output.resolve()==v.input.resolve():raise SystemExit("new output required")
    result=replace(b,v.mesh,v.png.read_bytes(),v.reset_factor);v.output.write_bytes(result)
    print(json.dumps(dict(mesh=v.mesh,source_sha256=v.expected_sha256,texture_sha256=hashlib.sha256(v.png.read_bytes()).hexdigest(),output_sha256=hashlib.sha256(result).hexdigest(),bytes=len(result)),indent=2))
if __name__=='__main__':main()
