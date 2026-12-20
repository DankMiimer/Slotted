#include "SlotStatusSnapshot.h"
#include <atomic>
#include <cassert>
#include <future>
#include <iostream>
#include <mutex>
#include <thread>
using namespace slot_status;
int main(){
    Snapshot state;assert(!state.battery().hasBattery&&!state.network().connected);
    for(int level:{-1,0,1,17,50,100,536870911,-536870912})for(bool charging:{false,true}){
        Battery b{true,level,charging};state.publishBattery(b);auto read=state.battery();assert(sameBattery(b,read));
    }
    for(bool connected:{false,true})for(bool plane:{false,true}){state.publishNetwork(connected,plane);auto n=state.network();assert(n.connected==connected&&n.planeMode==plane);}
    // A blocked registry/check cannot stall snapshot readers. Synchronise on a
    // held unrelated registry mutex rather than relying on thread-start timing.
    std::mutex registry;std::promise<void> entered,release;auto done=release.get_future();
    std::thread blocker([&]{std::lock_guard<std::mutex> lock(registry);entered.set_value();done.wait();});entered.get_future().wait();
    auto reading=std::async(std::launch::async,[&]{for(int i=0;i<100000;i++){state.battery();state.network();}return true;});
    assert(reading.wait_for(std::chrono::seconds(1))==std::future_status::ready&&reading.get());release.set_value();blocker.join();
    Battery a{true,17,false},b{false,83,true};state.publishBattery(a);state.publishNetwork(true,false);std::atomic<bool> stop{false};
    std::thread writer([&]{while(!stop){state.publishBattery(a);state.publishBattery(b);state.publishNetwork(true,false);state.publishNetwork(false,true);}});
    for(int i=0;i<200000;i++){const auto value=state.battery();assert(sameBattery(value,a)||sameBattery(value,b));const auto network=state.network();assert(network.connected!=network.planeMode);}
    stop=true;writer.join();state.resetBattery();state.resetNetwork();assert(!state.battery().hasBattery&&!state.network().connected&&!state.network().planeMode);
    std::cout<<"Status snapshots: signed levels, coherent fields, reset, concurrent updates and reads during a blocked registry pass\n";
}
