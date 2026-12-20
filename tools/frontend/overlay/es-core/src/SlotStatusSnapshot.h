// Published status values. UI reads never take the watcher registry lock (MIT).
#pragma once
#include <atomic>
#include <cstdint>
namespace slot_status {
struct Battery {bool hasBattery=false;int level=0;bool isCharging=false;};
struct Network {bool connected=false,planeMode=false;};
class Snapshot {
    // One 32-bit atomic per record: coherent fields without libatomic on ARM32.
    // Battery levels are signed 30-bit values (the platform supplies percentages).
    std::atomic<unsigned> batteryWord{0},networkWord{0};
public:
    static_assert(sizeof(unsigned)==4&&ATOMIC_INT_LOCK_FREE==2,"32-bit lock-free status reads required");
    template<class T=Battery> T battery()const{
        const unsigned word=batteryWord.load(std::memory_order_relaxed);T info;
        info.hasBattery=(word&0x40000000u)!=0;info.isCharging=(word&0x80000000u)!=0;
        info.level=int(word&0x3fffffffu);if(word&0x20000000u)info.level-=0x40000000;
        return info;
    }
    Network network()const{const auto word=networkWord.load(std::memory_order_relaxed);return {(word&1)!=0,(word&2)!=0};}
    template<class T> void publishBattery(const T&info){batteryWord.store((unsigned(info.level)&0x3fffffffu)|(info.hasBattery?0x40000000u:0)|(info.isCharging?0x80000000u:0),std::memory_order_relaxed);}
    void publishNetwork(bool connected,bool planeMode){networkWord.store((connected?1u:0u)|(planeMode?2u:0u),std::memory_order_relaxed);}
    void resetBattery(){batteryWord.store(0,std::memory_order_relaxed);}
    void resetNetwork(){networkWord.store(0,std::memory_order_relaxed);}
};
inline Snapshot&snapshot(){static Snapshot value;return value;}
template<class T> bool sameBattery(const T&a,const T&b){return a.hasBattery==b.hasBattery&&a.level==b.level&&a.isCharging==b.isCharging;}
}
