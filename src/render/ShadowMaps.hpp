#pragma once
#include "render/Device.hpp"
#include <array>

#ifdef PAINTER_TESTS
void setShadowFailpoint(int point);
void shadowDiagnosticStep();
#else
inline void shadowDiagnosticStep() {}
#endif

// Frame-local storage; shadow passes and descriptors will own separate lifetimes.
class ShadowMaps {
public:
    explicit ShadowMaps(const Device& device) : device_(device) {}
    ~ShadowMaps();
    ShadowMaps(const ShadowMaps&) = delete;
    ShadowMaps& operator=(const ShadowMaps&) = delete;
    void initialize(uint32_t size);
    VkFormat format() const { return format_; }
    VkDeviceSize allocationBytes() const { return allocationBytes_; }
    VkImageView view(size_t frame) const { return frames_.at(frame).view; }
    VkImage image(size_t frame) const { return frames_.at(frame).image; }
    VkSampler sampler() const { return sampler_; }
    bool supportsReadback() const { return transferSupported_; }
private:
    struct Frame { VkImage image{}; VkDeviceMemory memory{}; VkImageView view{}; };
    const Device& device_;
    std::array<Frame,2> frames_{};
    VkFormat format_{VK_FORMAT_UNDEFINED};
    VkSampler sampler_{};
    VkDeviceSize allocationBytes_{};
    bool transferSupported_{};
};
