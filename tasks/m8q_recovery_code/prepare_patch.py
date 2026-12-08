#!/usr/bin/env python3
"""Prepare reviewable M8Q recovery diff against the pinned source. No repo writes."""
import argparse, difflib, hashlib, re
from pathlib import Path
PIN = {
 "src/render/Swapchain.cpp":"2b20aacaa87858bc0c00613fd4cf9c346682b687",
 "src/render/Swapchain.hpp":"ae086976de134fc5ede80de0a8d24946a2e3f052",
 "src/render/Renderer.cpp":"6cbbcf71dc96e08fa1936ad23930cafab4b7e723",
 "src/render/Renderer.hpp":"ee2ce398897166348a5c5efa2385737e361105d6",
 "src/main.cpp":"cefd4f3072cd74553b15ef295811dd0e6b167e62",
}
def blob(b):
    return hashlib.sha1(f"blob {len(b)}\0".encode()+b).hexdigest()
def once(s,a,b):
    if s.count(a)!=1: raise ValueError("expected exactly one anchor: "+a[:100])
    return s.replace(a,b,1)
def slice_between(s,a,b):
    i=s.index(a);j=s.index(b,i)
    return s[i:j]
def refactor(src):
    out=dict(src)
    k="src/render/Swapchain.hpp"; s=src[k]
    s=once(s,"pipeline_(device.logical)","format_(VK_FORMAT_UNDEFINED)")
    s=once(s,"    VkExtent2D sceneExtent() const { return sceneExtent_; }\n    unsigned effectiveScale() const { return effectiveScale_; }\n    bool compositeEnabled() const { return composite_ != nullptr; }",
        """    VkExtent2D sceneExtent() const { return resources_ ? resources_->sceneExtent_ : VkExtent2D{}; }
    unsigned effectiveScale() const { return resources_ ? resources_->effectiveScale_ : 100; }
    bool compositeEnabled() const { return resources_ && resources_->composite_ != nullptr; }
    // Caller must drain graphics before committing. Does not recreate WSI.
    void reconfigure(VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout,
        const std::filesystem::path& shaderDir, bool lighting, VkDescriptorSetLayout shadowLayout,
        bool painterly, bool hybrid, bool environment, bool hud, unsigned scale, bool forceComposite);""")
    s=once(s,"        DepthAttachment depth;\n        VkFramebuffer framebuffer{};\n","")
    s=once(s,"    Pipeline pipeline_;\n","    VkFormat format_;\n")
    a=s.index("    VkExtent2D sceneExtent_{};")
    b=s.index("    uint32_t presentId_",a)
    fields=s[a:b]
    s=s[:a]+"""    struct RenderResources {
        struct FrameTarget { DepthAttachment depth; VkFramebuffer framebuffer{}; };
        const Device& device_;
        Pipeline pipeline_;
        std::vector<FrameTarget> targets;
        explicit RenderResources(const Device& d):device_(d),pipeline_(d.logical){}
        ~RenderResources();
"""+''.join("    "+l+"\n" for l in fields.splitlines())+"""    };
    std::unique_ptr<RenderResources> resources_;
"""+s[b:]
    out[k]=s

    k="src/render/Swapchain.cpp"; s=src[k]
    s=once(s,"#include <algorithm>","#include <algorithm>\n#include <utility>\n#include \"render/quality/transaction.hpp\"")
    s=once(s,"    auto format = chooseFormat(formats);","    auto format = chooseFormat(formats);\n    format_ = format.format;")
    start=s.index("    if (scale<50")
    end=s.index("    images_.resize(images.size());",start)
    body=s[start:end]
    body=once(body,"    // A poll can append up to 32 records before the 300-sample window is flushed.\n    if(device_.displayTiming)displayIntervals_.reserve(332);\n","")
    # Candidate must not publish effective-scale logs until the transaction commits.
    body=re.sub(r'#ifdef __ANDROID__\n\s*__android_log_print\([^\n]*PAINTER_SCALE[^\n]*\n#endif\n','',body)
    body=re.sub(r'#ifdef __ANDROID__\n\s*else __android_log_print\([^\n]*PAINTER_SCALE[^\n]*\n#endif\n','',body)
    body=once(body,"    [[maybe_unused]] const auto requestedScale = scale;\n","")
    body=body.replace("format.format","format_")
    body=once(body,"hud && !composite);","hud && !composite);\\n    painter::quality::failStep();")
    body=once(body,'"create composite render pass");','"create composite render pass"); painter::quality::failStep();')
    body=once(body,"outputHud_->initialize(outputPass_,shaderDir); }","outputHud_->initialize(outputPass_,shaderDir); painter::quality::failStep(); }")
    body=body.replace("Scaled scene: ","Candidate scaled scene: ")
    for field in ("effectiveScale_","sceneExtent_","pipeline_","outputPass_","composite_","outputHud_","scaledTargets_"):
        body=re.sub(r'\b'+field+r'\b','candidate->'+field,body)
    fb=slice_between(s,"        if (!composite) target.depth.create","        VkSemaphoreCreateInfo semaphore")
    fb=fb.replace("target.view","images_[i].view")
    fb=fb.replace("outputPass_","candidate->outputPass_").replace("pipeline_","candidate->pipeline_")
    fb=once(fb,"        if (!composite) target.depth.create(device_, extent_, device_.depthFormat);",
            "        if (!composite) { target.depth.create(device_, extent_, device_.depthFormat); painter::quality::failStep(); }")
    fb += "        painter::quality::failStep();\n"
    s=s[:start]+"""    if(device_.displayTiming)displayIntervals_.reserve(332);
"""+s[end:]
    s=once(s,slice_between(s,"        if (!composite) target.depth.create","        VkSemaphoreCreateInfo semaphore"),"")
    s=once(s,"    std::cout << \"Swapchain: \"","    reconfigure(cameraLayout,textureLayout,shaderDir,lighting,shadowLayout,painterly,hybrid,environment,hud,scale,forceComposite);\n    std::cout << \"Swapchain: \"")
    method="""void Swapchain::reconfigure(VkDescriptorSetLayout cameraLayout, VkDescriptorSetLayout textureLayout,
        const std::filesystem::path& shaderDir, bool lighting, VkDescriptorSetLayout shadowLayout,
        bool painterly, bool hybrid, bool environment, bool hud, unsigned scale, bool forceComposite) {
    [[maybe_unused]] const auto requestedScale=scale;
    painter::quality::replaceResources(resources_, [&]{
        auto candidate=std::make_unique<RenderResources>(device_);
"""+body+"""
    candidate->targets.resize(images_.size());
    for(size_t i=0;i<images_.size();++i) {
        auto& target=candidate->targets[i];
"""+fb+"""
    }
    return candidate;
    }, []{}); // Renderer drained before this call; initial setup has no submissions.
#ifdef __ANDROID__
    const auto& r=*resources_;
    const auto bytes=r.composite_ ? r.scaledTargets_[0]->colour.bytes+r.scaledTargets_[0]->depth.bytes+
        r.scaledTargets_[1]->colour.bytes+r.scaledTargets_[1]->depth.bytes : 0;
    __android_log_print(ANDROID_LOG_INFO,"PainterEngine",
        "PAINTER_SCALE requested=%u effective=%u width=%u height=%u allocation_bytes=%llu path=%s",
        requestedScale,r.effectiveScale_,r.sceneExtent_.width,r.sceneExtent_.height,
        static_cast<unsigned long long>(bytes),r.composite_?"composite":"direct");
#endif
}
Swapchain::RenderResources::~RenderResources() {
    for(auto& t:targets) {
        vkDestroyFramebuffer(device_.logical,t.framebuffer,nullptr);
        t.depth.destroy(device_.logical);
    }
    outputHud_.reset();
    composite_.reset();
    for(auto& t:scaledTargets_)t.reset();
    vkDestroyRenderPass(device_.logical,outputPass_,nullptr);
}
"""
    s=once(s,"void Swapchain::record(",method+"\nvoid Swapchain::record(")
    record=slice_between(s,"void Swapchain::record(","VkResult Swapchain::present(")
    new=once(record,"    if (!composite_) {","    const auto& r=*resources_;\n    if (!composite_) {")
    new=new.replace("images_[index].framebuffer","r.targets[index].framebuffer")
    for field in ("pipeline_","outputPass_","composite_","outputHud_","scaledTargets_","sceneExtent_"):
        new=re.sub(r'\b'+field+r'\b','r.'+field,new)
    s=once(s,record,new)
    s=once(s,"Swapchain::~Swapchain() {\n","Swapchain::~Swapchain() {\n    resources_.reset(); // release framebuffer references before WSI views\n")
    s=once(s,"        vkDestroyFramebuffer(device_.logical, target.framebuffer, nullptr);\n        target.depth.destroy(device_.logical);\n","")
    s=once(s,"    for(auto& target:scaledTargets_) target.reset();\n    outputHud_.reset();composite_.reset();\n    vkDestroyRenderPass(device_.logical,outputPass_,nullptr);\n","")
    out[k]=s

    k="src/render/Renderer.hpp";s=src[k]
    s=once(s,"    void setScale(unsigned percent);","    void applyRenderQuality(unsigned percent, uint32_t shadowSize);\n    void setScale(unsigned percent);")
    out[k]=s
    k="src/render/Renderer.cpp";s=src[k]
    a=slice_between(s,"void Renderer::setScale(","void Renderer::resetTimingWindows()")
    s=once(s,a,"""void Renderer::applyRenderQuality(unsigned percent,uint32_t size) {
    if(percent<50||percent>100)throw std::invalid_argument("Render scale must be 50..100");
    if(size!=0 && size!=512 && size!=1024 && size!=2048)throw std::invalid_argument("Invalid shadow size");
    if(percent==scale_ && size==shadowSize_)return;
    if(!swapchain_ || recreate_)throw std::runtime_error("Quality change unavailable during surface recreation");
    const bool changeShadow=size!=shadowSize_;
    std::unique_ptr<ShadowPass> candidate;
    if(changeShadow && size){candidate=std::make_unique<ShadowPass>(device_);candidate->initialize(size,shaderDir_);}
    const auto* selected=changeShadow?candidate.get():shadow_.get();
    // No acquired image or frame recording at this call site. Do not retire WSI.
    waitIdle();
    swapchain_->reconfigure(cameraLayout_,textures_.layout(),shaderDir_,lighting_,
        selected?selected->descriptorLayout():VK_NULL_HANDLE,painterly_,hybrid_,environment_.enabled,hud_,percent,forceComposite_);
    // Old render resources have already been destroyed; only now release old shadow.
    if(changeShadow)shadow_.swap(candidate);
    scale_=percent;shadowSize_=size;
    resetTimingWindows();
}
void Renderer::setScale(unsigned percent) { applyRenderQuality(percent,shadowSize_); }
""")
    a=slice_between(s,"void Renderer::setShadowSize(","void Renderer::waitIdle()")
    s=once(s,a,"void Renderer::setShadowSize(uint32_t size) { applyRenderQuality(scale_,size); }\n")
    out[k]=s

    k="src/main.cpp";s=src[k]
    s=once(s,"                        session.renderer().setShadowSize(options.shadows?preset.shadowSize:0);\n                        session.renderer().setScale(preset.scalePercent);",
      "                        session.renderer().applyRenderQuality(preset.scalePercent,options.shadows?preset.shadowSize:0);")
    # Leave exception routing to integration: device/surface-loss handling needs
    # the existing Android loop's recovery block, not blanket suppression.
    out[k]=s
    return out
def main():
    p=argparse.ArgumentParser();p.add_argument("--repo",type=Path,default=Path("."));p.add_argument("--output",type=Path,required=True);args=p.parse_args()
    src={}
    for name,sha in PIN.items():
        data=(args.repo/name).read_bytes()
        if blob(data)!=sha: raise SystemExit(f"{name}: unexpected blob; manually rebase candidate, no patch emitted")
        src[name]=data.decode()
    out=refactor(src)
    diff=''.join(''.join(difflib.unified_diff(src[k].splitlines(True),out[k].splitlines(True),fromfile='a/'+k,tofile='b/'+k)) for k in PIN)
    args.output.write_text(diff)
    print(f"Generated reviewable diff: {len(diff.splitlines())} lines; no source modified")
if __name__=="__main__":main()
