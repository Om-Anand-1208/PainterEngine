#pragma once
// Vulkan 1.1 integration draft. Own one target per frame slot, never per draw.
#include <vulkan/vulkan.h>
#include <stdexcept>
#include <memory>
#include "render/Vulkan.hpp"
namespace painter::quality {
struct QualityUnavailable : std::runtime_error { using std::runtime_error::runtime_error; };
#ifdef PAINTER_TESTS
inline int diagnosticFailpoint=0;
inline void failStep(){if(diagnosticFailpoint>0 && --diagnosticFailpoint==0)throw std::runtime_error("Injected quality resource failure");}
#else
inline void failStep(){}
#endif
inline void vkcheck(VkResult r,const char* message){check(r,message);}
inline uint32_t memoryType(VkPhysicalDevice physical,uint32_t bits,VkMemoryPropertyFlags flags){VkPhysicalDeviceMemoryProperties p{};vkGetPhysicalDeviceMemoryProperties(physical,&p);for(uint32_t i=0;i<p.memoryTypeCount;++i)if((bits&(1u<<i))&&(p.memoryTypes[i].propertyFlags&flags)==flags)return i;throw QualityUnavailable("no memory type for scaled image");}
inline bool canSample(VkPhysicalDevice physical,VkFormat format){VkFormatProperties p{};vkGetPhysicalDeviceFormatProperties(physical,format,&p);constexpr VkFormatFeatureFlags need=VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;return (p.optimalTilingFeatures&need)==need;}
struct Image {
 VkDevice device{};VkImage image{};VkDeviceMemory memory{};VkImageView view{};VkDeviceSize bytes{};
 explicit Image(VkDevice d):device(d){} Image(const Image&)=delete;Image& operator=(const Image&)=delete;
 ~Image(){if(view)vkDestroyImageView(device,view,nullptr);if(image)vkDestroyImage(device,image,nullptr);if(memory)vkFreeMemory(device,memory,nullptr);}
 void create(VkPhysicalDevice p,VkExtent2D e,VkFormat f,VkImageUsageFlags usage,VkImageAspectFlags aspect){
  VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};ci.imageType=VK_IMAGE_TYPE_2D;ci.format=f;ci.extent={e.width,e.height,1};ci.mipLevels=ci.arrayLayers=1;ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;ci.usage=usage;ci.sharingMode=VK_SHARING_MODE_EXCLUSIVE;ci.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;
  vkcheck(vkCreateImage(device,&ci,nullptr,&image),"create scaled image");failStep();VkMemoryRequirements req{};vkGetImageMemoryRequirements(device,image,&req);bytes=req.size;
  VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.allocationSize=req.size;ai.memoryTypeIndex=memoryType(p,req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);vkcheck(vkAllocateMemory(device,&ai,nullptr,&memory),"allocate scaled image");failStep();vkcheck(vkBindImageMemory(device,image,memory,0),"bind scaled image");failStep();
  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};vi.image=image;vi.viewType=VK_IMAGE_VIEW_TYPE_2D;vi.format=f;vi.subresourceRange={aspect,0,1,0,1};vkcheck(vkCreateImageView(device,&vi,nullptr,&view),"create scaled image view");failStep();
 }
};
struct Target {
 VkDevice device;Image colour,depth;VkFramebuffer framebuffer{};VkExtent2D extent{};
 explicit Target(VkDevice d):device(d),colour(d),depth(d){}Target(const Target&)=delete;Target& operator=(const Target&)=delete;
 ~Target(){if(framebuffer)vkDestroyFramebuffer(device,framebuffer,nullptr);}
 static std::unique_ptr<Target> make(VkPhysicalDevice physical,VkDevice device,VkExtent2D e,VkFormat c,VkFormat d,VkRenderPass pass){
  if(!e.width||!e.height||!canSample(physical,c))throw QualityUnavailable("unsupported scaled target");
  VkImageFormatProperties properties{};
  vkcheck(vkGetPhysicalDeviceImageFormatProperties(physical,c,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,0,&properties),"query scaled image format");
  if(e.width>properties.maxExtent.width||e.height>properties.maxExtent.height)throw QualityUnavailable("scaled extent exceeds image limits");
  auto t=std::make_unique<Target>(device);t->extent=e;
  t->colour.create(physical,e,c,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,VK_IMAGE_ASPECT_COLOR_BIT);t->depth.create(physical,e,d,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,VK_IMAGE_ASPECT_DEPTH_BIT);
  VkImageView views[]{t->colour.view,t->depth.view};VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};fb.renderPass=pass;fb.attachmentCount=2;fb.pAttachments=views;fb.width=e.width;fb.height=e.height;fb.layers=1;vkcheck(vkCreateFramebuffer(device,&fb,nullptr,&t->framebuffer),"scaled framebuffer");failStep();return t;
 }
 // Assumes scene render pass finalLayout SHADER_READ_ONLY_OPTIMAL. Do not use if
 // the scene pass already supplies an equivalent external dependency.
 void visibleToComposite(VkCommandBuffer cmd)const{
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;b.oldLayout=b.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.image=colour.image;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&b);
 }
};
}
