#pragma once

#include <vulkan/vulkan.h>
#include <stdexcept>
#include <string>
#include <vector>

class VulkanError : public std::runtime_error {
public:
    const VkResult result;
    VulkanError(VkResult r, const char* operation)
        : std::runtime_error(std::string(operation) + " returned VkResult " + std::to_string(r)), result(r) {}
};

inline void check(VkResult result, const char* operation) {
    if (result != VK_SUCCESS)
        throw VulkanError(result, operation);
}

template<class T, class Query>
std::vector<T> enumerate(const char* operation, Query query) {
    for (;;) {
        uint32_t count{};
        check(query(&count, nullptr), operation);
        if (!count) return {};
        std::vector<T> values(count);
        auto result = query(&count, values.data());
        if (result == VK_INCOMPLETE) continue;
        check(result, operation);
        values.resize(count);
        return values;
    }
}
