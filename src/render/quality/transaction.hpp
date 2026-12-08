#pragma once
#include <memory>
#include <utility>
#include <stdexcept>
namespace painter::quality {
// Single render-thread owner. Factory and drain may throw. Commit cannot throw.
// Never applies to VkSwapchainKHR itself: WSI retirement is not reversible.
template<class T, class Factory, class Drain>
void replaceResources(std::unique_ptr<T>& active, Factory&& factory, Drain&& drain) {
    auto candidate = std::forward<Factory>(factory)();
    if (!candidate) throw std::runtime_error("empty quality candidate");
    std::forward<Drain>(drain)();
    active.swap(candidate);
}
}
