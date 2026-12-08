# Research and provenance
Reviewed official Khronos Vulkan reference and sample guidance:
- https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainCreateInfoKHR.html
  oldSwapchain retirement is irreversible even on creation failure.
- https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html
  simultaneous native-window swapchain restrictions.
- https://docs.vulkan.org/samples/latest/samples/api/swapchain_recreation/README.html
  present-resource lifetime and recreation best practices.
- https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html
  per-image presentation semaphore lifetime and maintenance extensions.
- https://github.com/KhronosGroup/Vulkan-Samples/tree/main/samples/api/swapchain_recreation
  upstream example; inspect license and revision before reuse.

No third-party source copied. Candidate refactor transforms the user's own
pinned PainterEngine code; helper and test are original. No new dependencies.
