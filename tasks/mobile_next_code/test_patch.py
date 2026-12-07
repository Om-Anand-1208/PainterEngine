from patch_recovery import patch_header,patch_renderer
header='inline void check(VkResult result, const char* operation) {\n    if (result != VK_SUCCESS)\n        throw std::runtime_error(std::string(operation) + " returned VkResult " + std::to_string(result));\n}\n'
assert 'throw VulkanError(result, operation)' in patch_header(header)
source=''.join(f'#ifdef __ANDROID__\n    if ({var} == VK_ERROR_SURFACE_LOST_KHR) throw std::runtime_error("Android Vulkan surface lost during {name}; restart the application");\n#endif\n' for var,name in [('acquired','acquire'),('presented','present')]);assert patch_renderer(source)==''
try:patch_renderer('unrelated');raise AssertionError('drift not rejected')
except ValueError:pass
print('PASS typed error patch fixture and drift rejection')
