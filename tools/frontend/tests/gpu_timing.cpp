#include "SlotGpuTiming.h"
#include <cassert>
#include <cstdint>
#include <limits>
#include <iostream>
int main(){
    using slot_scene::gpuSamplePlausible;
    slot_scene::GpuQuerySample pending[2][2];
    assert(pending[0][0].begin(10));assert(!pending[0][0].begin(20));
    assert(pending[0][0].began==10&&pending[0][0].pending);
    assert(pending[1][1].begin(15));
    for(auto&slot:pending)for(auto&sample:slot)sample.invalidate();
    assert(pending[0][0].disjoint&&pending[1][1].disjoint&&!pending[0][1].disjoint);
    assert(!pending[0][0].complete()&&!pending[1][1].complete());
    assert(pending[0][0].begin(30)&&pending[0][0].complete());
    assert(!pending[0][0].complete());
    assert(gpuSamplePlausible(0,0));
    assert(gpuSamplePlausible(1000000,0)); // timer precision tolerance
    assert(!gpuSamplePlausible(1000001,0));
    assert(gpuSamplePlausible(27960000,33.62));
    assert(!gpuSamplePlausible(359120810000ull,33.62)); // observed impossible driver value
    assert(!gpuSamplePlausible(std::numeric_limits<uint64_t>::max(),33.62));
    assert(gpuSamplePlausible(2000000000ull,2500)); // keep genuine long stalls
    assert(!gpuSamplePlausible(0,0,0)); // no useful counter advertised
    assert(gpuSamplePlausible(1000000,33,30));
    assert(!gpuSamplePlausible(1000000,1100,30)); // counter overflow cannot be ruled out
    assert(!gpuSamplePlausible(1,-1));
    assert(!gpuSamplePlausible(1,std::numeric_limits<double>::quiet_NaN()));
    assert(!gpuSamplePlausible(1,std::numeric_limits<double>::infinity()));
    for(unsigned wall=0;wall<10000;wall+=7){
        assert(gpuSamplePlausible(uint64_t(wall)*1000000,wall));
        assert(!gpuSamplePlausible(uint64_t(wall+2)*1000000,wall));
    }
    std::cout<<"GPU query sanity: wall bounds, rounding, overflow, nonfinite time and real long stalls pass\n";
}
