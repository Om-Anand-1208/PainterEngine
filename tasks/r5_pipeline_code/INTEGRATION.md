# Integration
Do not add the leaf-control display meshes to the entire jungle. They are
isolated experiments. Use the existing m8cr5_art_refine.py as a baseline.
1. Generate leaf-controls.glb; inspect under same light on Galaxy. Compare
   actual existing leaf geometry, same geometry with continuous UV where
   feasible, and new smoothly shaded leaf. Do not attribute combined effects
   to a single change. The new leaf() has the same argument signature but
   four subdivisions across the width, hence twice the triangles per leaf
   compared with the current two-strip implementation. Keep this test small;
   reduce transverse subdivisions for distant plants if needed.
2. In a NEW generator, import the supplied leaf() instead of current leaf().
   Replace rgba() placeholders with painted_texture() or preferably approved
   artist-authored painted textures. Separate above-water fern from aquatic
   species (existing r5_fern_aquatic is shared). Existing leaf material is
   MASK/double-sided, alpha 255 here, geometry supplies silhouette. Preserve
   importer conventions and shadow/cutout behavior. Do not use cutout PNGs
   with opaque materials or a globally changed cutoff.
3. For an artist-supplied texture on an existing compatible mesh, use
   replace_texture.py. Exact mesh name and source SHA required. This creates
   a new material/image/texture record rather than editing any shared source.
   It does NOT repair broken UVs; use continuous UV geometry first. For cliff
   UV mapping use authored per-rock UV islands or a deliberate seamless
   tiling projection; avoid stretched one-direction strips and tiny triangles.
4. Audit before/after GLB with audit_scene.py (active scene traversal,
   draw items and submitted triangles, referenced embedded textures).
   Logical RGBA8 mip storage is not actual Vulkan allocation, memory,
   visibility, or number of draws after culling/instancing.
5. For new artist assets, Blender decimate/retopologize as needed. Bake diffuse
   color only (no direct sun), AO separate; optional subtle AO in linear base
   color. Export only engine-supported glTF material fields/attributes.
   Inspect exact current Glb.cpp restrictions; do not strip unsupported fields
   blindly or claim Blender's rendered lighting survived export. Verify
   textures orientation, no seams, correct normals, proper contact.
6. Existing R5-art scene is an unapproved control. Create separate
   jungle-r5-authored candidate. Use the current r4-family classification,
   Android scene enum/filename, package manifest and PainterAssets.REQUIRED.
   Audit staged hash and launch. Preserve one water surface, identical bed
   geometry, collision metadata for unchanged features, default launcher.
   For any replacement solid, regenerate corresponding obstacle boxes;
   do not reuse old collision for changed geometry. Remove rejected meshes
   from active scene, not simply hide them behind new geometry. Avoid
   altering historical controls or package content by blanket operations.
7. Capture on authorized Galaxy only. Compare matched eye pose, zoom, phase,
   light, water style, wind, quality and app hash. Use existing camera capture
   harness; inspect supported options first. Add optional HUD-hidden capture
   mode only if safe and needed; keep HUD enabled by default. Do not remove
   controls from normal gameplay. Keep original uncropped evidence when
   possible. Review reference locally, no external uploads or Git staging.
