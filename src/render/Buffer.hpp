#pragma once
#include "render/Device.hpp"
#include <span>
#include <cstddef>

uint32_t memoryType(const Device& device, uint32_t mask, VkMemoryPropertyFlags required,
                    VkMemoryPropertyFlags preferred = 0);

class Buffer {
public:
    Buffer() = default;
    ~Buffer();
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    void create(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage,
                VkMemoryPropertyFlags required);
    void write(std::span<const std::byte> bytes, VkDeviceSize offset = 0);
    void read(std::span<std::byte> bytes);
    VkBuffer handle() const { return buffer_; }
#ifdef PAINTER_TESTS
    static void setDiagnosticFailpoint(int point);
#endif

private:
    VkDevice device_{};
    VkBuffer buffer_{};
    VkDeviceMemory memory_{};
    VkDeviceSize size_{};
    void* mapped_{};
    bool coherent_{};
};
