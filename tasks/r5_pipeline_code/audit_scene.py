"""Audit active flat GLB nodes: submitted triangles/draw items and referenced image sizes.
Logical RGBA8+mips estimates, NOT Vulkan allocation or actual visibility.
"""
import argparse,io,json
from pathlib import Path
from PIL import Image
from compose import unpack
def audit(blob):
    d,b=unpack(blob);roots=d["scenes"][d.get("scene",0)]["nodes"]
    counts={};used=set();seen=set()
    def visit(i):
        if i in seen:raise ValueError("repeated node")
        seen.add(i);n=d["nodes"][i]
        if "mesh" in n:
            m=d["meshes"][n["mesh"]];name=m.get("name",str(n["mesh"]))
            row=counts.setdefault(name,dict(instances=0,draws=0,triangles=0))
            row["instances"]+=1
            for p in m["primitives"]:
                if p.get("mode",4)!=4:raise ValueError("not triangles")
                a=d["accessors"][p["indices"]] if "indices" in p else d["accessors"][p["attributes"]["POSITION"]]
                if a["count"]%3:raise ValueError("bad triangle count")
                row["draws"]+=1;row["triangles"]+=a["count"]//3
                if "material" in p:
                    mat=d["materials"][p["material"]]
                    info=mat.get("pbrMetallicRoughness",{}).get("baseColorTexture")
                    if info:used.add(d["textures"][info["index"]]["source"])
        for child in n.get("children",[]):visit(child)
    for i in roots:visit(i)
    images=[]
    for i in sorted(used):
        v=d["bufferViews"][d["images"][i]["bufferView"]];start=v.get("byteOffset",0)
        with Image.open(io.BytesIO(b[start:start+v["byteLength"]])) as im:w,h=im.size
        a,c=w,h;total=0
        while True:
            total+=a*c*4
            if a==c==1:break
            a,c=max(1,a//2),max(1,c//2)
        images.append(dict(image=i,width=w,height=h,rgba8_mip_bytes=total))
    return dict(active_nodes=len(seen),draw_items=sum(v["draws"] for v in counts.values()),triangles=sum(v["triangles"] for v in counts.values()),meshes=counts,images=images,logical_rgba8_mip_bytes=sum(i["rgba8_mip_bytes"] for i in images))
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('input',type=Path);v=a.parse_args()
    print(json.dumps(audit(v.input.read_bytes()),indent=2))
