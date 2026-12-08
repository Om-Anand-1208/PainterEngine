#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "render/quality/quality.hpp"
#include "render/quality/scaled_target.hpp"
#include "render/quality/composite_pipeline.hpp"
#include "platform/mobile/HudPipeline.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace painter::quality;
static void require(bool v,const char* message){if(!v)throw std::runtime_error(message);}
struct Offscreen {
 Diagnostic& d; Pipeline scene; VkRenderPass output{};VkFramebuffer framebuffer{};
 std::unique_ptr<Composite> composite;std::unique_ptr<painter::explore::HudPipeline> hud;
 std::array<std::unique_ptr<Target>,2> targets{};Buffer hudBuffer;
 explicit Offscreen(Diagnostic& source,VkExtent2D size):d(source),scene(source.device.logical){
  auto& device=d.device;const VkFormat format=VK_FORMAT_R8G8B8A8_SRGB;
  scene.initialize(format,device.depthFormat,d.cameraLayout,d.textures.layout(),std::filesystem::path(SDL_GetBasePath())/"shaders",VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,true);
  VkAttachmentDescription a{};a.format=format;a.samples=VK_SAMPLE_COUNT_1_BIT;a.loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a.storeOp=VK_ATTACHMENT_STORE_OP_STORE;a.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;a.finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;
  VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&a;rp.subpassCount=1;rp.pSubpasses=&sub;check(vkCreateRenderPass(device.logical,&rp,nullptr,&output),"create test composite pass");
  VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};fb.renderPass=output;fb.attachmentCount=1;fb.pAttachments=&d.view;fb.width=extent.width;fb.height=extent.height;fb.layers=1;check(vkCreateFramebuffer(device.logical,&fb,nullptr,&framebuffer),"create test output framebuffer");
  composite=std::make_unique<Composite>(device.logical);composite->initialize(output,std::filesystem::path(SDL_GetBasePath())/"shaders");
  hud=std::make_unique<painter::explore::HudPipeline>(device.logical);hud->initialize(output,std::filesystem::path(SDL_GetBasePath())/"shaders");
  for(unsigned i=0;i<2;++i){targets[i]=Target::make(device.physical,device.logical,size,format,device.depthFormat,scene.renderPass());composite->bindImage(i,targets[i]->colour.view);}
  using V=painter::explore::HudVertex;const std::array<V,6> marker{{{.75f,.75f,1,1,1,1},{1,.75f,1,1,1,1},{1,1,1,1,1,1},{.75f,.75f,1,1,1,1},{1,1,1,1,1,1},{.75f,1,1,1,1,1}}};
  hudBuffer.create(device,sizeof(marker),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);hudBuffer.write(std::as_bytes(std::span(marker)));
 }
 ~Offscreen(){auto device=d.device.logical;vkDeviceWaitIdle(device);if(framebuffer)vkDestroyFramebuffer(device,framebuffer,nullptr);for(auto& x:targets)x.reset();hud.reset();composite.reset();if(output)vkDestroyRenderPass(device,output,nullptr);}
 std::vector<uint8_t> draw(std::span<const DrawItem> items,unsigned slot,bool marker){
  auto& device=d.device;VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ai.commandPool=d.pool;ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ai.commandBufferCount=1;VkCommandBuffer cmd{};check(vkAllocateCommandBuffers(device.logical,&ai,&cmd),"test allocate");
  VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;check(vkBeginCommandBuffer(cmd,&begin),"test begin");
  scene.record(cmd,targets[slot]->framebuffer,targets[slot]->extent,{d.meshes,items,d.camera,d.textures});targets[slot]->visibleToComposite(cmd);
  VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};pass.renderPass=output;pass.framebuffer=framebuffer;pass.renderArea.extent=extent;vkCmdBeginRenderPass(cmd,&pass,VK_SUBPASS_CONTENTS_INLINE);composite->record(cmd,slot,extent);if(marker)hud->record(cmd,hudBuffer.handle(),6);vkCmdEndRenderPass(cmd);
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;b.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;b.oldLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;b.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.image=d.image;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&b);
  VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={extent.width,extent.height,1};vkCmdCopyImageToBuffer(cmd,d.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,d.readback.handle(),1,&copy);check(vkEndCommandBuffer(cmd),"test end");
  VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};VkFence fence{};check(vkCreateFence(device.logical,&fi,nullptr,&fence),"test fence");VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cmd;auto result=vkQueueSubmit(device.graphics,1,&submit,fence);if(result==VK_SUCCESS)result=vkWaitForFences(device.logical,1,&fence,VK_TRUE,UINT64_MAX);vkDestroyFence(device.logical,fence,nullptr);check(result,"test submit");
  std::vector<uint8_t> bytes(extent.width*extent.height*4);d.readback.read(std::as_writable_bytes(std::span(bytes)));vkFreeCommandBuffers(device.logical,d.pool,1,&cmd);return bytes;
 }
};
int main(){try{
 std::atomic_uint messages{};{
  Window window(false);Device device;device.initialize(window,messages);Diagnostic direct(device);direct.init(true);DrawItem quad{0,{glm::mat4(1),glm::vec4(1)},1};
  auto reference=direct.draw(std::span(&quad,1));
  for(auto dims:{VkExtent2D{10,10},VkExtent2D{13,13},VkExtent2D{16,16},VkExtent2D{13,9}}){
   Offscreen f(direct,dims);
   if(dims.width==10){
    for(int point=1;point<=9;++point){bool injected=false;diagnosticFailpoint=point;try{auto failed=Target::make(device.physical,device.logical,dims,VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,f.scene.renderPass());}catch(const std::runtime_error& e){injected=std::string(e.what()).find("Injected quality")!=std::string::npos;}require(injected,"scaled target failpoint not reached");}
    for(int point=1;point<=8;++point){bool injected=false;diagnosticFailpoint=point;try{Composite failed(device.logical);failed.initialize(f.output,std::filesystem::path(SDL_GetBasePath())/"shaders");}catch(const std::runtime_error& e){injected=std::string(e.what()).find("Injected quality")!=std::string::npos;}require(injected,"composite failpoint not reached");}
    diagnosticFailpoint=0;std::cout<<"PASS 17 injected target and composite failures\n";
   }
   auto a=f.draw(std::span(&quad,1),0,false);auto b=f.draw(std::span(&quad,1),1,false);require(a==b,"cross-slot image mismatch");
   for(auto [x,y]:std::array<std::pair<int,int>,4>{{{2,2},{13,2},{2,13},{13,13}}})for(int c=0;c<4;++c){auto idx=(y*16+x)*4+c;require(std::abs(int(a[idx])-int(reference[idx]))<=2,"scaled colour or orientation mismatch");}
   if(dims.width==16&&dims.height==16){int max=0;for(size_t i=0;i<a.size();++i)max=std::max(max,std::abs(int(a[i])-int(reference[i])));require(max<=1,"100% composite differs from direct");std::cout<<"100% max channel error "<<max<<"\n";}
   auto marked=f.draw(std::span(&quad,1),0,true);for(int y=14;y<16;++y)for(int x=14;x<16;++x)for(int c=0;c<3;++c)require(marked[(y*16+x)*4+c]>=254,"native HUD marker missing");
   std::cout<<"PASS target "<<dims.width<<"x"<<dims.height<<" slot isolation, color, native HUD\n";
  }
 }require(messages==0,"Vulkan validation message");return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
