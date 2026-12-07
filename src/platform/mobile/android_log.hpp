#pragma once
#ifdef __ANDROID__
#include <android/log.h>
#include <sstream>
#include "frame_stats.hpp"
namespace painter::mobile {
inline void logText(const std::string& text) {
    std::istringstream lines(text);std::string line;
    while(std::getline(lines,line))__android_log_write(ANDROID_LOG_INFO,"PainterEngine",line.c_str());
}
inline void logFrameSummary(const char* kind,const Summary& s) {
    // Report interval summaries at bounded intervals. GPU times are not FPS.
    __android_log_print(ANDROID_LOG_INFO,"PainterEngine",
        "PAINTER_SUMMARY kind=%s n=%zu median=%.4f p95=%.4f p99=%.4f max=%.4f miss=%.5f mean=%.4f",
        kind,s.count,s.median,s.p95,s.p99,s.max,s.missFraction,s.mean);
}
}
#endif
