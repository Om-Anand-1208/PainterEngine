# Sandstone Cracks research control

- Asset: Sandstone Cracks diffuse, 1K JPG, by Rob Tuytel.
- Source: https://polyhaven.com/a/sandstone_cracks
- Download: https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/sandstone_cracks/sandstone_cracks_diff_1k.jpg
- License: CC0 1.0, https://polyhaven.com/license and https://creativecommons.org/publicdomain/zero/1.0/
- Retrieved: 2026-12-08. Source SHA-256: `cf381bbcf60aac570ce895719025a2b7adae7c03369b3d545b4f52f94e57e0e9`.
- Attribution is not legally required by the stated CC0 license; the author and source are recorded here. Website logos, thumbnails and preview renders were not downloaded as material inputs.
- Transformations: `tools/art/m8c_hero.py` resizes the diffuse, converts it to luminance, reduces contrast, maps it into a warm two-color sandstone palette and blends toward a warm base. The resulting derived textures are embedded in `assets/demo/m8c/hero-v1.glb`, `hero-v2.glb`, `hero-v3.glb` and `hero-v4.glb`. They are experiments, not approved final art. The supplied hero-control prototype also was regenerated locally with this file as a source; those generated derivatives remain in `/tmp`.
- Software: Pillow version and exact asset hashes are recorded in `docs/M8C_ART_REPORT.md`. The CC0 source is a research input and is not separately packaged in the APK; the v2 derivative is embedded in its experimental hero-study GLB.
