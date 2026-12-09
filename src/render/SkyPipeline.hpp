#pragma once
// Vulkan 1.1 implementation draft: compile and validate on the target engine.
// No dependency on a second render pass, framebuffer, descriptor pool or push constant.
#include <vulkan/vulkan.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>
#include <cstdint>
#include <array>
#include "render/quality/scaled_target.hpp"
namespace m8a {
class SkyPipeline {
    VkDevice device_{};
    VkPipelineLayout layout_{};
    VkPipeline pipeline_{};
    bool painted_{};
    static void check(VkResult r,const char* msg){::check(r,msg);}
    struct Module {
        VkDevice device; VkShaderModule handle{};
        explicit Module(VkDevice d,const std::filesystem::path& path):device(d){
            std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("sky SPIR-V missing");
            const auto length=f.tellg();if(length<=0||length>4*1024*1024||static_cast<std::streamoff>(length)%4)throw std::runtime_error("sky SPIR-V size");
            std::vector<uint32_t> words(static_cast<size_t>(length)/4);f.seekg(0);if(!f.read(reinterpret_cast<char*>(words.data()),static_cast<std::streamsize>(length)))throw std::runtime_error("sky SPIR-V read");
            VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};ci.codeSize=words.size()*4;ci.pCode=words.data();check(vkCreateShaderModule(device,&ci,nullptr,&handle),"sky shader module");
        }
        Module(const Module&)=delete;Module& operator=(const Module&)=delete;
        ~Module(){if(handle)vkDestroyShaderModule(device,handle,nullptr);}
    };
public:
    explicit SkyPipeline(VkDevice device):device_(device){}
    SkyPipeline(const SkyPipeline&)=delete;SkyPipeline& operator=(const SkyPipeline&)=delete;
    ~SkyPipeline(){reset();}
    void reset(){if(pipeline_)vkDestroyPipeline(device_,pipeline_,nullptr);if(layout_)vkDestroyPipelineLayout(device_,layout_,nullptr);pipeline_={};layout_={};}
    void initialize(VkRenderPass pass,VkDescriptorSetLayout cameraLayout,const std::filesystem::path& shaders, VkDescriptorSetLayout textureLayout = VK_NULL_HANDLE){
        painted_=textureLayout != VK_NULL_HANDLE;
        if(pipeline_||layout_)throw std::logic_error("sky already initialized");
        try{
            Module vert(device_,shaders/"sky.vert.spv");painter::quality::failStep();
            Module frag(device_,shaders/(painted_ ? "sky_painted.frag.spv" : "sky.frag.spv"));painter::quality::failStep();
            std::array layouts{cameraLayout,textureLayout}; VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.setLayoutCount=painted_ ? 2 : 1;li.pSetLayouts=layouts.data();check(vkCreatePipelineLayout(device_,&li,nullptr,&layout_),"sky pipeline layout");
            painter::quality::failStep();
            std::array<VkPipelineShaderStageCreateInfo,2> stages{};
            stages[0]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=vert.handle;stages[0].pName="main";
            stages[1]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=frag.handle;stages[1].pName="main";
            VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
            VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
            VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE;rs.lineWidth=1;
            VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
            VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=VK_FALSE;ds.depthWriteEnable=VK_FALSE;
            VkPipelineColorBlendAttachmentState attachment{};attachment.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT;
            VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};cb.attachmentCount=1;cb.pAttachments=&attachment;
            std::array<VkDynamicState,2> dynamic{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=static_cast<uint32_t>(dynamic.size());dy.pDynamicStates=dynamic.data();
            VkGraphicsPipelineCreateInfo p{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};p.stageCount=2;p.pStages=stages.data();p.pVertexInputState=&vi;p.pInputAssemblyState=&ia;p.pViewportState=&vp;p.pRasterizationState=&rs;p.pMultisampleState=&ms;p.pDepthStencilState=&ds;p.pColorBlendState=&cb;p.pDynamicState=&dy;p.layout=layout_;p.renderPass=pass;p.subpass=0;
            check(vkCreateGraphicsPipelines(device_,VK_NULL_HANDLE,1,&p,nullptr,&pipeline_),"sky graphics pipeline");
            painter::quality::failStep();
        }catch(...){reset();throw;}
    }
    // Call after beginRenderPass and dynamic viewport/scissor; before ordinary scene draws.
    // Caller must rebind the production pipeline and its full descriptor sets afterwards.
    void record(VkCommandBuffer cmd,VkDescriptorSet camera,VkDescriptorSet panorama = VK_NULL_HANDLE) const{
        if(!pipeline_)throw std::logic_error("sky not initialized");
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline_);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout_,0,1,&camera,0,nullptr);
        if(painted_) { if(!panorama) throw std::logic_error("painted sky descriptor unavailable"); vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout_,1,1,&panorama,0,nullptr); }
        vkCmdDraw(cmd,3,1,0,0);
    }
};
}
