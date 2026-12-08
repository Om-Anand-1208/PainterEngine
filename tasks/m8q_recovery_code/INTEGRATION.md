# Integration, pinned 7d72c2321fab1d5f3ad5d548f1d0189b69512165

The patch generator reuses current repository code and refuses unexpected file
hashes. It emits a diff, never writes engine files. The complete transformation
and Vulkan compilation are NOT independently verified. Review the generated
diff; correct any mismatch rather than blindly applying it. Copy
`transaction.hpp` into `src/render/quality/transaction.hpp` if adopting it.

## Design
Keep VkSwapchainKHR, image views, semaphores, present fences, transform, extent,
and display timing ownership persistent on manual quality changes. Own
Pipeline, direct depth/framebuffers, offscreen targets, output pass and
compositor in a nested RenderResources owner. Borrow native image views.
Destroy framebuffers before image views and render passes; destroy composite
descriptor owner before offscreen image views. Build shadow candidate first;
its descriptor layout must outlive the candidate scene pipeline. At a
render-thread frame boundary with no outstanding acquired image, drain old
graphics work (existing waitIdle is conservative; use once per change, never
each frame). Construct new render bundle using native views, commit with
nonthrowing pointer swaps only after all initialization succeeds. Destroy old
render bundle before old shadow. Existing direct and forced-composite paths
must remain identical. Do not reset fences on rejection.

The draft drains before building the scene candidate; this is deliberately
conservative and may pause the menu briefly. An optional later improvement is
to build first, drain immediately before commit. Do not do this concurrently
unless resource creation is correctly synchronized. Peak memory increases
while old and candidate resources coexist; reject gracefully under OOM.

## Mandatory adjustments beyond draft
- Reject or defer quality menu action if resized/suspended/recreate is true,
  with clear feedback; no preset saved until actual success.
- Catch only recoverable allocation/configuration errors as rejected quality.
  Route Vulkan SURFACE_LOST through the existing same-process recovery, using
  the last committed Options and pose; route DEVICE_LOST to explicitly reported
  fatal/restart handling (not a successful rollback). Existing main.cpp catch
  is broad; refactor recovery into shared lambda or enclose relevant operation.
- Ensure `setScale` and `setShadowSize` other callers are audited; combine
  live preset action into one applyRenderQuality. Update tier/effects/cap/UI,
  timing windows and preferences only after successful resource commit.
- Do not count a candidate log or failed allocation as a configuration change.
  Emit committed requested/effective scale and WSI generation. Preserve
  unsupported-format fallback, but label effective scale rather than claim
  requested scaling. Preserve display timing continuity across successful
  changes using existing cutoff mechanism; reject old query samples.
- Review partial failure cleanup in DepthAttachment, Pipeline, ShadowPass,
  Composite, HudPipeline. Add failpoints at every actual candidate allocation,
  including direct depth image/memory/bind/view, native-target framebuffer,
  shadow and pipeline stages. Avoid using arbitrary low-memory pressure on
  the user's phone. Deterministic test-only hooks preferred.
- Actual resize/surface loss still requires WSI recreation. Do NOT attempt to
  keep a retired VkSwapchainKHR acquireable. Preserve current present-fence
  ownership and existing WSI lifecycle semantics, then retest them. If a true
  resize allocation fails, recover/retry using the last committed settings
  when surface valid; report terminal device loss separately.
- Keep adaptive resolution disabled until reliable work/headroom measurement,
  static failure-path and lifecycle gates pass. Do not implement new effects.
