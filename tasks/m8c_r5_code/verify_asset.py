"""Offline asset integrity audit, not a Vulkan/phone test."""
import argparse
from pathlib import Path
from bake_terrain import read_glb,NAMES
def verify(source,candidate):
    a,ab=read_glb(source);b,bb=read_glb(candidate)
    def check(ok,label):
        if not ok:raise ValueError(label)
    check(bb[:len(ab)]==ab,'original binary bytes changed')
    for k in ('nodes','scenes','scene'):
        check(a.get(k)==b.get(k),k+' changed')
    for k in ('accessors','bufferViews','images','textures','materials','samplers'):
        check(a.get(k,[])==b.get(k,[])[:len(a.get(k,[]))],k+' original records changed')
    check(len(a['meshes'])==len(b['meshes']),'mesh count changed')
    count=0; tex=set()
    for am,bm in zip(a['meshes'],b['meshes']):
        if am.get('name') not in NAMES:
            check(am==bm,'nonterrain mesh changed');continue
        count+=1
        ap,bp=am['primitives'][0],bm['primitives'][0]
        check(ap.get('indices')==bp.get('indices'),'indices changed')
        check({k:v for k,v in ap['attributes'].items() if k!='TEXCOORD_0'}==
              {k:v for k,v in bp['attributes'].items() if k!='TEXCOORD_0'},'geometry changed')
        check(bp['attributes']['TEXCOORD_0']!=ap['attributes']['TEXCOORD_0'],'UV not replaced')
        tex.add(b['materials'][bp['material']]['pbrMetallicRoughness']['baseColorTexture']['index'])
    check(count==3 and len(tex)==1,'expected 3 terrain meshes sharing atlas')
    print('Asset audit: geometry, nodes, original records and bytes preserved; 3 new terrain UV mappings share 1 atlas.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('candidate',type=Path);a=p.parse_args();verify(a.source,a.candidate)
