#pragma once
#include <stdexcept>
#include <utility>
#include <memory>
namespace painter::explore {
// Own resources in dependency order. Explicit reset before rebuild. This class
// does not call Vulkan and is not a substitute for a correct WSI drain.
template<class Device,class Renderer> class Session {
    std::unique_ptr<Device> device_;std::unique_ptr<Renderer> renderer_;
public:
    ~Session(){reset();}
    void reset(){renderer_.reset();device_.reset();}
    template<class D,class R> void rebuild(D&& makeDevice,R&& makeRenderer){reset();auto d=makeDevice();if(!d)throw std::runtime_error("no device");auto r=makeRenderer(*d);if(!r)throw std::runtime_error("no renderer");device_=std::move(d);renderer_=std::move(r);}
    explicit operator bool()const{return bool(renderer_);}
    Renderer& renderer(){if(!renderer_)throw std::logic_error("renderer absent");return *renderer_;}
};
class Retry {unsigned attempts_=0; double next_=0;public:
    void lost(double now){++attempts_;next_=now+.25*attempts_;}
    bool ready(double now,bool drawable)const{return drawable&&attempts_<=4&&now>=next_;}
    bool exhausted()const{return attempts_>4;}
    void stable(){attempts_=0;next_=0;}
    unsigned attempts()const{return attempts_;}
};
}
