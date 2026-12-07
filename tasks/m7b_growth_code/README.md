# Starter prototypes
Run from the engine root (after unzip):

```sh
python3 tasks/m7b_growth_code/test_prototypes.py
python3 tasks/m7b_growth_code/crown_growth.py --output /tmp/painter-crown
python3 tasks/m7b_growth_code/motion_probe.py path /tmp/painter-camera.json
```
Requires existing Python, NumPy, Pillow. No network. `crown_growth.py` generates rooted branch graph + explicit twig anchors, seed and bounded iteration count. Current prototype is intentionally not a finished asset. `crown_adapter.py` can be imported by adding this directory to sys.path; pass the `kit`, `veg`, `cards` modules loaded in `tools/assets/generate_m7b_refined.py`. Do not edit v4 output in place; integrate in new generator. Adapter uses `veg.tube`, a diagnostic with per-edge cap/seam and triangle overhead. Use continuous branch sweeps, roots, pruning and attachment-preserving simplification for actual v5. Prototype generated 540 nodes and 650 cards for seed 817, with 122 attractors unconsumed; bounds hit for all 3 tested seeds. Not an optimized production tree. Schematic shows axes, not real leaves. Standalone graph/mask tests executed; adapter only syntax-checked, not exercised against actual engine modules. No GPU tests performed here.

`motion_probe.py path` emits a fixed camera pose list; CLI integration must be implemented by Codex. `motion_probe.py compare ordinary-dir coverage-dir output.csv` requires aligned frame filenames and actual isolated binary GPU masks in grayscale PNG. Do not derive masks by thresholding beauty screenshots. It reports retained pixels, paired IoU and adjacent frame changed pixels. None alone proves flicker or which policy is better. Use static repeat and projected reference where practical. Synthetic-mask unit test passed; not production validation.
