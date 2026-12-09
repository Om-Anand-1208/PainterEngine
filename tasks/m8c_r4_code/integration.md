# Integration notes (draft, no repository edits made)

1. Run `prepare_r4.py --repo . --output /tmp/m8cr4-candidates` from repo root.
   It checks Git blob hashes of the two shaders and R3 generator, emits three
   files. It does NOT modify engine files. Review diff. Actual pinned full
   transformation has not run in assistant's sandbox. Source is inspected
   via GitHub. If hashes differ, manually rebase. Copy the generator as
   tools/art/m8cr4_jungle_lake.py and lake_profile.py next to it. Existing
   generator imports the old mesh exporter/merge tools from the repo. It uses
   existing approved assets, and writes new GLB, same water mesh name.
2. Candidate retains grid diagonal and dimensions. `mesh_height` exactly
   interpolates the existing cell triangles. On R4 generator, anchor trees,
   plants and ruins using *mesh_height* (including slope-aware foundation,
   not merely center height; sample actual support corners), while generating
   terrain vertices from analytic `height`. Existing generator uses analytic
   height for props; correct this explicitly. Use actual drawn mesh as truth.
   Generator updates sand classification, but needs deliberate transition
   treatment. Water disk extends below dry banks (96 segments, 1.15 axes).
3. New R4 scene ID/file, old R3 preserved. Audit main.cpp filename-based
   isJungleScene/hasWaterScene, spawn, walkable mesh extraction, flags,
   Android PainterActivity extras, package allowlists and asset staging,
   current tests and tools. Add explicit R4 variant identifier. Add launch
   option `painter_scene jungle_r4` or documented equivalent. The same name
   m8b_water_surface is intentionally used to satisfy water validation; check
   double-sided underside as in R3. Keep disk horizontal, no dynamic mesh
   displacement; all waves here are shading-only. Low quality must retain a
   visible water surface/underwater mode; cheaper effects are optional.
4. R4 `environmentEffects.w` 3 above, 4 underwater; old 0/1/2 untouched.
   Find production Effects validation and every `reserved` consumer (the old
   task header is not necessarily active). Update only valid states and all
   consumers explicitly; do not allow arbitrary floats or reinterpret old
   `>1.5` as underwater for R4 above. Keep std140 layout/size. Both candidate
   shaders check new modes before original fog early-out and water function.
   Keep opt-in even in historical mode tests. The candidate's fog coefficient
   is fixed to this lake, intentionally overriding generic fog only for R4.
   Keep old environment options and document semantics. `r4Mist` caustics
   are a stylized approximation for submerged geometry, not actual transmitted
   sunlight. Check derivative behavior with dynamic control flow and all
   platform shader compilers. Numeric readbacks plus visual comparison.
5. State model `lake_swim_r4.hpp` takes actual floor and ordinary land eye
   (player feet y + 1.65 including jump). Query actual terrain only, no
   roof/ruin collision surfaces, using existing triangle query with bounded
   range when walking and adequate bounds when swimming. Do not continue
   using `floor=inLake?-.14...` or hard ellipse for R4. For movement collision
   use a capsule/swept query against terrain and obstacles with swim-height
   proxy separate from underwater terrain floor; prevent tunnelling into
   walls at low frame rates. `player.setGroundHeight(actualFloor)` maintains
   ground reference; ordinary walk step checks, swim movement allowed across
   deep floor transitions with clearance. Prevent jump while swimming,
   preserve jump when dry. Reconcile camera/target translation from State.eye
   even just exiting, rather than only if swimming; smooth visible transition
   and test no ground clip. The state model has a damped eye controller and
   hysteresis, not full physics. Eye may need further tuning when stepping
   abruptly onto dry shore; validate continuous motion. Do not allow submerged
   eye at shallow floor clamp to oscillate. Keep two existing entry/underwater
   logs and add actual floor/depth/eye telemetry for device test. Add state
   to persistent CPU session across recovery; avoid resetting on quality
   switch. Use current APK semantics of UP/SURF, don't bind unrelated finger.
6. Placement candidate is metadata only: 27 trees and 48 understory plants.
   Update GLB nodes with same rotation/scale for all parts of one tree/plant,
   preserve correct authored local transforms. Collisions and render assets
   must derive from same data, not old hardcoded boxes. Check actual mesh
   bounds at each placement, trunk base and step height. Respect clear shore
   paths and clearance around ruins. Do not pretend candidate species exist
   until authored; preserve R3 as separate baseline. Use user-approved inputs.
7. Splash pool is CPU-only, render integration optional. Use active count,
   age/life, position for camera-facing droplets with authored mask or a
   dedicated transparent path. Read/write correct depth; never include
   droplets in static shadow pass. Draw after water, occluded by solid
   geometry, size/fade over life. Guard GPU frame-resource writes with existing
   fence/slot ownership. Preserve transactional quality recovery; no memory
   allocation per event. Test reset, expiry, no duplicate event, lifecycle.
