#include "render/ShadowMaps.hpp"
#include "render/Depth.hpp"
#include "render/Buffer.hpp"
#include "render/quality/scaled_target.hpp"
#include <stdexcept>

#ifdef PAINTER_TESTS
namespace { thread_local int shadowFailpoint = 0; }
void setShadowFailpoint(int point) { shadowFailpoint = point; }
void shadowDiagnosticStep() { painter::quality::failStep(); if (shadowFailpoint > 0 && --shadowFailpoint == 0) throw std::runtime_error("Injected shadow ownership failure"); }
#endif

void ShadowMaps::initialize(uint32_t size) {
    if (format_ != VK_FORMAT_UNDEFINED) throw std::logic_error("Shadow maps already initialized");
    format_=selectShadowFormat(device_.physical,size);
    if (format_==VK_FORMAT_UNDEFINED) throw std::runtime_error("Sampled depth shadow maps unsupported at requested size (512, 1024 or 2048)");
    VkImageFormatProperties transfer{};
    transferSupported_ = vkGetPhysicalDeviceImageFormatProperties(device_.physical,format_,VK_IMAGE_TYPE_2D,
        VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        0,&transfer)==VK_SUCCESS && size<=transfer.maxExtent.width && size<=transfer.maxExtent.height;
    for(auto& frame:frames_) {
        VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        image.imageType=VK_IMAGE_TYPE_2D; image.format=format_; image.extent={size,size,1};
        image.mipLevels=1; image.arrayLayers=1; image.samples=VK_SAMPLE_COUNT_1_BIT;
        image.tiling=VK_IMAGE_TILING_OPTIMAL;
        image.usage=VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (transferSupported_) image.usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        image.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateImage(device_.logical,&image,nullptr,&frame.image),"create shadow image");
        shadowDiagnosticStep();
        VkMemoryRequirements req{}; vkGetImageMemoryRequirements(device_.logical,frame.image,&req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize=req.size;
        try { alloc.memoryTypeIndex=memoryType(device_,req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); }
        catch(const std::runtime_error& e) { throw painter::quality::QualityUnavailable(e.what()); }
        check(vkAllocateMemory(device_.logical,&alloc,nullptr,&frame.memory),"allocate shadow image memory");
        shadowDiagnosticStep();
        allocationBytes_+=req.size;
        check(vkBindImageMemory(device_.logical,frame.image,frame.memory,0),"bind shadow image memory");
        shadowDiagnosticStep();
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image=frame.image; view.viewType=VK_IMAGE_VIEW_TYPE_2D; view.format=format_;
        view.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1};
        check(vkCreateImageView(device_.logical,&view,nullptr,&frame.view),"create shadow image view");
        shadowDiagnosticStep();
    }
    VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sampler.magFilter=sampler.minFilter=VK_FILTER_NEAREST; sampler.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sampler.addressModeU=sampler.addressModeV=sampler.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.maxLod=0;
    check(vkCreateSampler(device_.logical,&sampler,nullptr,&sampler_),"create shadow sampler");
        shadowDiagnosticStep();
}
ShadowMaps::~ShadowMaps() {
    vkDestroySampler(device_.logical,sampler_,nullptr);
    for(auto& frame:frames_) {
        vkDestroyImageView(device_.logical,frame.view,nullptr);
        vkDestroyImage(device_.logical,frame.image,nullptr);
        vkFreeMemory(device_.logical,frame.memory,nullptr);
    }
}
