#include "render/Buffer.hpp"
#include <cstring>
#include <optional>

#ifdef PAINTER_TESTS
namespace { thread_local int bufferFailpoint = 0; }
void Buffer::setDiagnosticFailpoint(int point) { bufferFailpoint = point; }
static void bufferDiagnosticStep(int point) {
    if (bufferFailpoint == point) { bufferFailpoint = 0; throw std::runtime_error("Injected buffer failure"); }
}
#else
static void bufferDiagnosticStep(int) {}
#endif

uint32_t memoryType(const Device& device, uint32_t mask, VkMemoryPropertyFlags required,
                    VkMemoryPropertyFlags preferred) {
    VkPhysicalDeviceMemoryProperties props;
    vkGetPhysicalDeviceMemoryProperties(device.physical, &props);
    std::optional<uint32_t> fallback;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        auto flags = props.memoryTypes[i].propertyFlags;
        if (!(mask & (1u << i)) || (flags & required) != required) continue;
        if ((flags & preferred) == preferred) return i;
        if (!fallback) fallback = i;
    }
    if (fallback) return *fallback;
    throw std::runtime_error("No compatible Vulkan memory type");
}

void Buffer::create(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage,
                    VkMemoryPropertyFlags required) {
    device_ = device.logical;
    size_ = size;
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateBuffer(device_, &info, nullptr, &buffer_), "create buffer");
    bufferDiagnosticStep(1);
    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(device_, buffer_, &requirements);
    bool map = required & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = requirements.size;
    alloc.memoryTypeIndex = memoryType(device, requirements.memoryTypeBits, required,
                                       map ? VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : 0);
    check(vkAllocateMemory(device_, &alloc, nullptr, &memory_), "allocate buffer memory");
    bufferDiagnosticStep(2);
    check(vkBindBufferMemory(device_, buffer_, memory_, 0), "bind buffer memory");
    bufferDiagnosticStep(3);
    if (map) {
        VkPhysicalDeviceMemoryProperties props;
        vkGetPhysicalDeviceMemoryProperties(device.physical, &props);
        coherent_ = props.memoryTypes[alloc.memoryTypeIndex].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        check(vkMapMemory(device_, memory_, 0, VK_WHOLE_SIZE, 0, &mapped_), "map buffer");
        bufferDiagnosticStep(4);
    }
}

void Buffer::write(std::span<const std::byte> bytes, VkDeviceSize offset) {
    if (!mapped_ || offset > size_ || bytes.size() > size_ - offset)
        throw std::out_of_range("Invalid mapped buffer write");
    std::memcpy(static_cast<std::byte*>(mapped_) + offset, bytes.data(), bytes.size());
    if (!coherent_) {
        // Dedicated, wholly mapped allocation. The range satisfies nonCoherentAtomSize.
        VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
        range.memory = memory_;
        range.size = VK_WHOLE_SIZE;
        check(vkFlushMappedMemoryRanges(device_, 1, &range), "flush buffer write");
    }
}

void Buffer::read(std::span<std::byte> bytes) {
    if (!mapped_ || bytes.size() > size_) throw std::out_of_range("Invalid mapped buffer read");
    if (!coherent_) {
        VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
        range.memory = memory_;
        range.size = VK_WHOLE_SIZE;
        check(vkInvalidateMappedMemoryRanges(device_, 1, &range), "invalidate buffer read");
    }
    std::memcpy(bytes.data(), mapped_, bytes.size());
}

Buffer::~Buffer() {
    if (!device_) return;
    if (mapped_) vkUnmapMemory(device_, memory_);
    vkDestroyBuffer(device_, buffer_, nullptr);
    vkFreeMemory(device_, memory_, nullptr);
}
