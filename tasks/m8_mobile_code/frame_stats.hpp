#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>
namespace painter::mobile {
struct Summary {
    size_t count{};
    double median{},p95{},p99{},max{},missFraction{},mean{};
};
inline Summary summarize(std::vector<double> milliseconds,double targetMs) {
    if(milliseconds.empty()||!std::isfinite(targetMs)||targetMs<=0)
        throw std::invalid_argument("empty samples or invalid frame budget");
    double sum=0;
    size_t late=0;
    for(double x:milliseconds) {
        if(!std::isfinite(x)||x<0) throw std::invalid_argument("invalid frame duration");
        sum+=x;
        late+=x>targetMs;
    }
    if(!std::isfinite(sum)) throw std::invalid_argument("duration sum overflow");
    std::sort(milliseconds.begin(),milliseconds.end());
    size_t n=milliseconds.size();
    auto nearest=[&](double q) {return milliseconds[std::max<size_t>(1,size_t(std::ceil(q*n)))-1];};
    return {n, n%2?milliseconds[n/2]:(milliseconds[n/2-1]+milliseconds[n/2])/2,
            nearest(.95),nearest(.99),milliseconds.back(),double(late)/n,sum/n};
}
// Do not mix GPU timings with wall intervals. Do not count suspension gaps.
class PresentIntervals {
    std::vector<double> intervals_;
    double previous_{};
    bool active_{};
    size_t limit_;
public:
    explicit PresentIntervals(size_t limit=120000):limit_(limit) {
        if(!limit) throw std::invalid_argument("zero sample limit");
        intervals_.reserve(std::min<size_t>(limit,4096));
    }
    void resetClock(){active_=false;}
    void clearSamples(){intervals_.clear();}
    void presented(double monotonicMs) {
        if(!std::isfinite(monotonicMs)||monotonicMs<0)
            throw std::invalid_argument("invalid timestamp");
        if(active_) {
            if(monotonicMs<previous_) throw std::invalid_argument("clock moved backwards");
            if(intervals_.size()<limit_) intervals_.push_back(monotonicMs-previous_);
        }
        previous_=monotonicMs; active_=true;
    }
    const std::vector<double>& samples()const{return intervals_;}
};
}
