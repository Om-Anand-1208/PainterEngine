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
#include <cstddef>
#include "hud.hpp"
#include "render/quality/scaled_target.hpp"
namespace painter::explore {
class HudPipeline {
    VkDevice device_{};
    VkPipelineLayout layout_{};
    VkPipeline pipeline_{};
    static void check(VkResult r,const char* msg){::check(r,msg);}
    struct Module {
        VkDevice device; VkShaderModule handle{};
        explicit Module(VkDevice d,const std::filesystem::path& path):device(d){
            std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("hud SPIR-V missing");
            const auto length=f.tellg();if(length<=0||length>4*1024*1024||static_cast<std::streamoff>(length)%4)throw std::runtime_error("hud SPIR-V size");
            std::vector<uint32_t> words(static_cast<size_t>(length)/4);f.seekg(0);if(!f.read(reinterpret_cast<char*>(words.data()),static_cast<std::streamsize>(length)))throw std::runtime_error("hud SPIR-V read");
            VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};ci.codeSize=words.size()*4;ci.pCode=words.data();check(vkCreateShaderModule(device,&ci,nullptr,&handle),"hud shader module");
        }
        Module(const Module&)=delete;Module& operator=(const Module&)=delete;
        ~Module(){if(handle)vkDestroyShaderModule(device,handle,nullptr);}
    };
public:
    explicit HudPipeline(VkDevice device):device_(device){}
    HudPipeline(const HudPipeline&)=delete;HudPipeline& operator=(const HudPipeline&)=delete;
    ~HudPipeline(){reset();}
    void reset(){if(pipeline_)vkDestroyPipeline(device_,pipeline_,nullptr);if(layout_)vkDestroyPipelineLayout(device_,layout_,nullptr);pipeline_={};layout_={};}
    void initialize(VkRenderPass pass,const std::filesystem::path& shaders){
        if(pipeline_||layout_)throw std::logic_error("hud already initialized");
        try{
            Module vert(device_,shaders/"hud.vert.spv");painter::quality::failStep();
            Module frag(device_,shaders/"hud.frag.spv");painter::quality::failStep();
            VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};check(vkCreatePipelineLayout(device_,&li,nullptr,&layout_),"hud pipeline layout");
            painter::quality::failStep();
            std::array<VkPipelineShaderStageCreateInfo,2> stages{};
            stages[0]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=vert.handle;stages[0].pName="main";
            stages[1]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=frag.handle;stages[1].pName="main";
            VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
            VkVertexInputBindingDescription binding{0,sizeof(HudVertex),VK_VERTEX_INPUT_RATE_VERTEX};
            std::array<VkVertexInputAttributeDescription,2> attributes{{{0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(HudVertex,x)},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(HudVertex,r)}}};
            vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&binding;vi.vertexAttributeDescriptionCount=2;vi.pVertexAttributeDescriptions=attributes.data();
            VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
            VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE;rs.lineWidth=1;
            VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
            VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=VK_FALSE;ds.depthWriteEnable=VK_FALSE;
            VkPipelineColorBlendAttachmentState attachment{};attachment.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT;
            attachment.blendEnable=VK_TRUE;attachment.srcColorBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA;attachment.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;attachment.colorBlendOp=VK_BLEND_OP_ADD;attachment.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE;attachment.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;attachment.alphaBlendOp=VK_BLEND_OP_ADD;
            VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};cb.attachmentCount=1;cb.pAttachments=&attachment;
            std::array<VkDynamicState,2> dynamic{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=static_cast<uint32_t>(dynamic.size());dy.pDynamicStates=dynamic.data();
            VkGraphicsPipelineCreateInfo p{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};p.stageCount=2;p.pStages=stages.data();p.pVertexInputState=&vi;p.pInputAssemblyState=&ia;p.pViewportState=&vp;p.pRasterizationState=&rs;p.pMultisampleState=&ms;p.pDepthStencilState=&ds;p.pColorBlendState=&cb;p.pDynamicState=&dy;p.layout=layout_;p.renderPass=pass;p.subpass=0;
            check(vkCreateGraphicsPipelines(device_,VK_NULL_HANDLE,1,&p,nullptr,&pipeline_),"hud graphics pipeline");
            painter::quality::failStep();
        }catch(...){reset();throw;}
    }
    // Call after all scene geometry and before ending the main render pass.
    // Vertex buffer is frame-local; write only after the corresponding frame fence.
    void record(VkCommandBuffer cmd,VkBuffer vertices,uint32_t count) const{
        if(!count)return;
        if(!pipeline_||!vertices)throw std::logic_error("hud not initialized");
        VkDeviceSize offset=0;vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline_);vkCmdBindVertexBuffers(cmd,0,1,&vertices,&offset);vkCmdDraw(cmd,count,1,0,0);
    }
};
}
