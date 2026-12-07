"""Build a small APK asset tree from explicit project/build paths; no downloading."""
import argparse, hashlib, json, pathlib, shutil, tempfile
SHADERS = ("scene.vert","scene.frag","shadow.vert","shadow_mask.vert",
           "shadow_mask.frag","shadow_scene.frag","art_lit.frag","art_shadow.frag",
           "hybrid_lit.frag","hybrid_shadow.frag","sky.vert","sky.frag")
SCENES = {"arch.glb":"assets/demo/m4/arch_stipple.glb",
          "tree.glb":"assets/demo/m7b-foliage-v6/v6-tree.glb",
          "valley-courtyard.glb":"assets/demo/m8a/valley-courtyard.glb"}
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def package(project,shader_dir,out,extra=None):
    project,shader_dir,out=map(pathlib.Path,(project,shader_dir,out))
    if out.exists(): raise FileExistsError(f"Refusing to overwrite {out}")
    sources={f"shaders/{x}.spv":shader_dir/f"{x}.spv" for x in SHADERS}
    sources.update({f"scenes/{name}":project/path for name,path in SCENES.items()})
    if extra: sources["scenes/classical-temple.glb"]=pathlib.Path(extra)
    for name,src in sources.items():
        if not src.is_file(): raise FileNotFoundError(src)
        data=src.read_bytes()
        if name.endswith(".spv") and (len(data)<20 or len(data)%4 or data[:4]!=b"\x03\x02\x23\x07"):
            raise ValueError(f"Invalid SPIR-V header: {src}")
        if name.endswith(".glb") and (len(data)<12 or data[:8]!=b"glTF\x02\x00\x00\x00" or int.from_bytes(data[8:12],"little")!=len(data)):
            raise ValueError(f"Invalid GLB header: {src}")
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        stage=pathlib.Path(temp)/"assets";stage.mkdir()
        rows=[]
        for name,src in sorted(sources.items()):
            dest=stage/name;dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src,dest)
            rows.append({"path":name,"bytes":dest.stat().st_size,"sha256":sha(dest)})
        (stage/"asset-manifest.json").write_text(json.dumps({"schema":1,"files":rows},indent=2)+"\n")
        # Fixed allowlist consumed by the native bootstrap; no arbitrary manifest paths.
        (stage/"asset-list.txt").write_text("".join(r["path"]+"\n" for r in rows))
        if out.exists(): raise FileExistsError(out)
        stage.rename(out)
    return rows
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--project",required=True);p.add_argument("--shaders",required=True)
    p.add_argument("--output",required=True);p.add_argument("--temple")
    a=p.parse_args(); rows=package(a.project,a.shaders,a.output,a.temple)
    print(f"Packaged {len(rows)} files, {sum(r['bytes'] for r in rows)} bytes")
