#include "SlotFrameActivity.h"
#include <cassert>
#include <thread>
#include <vector>
#include <atomic>
#include <iostream>
int main(){
    using namespace slot_frame;
    Activity a=Activity::quiet();a.merge(Activity::quiet(30));assert(!a.active&&a.deadlineMs==30);
    a.merge(Activity::busy("video"));a.merge(Activity::quiet());assert(a.active&&a.deadlineMs==0);
    Policy p;assert(p.wait(100,Activity::quiet())==0);p.frameBegin(100);
    assert(p.wait(116,Activity::quiet())==84); // swap/work already consume the interval
    assert(p.wait(116,Activity::quiet(30))==14);assert(p.wait(200,Activity::quiet())==0);
    assert(p.wait(210,Activity::quiet())==0);p.frameBegin(210);assert(p.wait(226,Activity::quiet())==84); // no catch-up burst
    assert(p.wait(211,Activity::busy())==0&&p.wait(99,Activity::quiet())==0);
    assert(p.wait(211,Activity::quiet(10000))==99); // bounded fallback even for a bad owner
    WakePulse wake;unsigned pushes=0;
    wake.notify([&]{++pushes;return true;});wake.notify([&]{++pushes;return true;});assert(pushes==1&&wake.revision()==2);
    assert(wake.acknowledge()==2);wake.notify([&]{++pushes;return false;});assert(pushes==2&&wake.revision()==3);
    wake.notify([&]{++pushes;return true;});assert(pushes==3&&wake.revision()==4);
    const auto seen=wake.acknowledge();wake.notify([&]{++pushes;return true;});assert(wake.revision()!=seen); // racing publication invalidates wait
    WakePulse concurrent;std::atomic<unsigned> queued{0};std::vector<std::thread> workers;
    for(int n=0;n<4;n++)workers.emplace_back([&]{for(int k=0;k<10000;k++)concurrent.notify([&]{++queued;return true;});});
    for(auto&worker:workers)worker.join();
    assert(queued==1&&concurrent.acknowledge()==40000);
    concurrent.notify([&]{++queued;return true;});assert(queued==2);
    std::cout<<"Frame activity: conservative merge, deadlines, swap-aware cadence, wake races/failure/coalescing and concurrent publication pass\n";
}
