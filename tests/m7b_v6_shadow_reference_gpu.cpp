#define LIGHT_DIAGNOSTIC
#define GROWTH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include "scene/ShadowProjection.hpp"
#include <fstream>
void exportDepth(Diagnostic& d,uint32_t size,const std::filesystem::path& output){
 if(!d.shadows||!d.shadows->diagnosticReadbackSupported())throw std::runtime_error("shadow readback unsupported");
 VkFormat format=d.shadows->diagnosticFormat();if(format!=VK_FORMAT_D32_SFLOAT&&format!=VK_FORMAT_D16_UNORM)throw std::runtime_error("unexpected shadow format");
 const size_t stride=format==VK_FORMAT_D32_SFLOAT?4:2;Buffer target;target.create(d.device,size_t(size)*size*stride,VK_BUFFER_USAGE_TRANSFER_DST_BIT,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
 VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ai.commandPool=d.pool;ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ai.commandBufferCount=1;VkCommandBuffer cmd{};check(vkAllocateCommandBuffers(d.device.logical,&ai,&cmd),"shadow reference command");
 VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;check(vkBeginCommandBuffer(cmd,&begin),"shadow reference begin");
 VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};barrier.image=d.shadows->diagnosticImage(d.lastShadowFrame);barrier.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1};barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;barrier.oldLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;barrier.srcAccessMask=VK_ACCESS_SHADER_READ_BIT;barrier.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
 VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_DEPTH_BIT,0,0,1};copy.imageExtent={size,size,1};vkCmdCopyImageToBuffer(cmd,barrier.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,target.handle(),1,&copy);
 barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;barrier.newLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;barrier.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
 VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;host.buffer=target.handle();host.size=VK_WHOLE_SIZE;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_HOST_BIT,0,0,nullptr,1,&host,1,&barrier);check(vkEndCommandBuffer(cmd),"shadow reference end");
 VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};VkFence fence{};check(vkCreateFence(d.device.logical,&fi,nullptr,&fence),"shadow reference fence");VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cmd;auto result=vkQueueSubmit(d.device.graphics,1,&submit,fence);if(result==VK_SUCCESS)result=vkWaitForFences(d.device.logical,1,&fence,VK_TRUE,UINT64_MAX);vkDestroyFence(d.device.logical,fence,nullptr);check(result,"shadow reference submit");
 std::vector<uint8_t> raw(size_t(size)*size*stride);target.read(std::as_writable_bytes(std::span(raw)));vkFreeCommandBuffers(d.device.logical,d.pool,1,&cmd);
 std::ofstream out(output,std::ios::binary);out<<"P5\n"<<size<<' '<<size<<"\n255\n";size_t occupied=0;
 for(size_t i=0;i<size_t(size)*size;++i){bool hit;if(stride==4){float z;std::memcpy(&z,raw.data()+i*4,4);hit=std::isfinite(z)&&z<1.f;}else{uint16_t z;std::memcpy(&z,raw.data()+i*2,2);hit=z<65535;}out.put(hit?char(255):char(0));occupied+=hit;}
 if(!out || !occupied)throw std::runtime_error("shadow reference write failed or empty");std::cout<<output<<" depth-covered "<<occupied<<"/"<<size_t(size)*size<<"\n";
}
int main(int argc,char**argv){try{
 if(argc!=4)throw std::runtime_error("expected source reference output directory");auto source=loadGlb(argv[1]),reference=loadGlb(argv[2]);std::vector<DrawItem> all;
 for(const auto& i:source.items)all.push_back({i.mesh,i.object,i.material});if(all.empty())throw std::runtime_error("empty tree");
 std::atomic_uint warnings{};{Window window(false);Device device;device.initialize(window,warnings);Camera camera;camera.setView({8,8,12},{0,2,0});auto vp=Camera::projection(float(extent.width)/extent.height)*camera.view();
  for(int lightIndex=0;lightIndex<2;++lightIndex){LightConfig light;if(lightIndex)light.direction={.55f,.7f,-.45f};auto projection=shadowProjection(source.meshes,all,light.direction);
   for(int pass=0;pass<5;++pass){bool high=pass==4,policy=pass%2==1;uint32_t size=high?2048u:(pass<2?512u:1024u);auto& scene=high?reference:source;std::vector<DrawItem> leaves;
    for(const auto& i:scene.items)if(scene.materials.material(i.material).alphaMode==AlphaMode::Mask){const auto& tex=scene.materials.texture(scene.materials.material(i.material).texture);if(high&&(tex.sampler.minFilter!=9729||tex.sampler.magFilter!=9729))throw std::runtime_error("reference sampler not base linear");leaves.push_back({i.mesh,i.object,i.material});}
    auto dir=std::filesystem::path(argv[3])/(high?"reference-2048":std::string(policy?"coverage-":"ordinary-")+std::to_string(size));std::filesystem::create_directories(dir);Diagnostic d(device);d.init(false,false,&scene,vp,false,true,light,size,projection,false,false,nullptr,high?false:policy);d.draw(leaves);exportDepth(d,size,dir/(std::to_string(lightIndex)+".pgm"));
   }
  }
 }if(warnings)throw std::runtime_error("Vulkan validation warning");
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
