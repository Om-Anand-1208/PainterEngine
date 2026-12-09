#include "render/Pipeline.hpp"
#include "render/quality/scaled_target.hpp"

#include <array>
#include <fstream>

namespace {
class Shader {
public:
    Shader(VkDevice device, const std::filesystem::path& path) : device_(device) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const std::streamoff size = file.tellg();
        if (size <= 0 || size % sizeof(uint32_t))
            throw std::runtime_error("Missing or invalid SPIR-V file: " + path.string());
        std::vector<uint32_t> words(static_cast<size_t>(size) / sizeof(uint32_t));
        if (!file.seekg(0).read(reinterpret_cast<char*>(words.data()), size))
            throw std::runtime_error("Cannot read shader: " + path.string());
        VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        info.codeSize = static_cast<size_t>(size);
        info.pCode = words.data();
        check(vkCreateShaderModule(device_, &info, nullptr, &module_), "create shader module");
    }
    ~Shader() { vkDestroyShaderModule(device_, module_, nullptr); }
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    VkPipelineShaderStageCreateInfo stage(VkShaderStageFlagBits kind) const {
        VkPipelineShaderStageCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        info.stage = kind;
        info.module = module_;
        info.pName = "main";
        return info;
    }
private:
    VkDevice device_;
    VkShaderModule module_{};
};
}

