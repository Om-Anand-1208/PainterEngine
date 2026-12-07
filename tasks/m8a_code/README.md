# M8A implementation code

Python 3 + already-installed NumPy/Pillow. Run from repository root:

```
python3 tasks/m8a_code/terrain.py --courtyard assets/demo/m7b-foliage-v6/v6-courtyard.glb --output /tmp/painter-m8a-final
python3 tasks/m8a_code/test_terrain.py assets/demo/m7b-foliage-v6/v6-courtyard.glb
python3 tasks/m8a_code/preview.py /tmp/painter-m8a-final/valley-courtyard.glb /tmp/painter-m8a-preview
python3 tasks/m8a_code/test_patch.py
python3 tasks/m8a_code/patch_fragments.py shaders /tmp/painter-m8a-shaders
g++ -std=c++20 -O2 tasks/m8a_code/test_atmosphere.cpp -o /tmp/painter-atmosphere-test
/tmp/painter-atmosphere-test
```

Confirm the exact canonical v6 courtyard filename from the asset manifest if different. The Python composer refuses unsupported input and refuses to overwrite different bytes; use a new output directory. `mesh_v6.py`, `kit_m7a.py` and `cpu_preview.py` are reused from the prior supplied package, not claimed to be latest production versions. The preview implementation uses their narrow GLB reader. No additional installations authorized. C++ CPU header is tested; Vulkan sky pipeline and shaders are uncompiled drafts. See INTEGRATION.md.
