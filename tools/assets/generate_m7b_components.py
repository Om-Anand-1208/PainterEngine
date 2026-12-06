#!/usr/bin/env python3
"""Export separate opaque vegetation and timber research components."""
import argparse,importlib.util
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--stone',type=Path,required=True);p.add_argument('--bark',type=Path,required=True);p.add_argument('--output-dir',type=Path,required=True);p.add_argument('--seed',type=int,default=714);a=p.parse_args()
spec=importlib.util.spec_from_file_location('m7b',Path(__file__).with_name('generate_m7b_vegetation.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);allgeo=m.build(a.seed);a.output_dir.mkdir(parents=True,exist_ok=True)
for name,parts in [('tree',('tree_trunk','tree_leaves')),('vine',('vine_stem','vine_leaves')),('moss',('moss',)),('wood_beam',('wood_beam',))]:
 geo={key:allgeo[key] for key in parts};nodes=[(key,key,(0,0,0)) for key in parts];out=a.output_dir/(name+'.glb');out.write_bytes(m.encode(geo,nodes,a.stone,a.bark));print(out)
