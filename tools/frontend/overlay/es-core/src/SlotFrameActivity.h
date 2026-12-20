// Explicit, conservative frame activity and bounded event-wake policy (MIT).
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <typeinfo>
namespace slot_frame {
struct Activity {
    bool active;unsigned deadlineMs;const char*reason;
    static Activity busy(const char*why="unknown"){return {true,0,why};}
    static Activity quiet(unsigned deadline=100){return {false,std::min(100u,deadline),"quiet"};}
    void merge(Activity other){if(active)return;if(other.active){*this=other;return;}deadlineMs=std::min(deadlineMs,other.deadlineMs);}
};
struct Policy {
    uint64_t began=0;bool haveFrame=false;
    void frameBegin(uint64_t now){began=now;haveFrame=true;}
    unsigned wait(uint64_t now,Activity activity)const{
        if(activity.active||!haveFrame||now<began)return 0;
        const auto period=std::min(100u,activity.deadlineMs);
        const auto elapsed=now-began;return elapsed>=period?0:period-unsigned(elapsed);
    }
};
class WakePulse {
    std::atomic<uint32_t> generation{0},pending{0};
public:
    uint32_t revision()const{return generation.load(std::memory_order_acquire);}
    template<class Push> void notify(Push push){
        generation.fetch_add(1,std::memory_order_release);uint32_t clear=0;
        if(pending.compare_exchange_strong(clear,1,std::memory_order_acq_rel)&&!push())pending.store(0,std::memory_order_release);
    }
    uint32_t acknowledge(){pending.store(0,std::memory_order_release);return revision();}
};
}
