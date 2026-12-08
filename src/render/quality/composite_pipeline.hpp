#pragma once
#include "scaled_target.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <vector>
namespace painter::quality {
// Draft: caller owns native presentation render pass and compatible HUD pipeline.
// This class owns descriptors, sampler, layout and graphics pipeline; call initialize
// on a fresh instance. Destruction only after all submissions referencing it retire.
class Composite {
 VkDevice d_;VkDescriptorSetLayout setLayout_{};VkDescriptorPool pool_{};VkSampler sampler_{};VkPipelineLayout layout_{};VkPipeline pipeline_{};std::array<VkDescriptorSet,2> sets_{};
public:
 explicit Composite(VkDevice d):d_(d){} Composite(const Composite&)=delete;Composite& operator=(const Composite&)=delete;
 ~Composite(){if(pipeline_)vkDestroyPipeline(d_,pipeline_,nullptr);if(layout_)vkDestroyPipelineLayout(d_,layout_,nullptr);if(pool_)vkDestroyDescriptorPool(d_,pool_,nullptr);if(sampler_)vkDestroySampler(d_,sampler_,nullptr);if(setLayout_)vkDestroyDescriptorSetLayout(d_,setLayout_,nullptr);}
 void initialize(VkRenderPass pass,const std::filesystem::path& shaders){
  struct Module {
   VkDevice d;VkShaderModule m{};
   Module(VkDevice device,const std::filesystem::path& path):d(device){
    std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("composite SPIR-V missing");
    auto n=f.tellg();if(n<=0||n>4*1024*1024||static_cast<std::streamoff>(n)%4)throw std::runtime_error("invalid composite SPIR-V");
    std::vector<uint32_t> data(static_cast<size_t>(n)/4);f.seekg(0);if(!f.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(n)))throw std::runtime_error("composite SPIR-V read");
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};ci.codeSize=static_cast<size_t>(n);ci.pCode=data.data();vkcheck(vkCreateShaderModule(d,&ci,nullptr,&m),"create composite shader");
   }
   ~Module(){if(m)vkDestroyShaderModule(d,m,nullptr);}
  };
  Module vertModule(d_,shaders/"composite.vert.spv");failStep();
  Module fragModule(d_,shaders/"composite.frag.spv");failStep();
  VkShaderModule vert=vertModule.m,frag=fragModule.m;
  VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};VkDescriptorSetLayoutCreateInfo sl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};sl.bindingCount=1;sl.pBindings=&binding;vkcheck(vkCreateDescriptorSetLayout(d_,&sl,nullptr,&setLayout_),"composite set layout");failStep();
  VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,2};VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dp.maxSets=2;dp.poolSizeCount=1;dp.pPoolSizes=&size;vkcheck(vkCreateDescriptorPool(d_,&dp,nullptr,&pool_),"composite descriptor pool");failStep();
  VkDescriptorSetLayout layouts[]{setLayout_,setLayout_};VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};da.descriptorPool=pool_;da.descriptorSetCount=2;da.pSetLayouts=layouts;vkcheck(vkAllocateDescriptorSets(d_,&da,sets_.data()),"composite descriptors");failStep();
  VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};si.magFilter=si.minFilter=VK_FILTER_LINEAR;si.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;si.addressModeU=si.addressModeV=si.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;si.maxLod=0;vkcheck(vkCreateSampler(d_,&si,nullptr,&sampler_),"composite sampler");failStep();
  VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pl.setLayoutCount=1;pl.pSetLayouts=&setLayout_;vkcheck(vkCreatePipelineLayout(d_,&pl,nullptr,&layout_),"composite layout");failStep();
  VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=vert;stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=frag;stages[0].pName=stages[1].pName="main";
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE;rs.lineWidth=1;
  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  VkPipelineColorBlendAttachmentState att{};att.colorWriteMask=15;VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};cb.attachmentCount=1;cb.pAttachments=&att;VkDynamicState dyn[]{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=2;dy.pDynamicStates=dyn;
  VkGraphicsPipelineCreateInfo pi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};pi.stageCount=2;pi.pStages=stages;pi.pVertexInputState=&vi;pi.pInputAssemblyState=&ia;pi.pViewportState=&vp;pi.pRasterizationState=&rs;pi.pMultisampleState=&ms;pi.pDepthStencilState=&ds;pi.pColorBlendState=&cb;pi.pDynamicState=&dy;pi.layout=layout_;pi.renderPass=pass;vkcheck(vkCreateGraphicsPipelines(d_,VK_NULL_HANDLE,1,&pi,nullptr,&pipeline_),"composite pipeline");failStep();
 }
 void bindImage(unsigned slot,VkImageView view){VkDescriptorImageInfo ii{sampler_,view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=sets_.at(slot);w.dstBinding=0;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;w.pImageInfo=&ii;vkUpdateDescriptorSets(d_,1,&w,0,nullptr);}
 void record(VkCommandBuffer cmd,unsigned slot,VkExtent2D e)const{VkViewport vp{0,0,float(e.width),float(e.height),0,1};VkRect2D sc{{0,0},e};vkCmdSetViewport(cmd,0,1,&vp);vkCmdSetScissor(cmd,0,1,&sc);vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline_);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout_,0,1,&sets_.at(slot),0,nullptr);vkCmdDraw(cmd,3,1,0,0);}
};
}
