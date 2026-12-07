#!/usr/bin/env python3
"""Generate a small reviewable diff against 99f5db2, without editing the repo."""
import argparse,difflib
from pathlib import Path

def patch_header(s):
    anchor='inline void check(VkResult result, const char* operation) {'
    if s.count(anchor)!=1:raise ValueError('Vulkan.hpp drift')
    s=s.replace(anchor,'''class VulkanError : public std::runtime_error {
public:
    const VkResult result;
    VulkanError(VkResult r, const char* operation)
        : std::runtime_error(std::string(operation) + " returned VkResult " + std::to_string(r)), result(r) {}
};

'''+anchor)
    old='throw std::runtime_error(std::string(operation) + " returned VkResult " + std::to_string(result));'
    if s.count(old)!=1:raise ValueError('check drift')
    return s.replace(old,'throw VulkanError(result, operation);')

def patch_renderer(s):
    for name in ('acquire','present'):
        var='acquired' if name=='acquire' else 'presented'
        old=f'#ifdef __ANDROID__\n    if ({var} == VK_ERROR_SURFACE_LOST_KHR) throw std::runtime_error("Android Vulkan surface lost during {name}; restart the application");\n#endif\n'
        if s.count(old)!=1:raise ValueError('Renderer.cpp drift '+name)
        s=s.replace(old,'')
    return s

def main():
    p=argparse.ArgumentParser();p.add_argument('--project',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();diff=[]
    for rel,fn in [('src/render/Vulkan.hpp',patch_header),('src/render/Renderer.cpp',patch_renderer)]:
        old=(a.project/rel).read_text();new=fn(old);diff.extend(difflib.unified_diff(old.splitlines(True),new.splitlines(True),fromfile='a/'+rel,tofile='b/'+rel))
    a.output.write_text(''.join(diff));print('Wrote review-only typed VkResult patch; still integrate Session and lifecycle logic')
if __name__=='__main__':main()
