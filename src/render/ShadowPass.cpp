#include "render/ShadowPass.hpp"
#include <fstream>
#include <iostream>

void ShadowPass::initialize(uint32_t size,const std::filesystem::path& shaders) {
    size_=size; maps_.initialize(size);
    std::cout << "Shadow maps: " << size << "x" << size << ", format " << maps_.format() << ", allocation bytes " << maps_.allocationBytes() << '\n';
    VkAttachmentDescription depth{}; depth.format=maps_.format(); depth.samples=VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR; depth.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
    depth.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE; depth.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED; depth.finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{}; sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS; sub.pDepthStencilAttachment=&ref;
    std::array<VkSubpassDependency,2> deps{};
    deps[0].srcSubpass=VK_SUBPASS_EXTERNAL; deps[0].dstSubpass=0;
    deps[0].srcStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; deps[0].dstStageMask=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    deps[0].srcAccessMask=VK_ACCESS_SHADER_READ_BIT; deps[0].dstAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    deps[1].srcSubpass=0; deps[1].dstSubpass=VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    deps[1].dstStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[1].srcAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; deps[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
    VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; rp.attachmentCount=1; rp.pAttachments=&depth;
    rp.subpassCount=1; rp.pSubpasses=&sub; rp.dependencyCount=deps.size(); rp.pDependencies=deps.data();
    check(vkCreateRenderPass(device_.logical,&rp,nullptr,&pass_),"create shadow render pass");
    shadowDiagnosticStep();
    for(size_t i=0;i<2;++i) {
        auto view=maps_.view(i);
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; fb.renderPass=pass_; fb.attachmentCount=1; fb.pAttachments=&view; fb.width=fb.height=size; fb.layers=1;
        check(vkCreateFramebuffer(device_.logical,&fb,nullptr,&framebuffers_[i]),"create shadow framebuffer");
    shadowDiagnosticStep();
    }
    VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount=1; dl.pBindings=&binding;
    check(vkCreateDescriptorSetLayout(device_.logical,&dl,nullptr,&descriptorLayout_),"create shadow descriptor layout");
    shadowDiagnosticStep();
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,2};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets=2; dp.poolSizeCount=1; dp.pPoolSizes=&ps;
    check(vkCreateDescriptorPool(device_.logical,&dp,nullptr,&pool_),"create shadow descriptor pool");
    shadowDiagnosticStep();
    for(size_t i=0;i<2;++i) {
        VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; da.descriptorPool=pool_; da.descriptorSetCount=1; da.pSetLayouts=&descriptorLayout_;
        check(vkAllocateDescriptorSets(device_.logical,&da,&sets_[i]),"allocate shadow descriptor");
    shadowDiagnosticStep();
        VkDescriptorImageInfo image{maps_.sampler(),maps_.view(i),VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; w.dstSet=sets_[i]; w.descriptorCount=1; w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo=&image;
        vkUpdateDescriptorSets(device_.logical,1,&w,0,nullptr);
    }
    VkPushConstantRange pc{VK_SHADER_STAGE_VERTEX_BIT,0,128};
    VkPhysicalDeviceProperties properties{}; vkGetPhysicalDeviceProperties(device_.physical,&properties);
    if(properties.limits.maxPushConstantsSize<128) throw std::runtime_error("Shadow pass requires 128-byte push constants");
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; li.pushConstantRangeCount=1; li.pPushConstantRanges=&pc;
    check(vkCreatePipelineLayout(device_.logical,&li,nullptr,&layout_),"create shadow pipeline layout");
    shadowDiagnosticStep();
    std::ifstream file(shaders/"shadow.vert.spv",std::ios::binary|std::ios::ate); auto length=file.tellg();
    if(length<=0 || length%4) throw std::runtime_error("Missing shadow vertex SPIR-V");
    std::vector<uint32_t> words(static_cast<size_t>(length)/4);
    if(!file.seekg(0).read(reinterpret_cast<char*>(words.data()),length)) throw std::runtime_error("Cannot read shadow vertex SPIR-V");
    VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; sm.codeSize=static_cast<size_t>(length); sm.pCode=words.data();
    VkShaderModule module{}; check(vkCreateShaderModule(device_.logical,&sm,nullptr,&module),"create shadow shader");
    try { shadowDiagnosticStep(); }
    catch (...) { vkDestroyShaderModule(device_.logical,module,nullptr); throw; }
    VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; stage.stage=VK_SHADER_STAGE_VERTEX_BIT; stage.module=module; stage.pName="main";
    VkVertexInputBindingDescription vb{0,sizeof(Vertex),VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription va{0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)};
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; vi.vertexBindingDescriptionCount=1; vi.pVertexBindingDescriptions=&vb; vi.vertexAttributeDescriptionCount=1; vi.pVertexAttributeDescriptions=&va;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vp.viewportCount=1; vp.scissorCount=1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.polygonMode=VK_POLYGON_MODE_FILL; rs.cullMode=VK_CULL_MODE_BACK_BIT; rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth=1;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; ds.depthTestEnable=VK_TRUE; ds.depthWriteEnable=VK_TRUE; ds.depthCompareOp=VK_COMPARE_OP_LESS;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    std::array states{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR}; VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO}; dy.dynamicStateCount=states.size(); dy.pDynamicStates=states.data();
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gp.stageCount=1; gp.pStages=&stage; gp.pVertexInputState=&vi; gp.pInputAssemblyState=&ia; gp.pViewportState=&vp; gp.pRasterizationState=&rs; gp.pMultisampleState=&ms; gp.pDepthStencilState=&ds; gp.pColorBlendState=&blend; gp.pDynamicState=&dy; gp.layout=layout_; gp.renderPass=pass_;
    auto result=vkCreateGraphicsPipelines(device_.logical,VK_NULL_HANDLE,1,&gp,nullptr,&pipeline_);
    VkResult doubleResult=VK_SUCCESS;
    if(result==VK_SUCCESS) { rs.cullMode=VK_CULL_MODE_NONE; doubleResult=vkCreateGraphicsPipelines(device_.logical,VK_NULL_HANDLE,1,&gp,nullptr,&doublePipeline_); }
    vkDestroyShaderModule(device_.logical,module,nullptr); check(result,"create shadow pipeline"); check(doubleResult,"create double-sided shadow pipeline");
    shadowDiagnosticStep(); shadowDiagnosticStep(); rs.cullMode=VK_CULL_MODE_BACK_BIT;
    // The sampled-shadow and base-color layouts have the same single fragment sampler binding.
    VkPushConstantRange ranges[]{{VK_SHADER_STAGE_VERTEX_BIT,0,64},{VK_SHADER_STAGE_FRAGMENT_BIT,64,16}};
    VkPipelineLayoutCreateInfo ml{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; ml.setLayoutCount=1; ml.pSetLayouts=&descriptorLayout_; ml.pushConstantRangeCount=2; ml.pPushConstantRanges=ranges;
    check(vkCreatePipelineLayout(device_.logical,&ml,nullptr,&maskLayout_),"create masked shadow layout");
    shadowDiagnosticStep();
    auto load=[&](const char* name) { std::ifstream f(shaders/name,std::ios::binary|std::ios::ate); auto len=f.tellg(); if(len<=0 || len%4) throw std::runtime_error(std::string("Missing masked shadow shader: ")+name); std::vector<uint32_t> code(size_t(len)/4); if(!f.seekg(0).read(reinterpret_cast<char*>(code.data()),len)) throw std::runtime_error("Cannot read masked shadow shader"); VkShaderModuleCreateInfo si{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};si.codeSize=size_t(len);si.pCode=code.data();VkShaderModule m{};check(vkCreateShaderModule(device_.logical,&si,nullptr,&m),"create masked shadow shader");return m; };
    VkShaderModule mv{},mf{};
    try {
        mv=load("shadow_mask.vert.spv"); shadowDiagnosticStep(); mf=load("shadow_mask.frag.spv"); shadowDiagnosticStep();
        VkPipelineShaderStageCreateInfo maskedStages[2]{}; maskedStages[0]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; maskedStages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;maskedStages[0].module=mv;maskedStages[0].pName="main";
        maskedStages[1]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};maskedStages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;maskedStages[1].module=mf;maskedStages[1].pName="main";
        std::array<VkVertexInputAttributeDescription,2> attrs{{va,{3,0,VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex,uv)}}};vi.vertexAttributeDescriptionCount=attrs.size();vi.pVertexAttributeDescriptions=attrs.data();
        gp.stageCount=2;gp.pStages=maskedStages;gp.layout=maskLayout_;
        check(vkCreateGraphicsPipelines(device_.logical,VK_NULL_HANDLE,1,&gp,nullptr,&maskPipeline_),"create masked shadow pipeline");
        shadowDiagnosticStep();
        rs.cullMode=VK_CULL_MODE_NONE;
        check(vkCreateGraphicsPipelines(device_.logical,VK_NULL_HANDLE,1,&gp,nullptr,&maskDoublePipeline_),"create double-sided masked shadow pipeline");
        shadowDiagnosticStep();
    } catch(...) { vkDestroyShaderModule(device_.logical,mf,nullptr);vkDestroyShaderModule(device_.logical,mv,nullptr);throw; }
    vkDestroyShaderModule(device_.logical,mf,nullptr);vkDestroyShaderModule(device_.logical,mv,nullptr);
}
void ShadowPass::record(VkCommandBuffer cmd,size_t frame,const glm::mat4& projection,const MeshBuffers& meshes,std::span<const DrawItem> items,const Textures& textures) const {
    VkClearValue clear{}; clear.depthStencil={1,0};
    VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO}; begin.renderPass=pass_; begin.framebuffer=framebuffers_.at(frame); begin.renderArea.extent={size_,size_}; begin.clearValueCount=1; begin.pClearValues=&clear;
    vkCmdBeginRenderPass(cmd,&begin,VK_SUBPASS_CONTENTS_INLINE);
    VkViewport viewport{0,0,float(size_),float(size_),0,1}; VkRect2D scissor{{0,0},{size_,size_}};
    vkCmdSetViewport(cmd,0,1,&viewport); vkCmdSetScissor(cmd,0,1,&scissor);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline_); meshes.bind(cmd);
    for(const auto& item:items) {
        if(item.water || item.skipShadow) continue; // Water and dynamic droplets do not cast.
        const auto& material=textures.material(item.material);
        if(material.alphaMode==AlphaMode::Mask) {
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,material.doubleSided ? maskDoublePipeline_ : maskPipeline_);
            const glm::mat4 mvp=projection*item.object.model;
            const glm::vec4 coverage(1,material.alphaCutoff,material.factor[3],0);
            auto set=textures.set(item.material);
            vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,maskLayout_,0,1,&set,0,nullptr);
            vkCmdPushConstants(cmd,maskLayout_,VK_SHADER_STAGE_VERTEX_BIT,0,64,&mvp);
            vkCmdPushConstants(cmd,maskLayout_,VK_SHADER_STAGE_FRAGMENT_BIT,64,16,&coverage);
        } else {
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,material.doubleSided ? doublePipeline_ : pipeline_);
            const std::array matrices{projection,item.object.model};
            vkCmdPushConstants(cmd,layout_,VK_SHADER_STAGE_VERTEX_BIT,0,128,matrices.data());
        }
        meshes.draw(cmd,item.mesh);
    }
    vkCmdEndRenderPass(cmd);
}
ShadowPass::~ShadowPass() {
    vkDestroyPipeline(device_.logical,maskDoublePipeline_,nullptr); vkDestroyPipeline(device_.logical,doublePipeline_,nullptr);
    vkDestroyPipeline(device_.logical,maskPipeline_,nullptr); vkDestroyPipelineLayout(device_.logical,maskLayout_,nullptr);
    vkDestroyPipeline(device_.logical,pipeline_,nullptr); vkDestroyPipelineLayout(device_.logical,layout_,nullptr);
    vkDestroyDescriptorPool(device_.logical,pool_,nullptr); vkDestroyDescriptorSetLayout(device_.logical,descriptorLayout_,nullptr);
    for(auto framebuffer:framebuffers_) vkDestroyFramebuffer(device_.logical,framebuffer,nullptr);
    vkDestroyRenderPass(device_.logical,pass_,nullptr);
}
