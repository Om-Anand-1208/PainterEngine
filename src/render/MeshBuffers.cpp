#include "render/MeshBuffers.hpp"
#include <limits>
#include <iostream>

void MeshBuffers::upload(const Device& device, VkCommandPool pool, const MeshRegistry& registry) {
    auto packed = packMeshes(registry);
    ranges_ = std::move(packed.ranges);
    auto& vertices = packed.vertices;
    auto& indices = packed.indices;
    std::cout << "Geometry: " << registry.size() << " meshes, " << vertices.size() << " vertices, " << indices.size() << " indices, " << vertices.size() * sizeof(Vertex) + indices.size() * sizeof(uint32_t) << " bytes\n";
    auto vertexData = std::as_bytes(std::span(vertices));
    auto indexData = std::as_bytes(std::span(indices));
    Buffer staging;
    staging.create(device, vertexData.size() + indexData.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    staging.write(vertexData);
    staging.write(indexData, vertexData.size());
    vertices_.create(device, vertexData.size(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                     VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    indices_.create(device, indexData.size(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = pool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    VkCommandBuffer cmd{};
    check(vkAllocateCommandBuffers(device.logical, &alloc, &cmd), "allocate upload commands");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &begin), "begin mesh upload");
    VkBufferCopy vertexCopy{0, 0, vertexData.size()}, indexCopy{vertexData.size(), 0, indexData.size()};
    vkCmdCopyBuffer(cmd, staging.handle(), vertices_.handle(), 1, &vertexCopy);
    vkCmdCopyBuffer(cmd, staging.handle(), indices_.handle(), 1, &indexCopy);
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                         0, 1, &barrier, 0, nullptr, 0, nullptr);
    check(vkEndCommandBuffer(cmd), "end mesh upload");
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    check(vkQueueSubmit(device.graphics, 1, &submit, VK_NULL_HANDLE), "submit mesh upload");
    check(vkQueueWaitIdle(device.graphics), "complete startup upload");
    vkFreeCommandBuffers(device.logical, pool, 1, &cmd);
}

void MeshBuffers::bind(VkCommandBuffer cmd) const {
    VkBuffer buffer = vertices_.handle();
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &buffer, &offset);
    vkCmdBindIndexBuffer(cmd, indices_.handle(), 0, VK_INDEX_TYPE_UINT32);
}

void MeshBuffers::draw(VkCommandBuffer cmd, MeshId mesh) const {
    const auto& range = ranges_.at(static_cast<size_t>(mesh));
    vkCmdDrawIndexed(cmd, range.count, 1, range.firstIndex, range.baseVertex, 0);
}
