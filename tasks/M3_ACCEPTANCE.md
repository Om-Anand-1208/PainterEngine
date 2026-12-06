# M3 acceptance checklist

## CPU (CTest; no graphical session required)
- M2 scene/math regressions pass; valid built-ins and shared cube ID remain.
- Original GLB fixture loads, nested transforms produce expected local/world positions and AABBs, instances share mesh handles; verify vertex/index counts and UVs.
- Synthetic cases: matrix and TRS, multiple primitives, interleaved/offset accessors, 8/16/32-bit indices, non-indexed triangles, absent UV/color defaults, normalized color, opaque tint. Test rejected or correctly supported missing normals and negative determinant transforms.
- Missing file, truncated GLB, invalid accessor/index, non-finite fields, invalid topology, unsupported required extension, external URI, scene/transform problems, singular matrix, empty scene and configured resource cap: clean diagnostic and no GPU allocation. Verify no silent fallback.
- Registry and packing: invalid ID rejected, firstIndex/baseVertex correct for multiple unique meshes; aggregate overflow checks and reuse. Verify repeated nodes do not duplicate geometry.
- Test CLI malformed arguments. If sanitizer tools are available, exercise importer tests with ASan/UBSan; report availability and results separately.

## Desktop GPU
- Build GCC Debug and Release, Clang Debug (keep previous generator/config support). `spirv-val --target-env vulkan1.1` for each stage. CTest both default and imported presentation smoke tests.
- Native Wayland Intel Iris Xe: 120 frames default and 120 frames `--asset assets/demo/ruined_arch.glb`, with VK_LAYER_VALIDATE_SYNC=1; verify selected device and zero validation warnings/errors through teardown. If hardware/driver changes, record actual results, not assumed Intel.
- llvmpipe: 60 frames asset scene, confirm device. Test XWayland and native Wayland lifecycle where available: resize, minimize, restore, close. Keep M2 camera event-injection test. Physical input requires a human; explicitly leave pending if not performed.
- Capture actual imported scene, verify shared geometry instances, face winding and visible forms; compare reverse draw order at deterministic camera/size where no coplanar ties. Report differences rather than claiming exact match without checking.
- Explicit invalid asset CLI exits nonzero with actionable diagnostic. Test shader missing path regression. Run from another cwd with absolute asset path and executable-relative shaders.
- Record geometry allocation bytes, unique meshes and instances; confirm no per-frame uploads and no reupload on resize. Report bounded test counts as smoke tests, not FPS benchmarks.

## Handoff
Append M3 results to docs/STATUS.md, include screenshot `docs/evidence/m3-iris-xe.png` only if captured on that GPU, exact reproducible commands, dependency pin/license, supported GLB subset, source asset provenance, remaining limitations. Do not claim full glTF support or artistic shader readiness. No M4 implementation. No forced commit or push.
