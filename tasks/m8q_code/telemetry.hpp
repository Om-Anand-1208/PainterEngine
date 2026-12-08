#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>
namespace painter::quality {
struct Summary{size_t count;double mean,median,p95,p99,slow1fps,overBudget;};
// 1% low defined here as reciprocal of mean of slowest ceil(1%) intervals.
inline Summary summarize(std::vector<double> v,double budget){
 if(v.empty()||!std::isfinite(budget)||budget<=0)throw std::invalid_argument("empty window/budget");
 double sum=0;size_t miss=0;for(double x:v){if(!std::isfinite(x)||x<=0)throw std::invalid_argument("bad interval");sum+=x;miss+=x>budget;}
 std::sort(v.begin(),v.end());auto q=[&](double p){return v.at(size_t(std::ceil(p*v.size()))-1);};
 size_t k=std::max<size_t>(1,size_t(std::ceil(v.size()*.01)));double tail=0;for(size_t i=v.size()-k;i<v.size();++i)tail+=v[i];
 return {v.size(),sum/v.size(),(v[(v.size()-1)/2]+v[v.size()/2])/2,q(.95),q(.99),1000*k/tail,double(miss)/v.size()};
}
inline std::optional<double> timestampMs(uint64_t a,uint64_t b,unsigned validBits,double nsPerTick){
 if(!validBits||validBits>64||!std::isfinite(nsPerTick)||nsPerTick<=0)return {};
 uint64_t mask=validBits==64?~uint64_t(0):(uint64_t(1)<<validBits)-1;
 return double((b-a)&mask)*nsPerTick/1e6;
}
class Window{std::vector<double> v_;size_t cap_;public:explicit Window(size_t cap=300):cap_(cap){if(!cap||cap>10000)throw std::invalid_argument("window cap");v_.reserve(cap);}void clear(){v_.clear();}std::optional<Summary> add(double ms,double budget){if(!std::isfinite(ms)||ms<=0)throw std::invalid_argument("interval");v_.push_back(ms);if(v_.size()<cap_)return {};auto s=summarize(v_,budget);v_.clear();return s;}};
}
