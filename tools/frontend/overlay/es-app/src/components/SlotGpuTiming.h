// Optional GPU-query sanity: execution cannot exceed submission-to-read wall time (MIT).
#pragma once
#include <cmath>
#include <cstdint>
namespace slot_scene {
// One UI-thread query lease. A not-yet-ready object cannot be overwritten by
// another measurement. Disjoint invalidation applies to every pending lease.
struct GpuQuerySample {
    bool pending=false,disjoint=false;uint64_t began=0;
    bool begin(uint64_t at){if(pending)return false;pending=true;disjoint=false;began=at;return true;}
    void invalidate(){if(pending)disjoint=true;}
    bool complete(){if(!pending)return false;pending=false;const bool valid=!disjoint;disjoint=false;return valid;}
};
inline bool gpuSamplePlausible(uint64_t nanoseconds,double wallMilliseconds,unsigned counterBits=64){
    // Independent timer resolution/rounding gets 1 ms of tolerance. This is an
    // upper-bound check, not calibration or proof that an in-range driver value
    // is accurate. Long real stalls remain admissible when wall time allows them.
    if(!counterBits||!std::isfinite(wallMilliseconds)||wallMilliseconds<0)return false;
    if(counterBits<64&&static_cast<long double>(wallMilliseconds)+1.L>=std::ldexp(1.L,counterBits)/1000000.L)return false;
    return
        static_cast<long double>(nanoseconds)/1000000.L<=static_cast<long double>(wallMilliseconds)+1.L;
}
}