void Pipeline::initialize(VkFormat format, VkFormat depthFormat, VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout,
                          const std::filesystem::path& shaderDir, VkImageLayout finalLayout, bool diagnosticUnlit, bool explicitLod, bool diagnosticDepth, bool lighting, VkDescriptorSetLayout shadowLayout, bool painterly, bool hybrid, bool environment, bool hud, bool softShadow, bool animeTone, bool paintedSky) {
    if (paintedSky && !environment) throw std::invalid_argument("Painted sky requires an environment pipeline");
    if (environment && (!lighting || diagnosticUnlit || explicitLod || diagnosticDepth)) throw std::invalid_argument("Environment requires a lit colour pipeline");
    if ((softShadow || animeTone) && (painterly || hybrid || !lighting || diagnosticUnlit || explicitLod || diagnosticDepth)) throw std::invalid_argument("Experimental shading requires standard lit colour");
    if (softShadow && !shadowLayout) throw std::invalid_argument("Soft shadows require a shadow pass");
    painterly_ = painterly;
    maskAllowed_ = !diagnosticUnlit && !explicitLod;
    VkAttachmentDescription colour{};
    colour.format = format;
    colour.samples = VK_SAMPLE_COUNT_1_BIT;
    colour.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colour.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colour.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colour.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colour.finalLayout = finalLayout;
    VkAttachmentReference attachment{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentDescription depth = colour;
    depth.format = depthFormat;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    std::array attachments{colour, depth};
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pDepthStencilAttachment = &depthRef;
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &attachment;
    VkSubpassDependency acquire{};
    acquire.srcSubpass = VK_SUBPASS_EXTERNAL;
    acquire.dstSubpass = 0;
    acquire.srcStageMask = acquire.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
        | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    acquire.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    acquire.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT
        | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo renderPass{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    renderPass.attachmentCount = attachments.size();
    renderPass.subpassCount = renderPass.dependencyCount = 1;
    renderPass.pAttachments = attachments.data();
    renderPass.pSubpasses = &subpass;
    renderPass.pDependencies = &acquire;
    check(vkCreateRenderPass(device_, &renderPass, nullptr, &pass_), "create render pass");
    painter::quality::failStep();
    if (environment) {
        sky_ = std::make_unique<m8a::SkyPipeline>(device_);
        sky_->initialize(pass_, cameraLayout, shaderDir, paintedSky ? textureLayout : VK_NULL_HANDLE);
#ifdef PAINTER_TESTS
        if(failpoint_==3) throw std::runtime_error("Injected sky pipeline failure");
#endif
    }

    if (hud) { hud_=std::make_unique<painter::explore::HudPipeline>(device_); hud_->initialize(pass_,shaderDir); }

    Shader vert(device_, shaderDir / "scene.vert.spv");
    painter::quality::failStep();
    Shader frag(device_, shaderDir / (hybrid ? (shadowLayout ? "hybrid_shadow.frag.spv" : "hybrid_lit.frag.spv") : (painterly ? (shadowLayout ? "art_shadow.frag.spv" : "art_lit.frag.spv") : (shadowLayout ? "shadow_scene.frag.spv" : "scene.frag.spv"))));
    painter::quality::failStep();
    std::array stages{vert.stage(VK_SHADER_STAGE_VERTEX_BIT), frag.stage(VK_SHADER_STAGE_FRAGMENT_BIT)};
    const VkBool32 flags[]{diagnosticUnlit ? VK_TRUE : VK_FALSE, explicitLod ? VK_TRUE : VK_FALSE,
        diagnosticDepth ? VK_TRUE : VK_FALSE, lighting ? VK_TRUE : VK_FALSE, softShadow ? VK_TRUE : VK_FALSE, animeTone ? VK_TRUE : VK_FALSE};
    const VkSpecializationMapEntry map[]{{0, 0, sizeof(VkBool32)}, {1, sizeof(VkBool32), sizeof(VkBool32)},
        {2, 2*sizeof(VkBool32), sizeof(VkBool32)}, {3, 3*sizeof(VkBool32), sizeof(VkBool32)},
        {4, 4*sizeof(VkBool32), sizeof(VkBool32)}, {5, 5*sizeof(VkBool32), sizeof(VkBool32)}};
    VkSpecializationInfo specialization{6, map, sizeof(flags), flags};
    stages[1].pSpecializationInfo = &specialization;
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPushConstantRange object[]{ {VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ObjectData)}, {VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(ObjectData), sizeof(ArtProfile)+16} };
    VkDescriptorSetLayout layouts[]{cameraLayout, textureLayout, shadowLayout};
    layout.setLayoutCount = shadowLayout ? 3 : 2;
    layout.pSetLayouts = layouts;
    layout.pushConstantRangeCount = 2;
    layout.pPushConstantRanges = object;
    check(vkCreatePipelineLayout(device_, &layout, nullptr, &layout_), "create pipeline layout");
    painter::quality::failStep();
    VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkVertexInputBindingDescription binding{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    const std::array<VkVertexInputAttributeDescription, 4> attributes{{
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
        {2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, colour)},
        {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)}
    }};
    input.vertexBindingDescriptionCount = 1;
    input.pVertexBindingDescriptions = &binding;
    input.vertexAttributeDescriptionCount = attributes.size();
    input.pVertexAttributeDescriptions = attributes.data();
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_BACK_BIT;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo msaa{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msaa.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT
                         | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo colourBlend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colourBlend.attachmentCount = 1;
    colourBlend.pAttachments = &blend;
    std::array dynamicStates{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = dynamicStates.size();
    dynamic.pDynamicStates = dynamicStates.data();
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = stages.size();
    info.pStages = stages.data();
    info.pVertexInputState = &input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &msaa;
    VkPipelineDepthStencilStateCreateInfo depthState{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthState.depthTestEnable = VK_TRUE;
    depthState.depthWriteEnable = VK_TRUE;
    depthState.depthCompareOp = VK_COMPARE_OP_LESS;
    info.pDepthStencilState = &depthState;
    info.pColorBlendState = &colourBlend;
    info.pDynamicState = &dynamic;
    info.layout = layout_;
    info.renderPass = pass_;
    check(vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline_), "create scene pipeline");
    painter::quality::failStep();
#ifdef PAINTER_TESTS
    if(failpoint_==1) throw std::runtime_error("Injected double-sided pipeline failure");
#endif
    raster.cullMode=VK_CULL_MODE_NONE;
    check(vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &info, nullptr, &doublePipeline_), "create double-sided scene pipeline");
    painter::quality::failStep();
#ifdef PAINTER_TESTS
    if(failpoint_==2) throw std::runtime_error("Injected double-sided pipeline failure");
#endif
}

void Pipeline::record(VkCommandBuffer cmd, VkFramebuffer framebuffer, VkExtent2D extent, const SceneDraw& draw) const {
    for (const auto& item : draw.items) {
        const auto& material=draw.textures.material(item.material);
        if (material.alphaMode == AlphaMode::Mask && !maskAllowed_) throw std::invalid_argument("MASK unsupported for unlit or explicit-LOD diagnostics");
    }
    std::array<VkClearValue, 2> clear{};
    clear[0].color = {{0.052f, 0.079f, 0.106f, 1.0f}};
    clear[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = pass_;
    pass.framebuffer = framebuffer;
    pass.renderArea.extent = extent;
    pass.clearValueCount = clear.size();
    pass.pClearValues = clear.data();
    vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport viewport{0, 0, static_cast<float>(extent.width), static_cast<float>(extent.height), 0, 1};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &pass.renderArea);
    if (sky_) sky_->record(cmd, draw.camera, draw.panorama);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &draw.camera, 0, nullptr);
    if (draw.shadow) vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 2, 1, &draw.shadow, 0, nullptr);
    draw.meshes.bind(cmd);
    for (const auto& item : draw.items) {
        const auto& material=draw.textures.material(item.material);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,(material.doubleSided || item.lakeWater) ? doublePipeline_ : pipeline_);
        auto textureSet = draw.textures.set(item.material);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 1, 1, &textureSet, 0, nullptr);
        vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(item.object), &item.object);
        if (painterly_) vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(ObjectData), sizeof(item.art), &item.art);
        const glm::vec4 mask(material.alphaMode == AlphaMode::Mask ? 1.f : 0.f, material.alphaCutoff, material.factor[3], item.water ? (item.paintedWater ? 3.f : (item.lakeWater ? 2.f : 1.f)) : 0.f);
        vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(ObjectData)+sizeof(ArtProfile), sizeof(mask), &mask);
        draw.meshes.draw(cmd, static_cast<MeshId>(item.mesh));
    }
    if (draw.hudCount) { if (!hud_) throw std::logic_error("HUD pipeline unavailable"); hud_->record(cmd,draw.hudVertices,draw.hudCount); }
    vkCmdEndRenderPass(cmd);
}

Pipeline::~Pipeline() {
    hud_.reset();
    sky_.reset();
    vkDestroyPipeline(device_, doublePipeline_, nullptr);
    vkDestroyPipeline(device_, pipeline_, nullptr);
    vkDestroyPipelineLayout(device_, layout_, nullptr);
    vkDestroyRenderPass(device_, pass_, nullptr);
}
