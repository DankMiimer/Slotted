// Asset identity/lifetime and concurrent publication regression (MIT).
#include "SlotAssetPool.h"
#include <cassert>
#include <thread>
#include <type_traits>

struct Asset {std::shared_ptr<int> buffer;int registration;};
int main(){
    slot_scene::AssetPool<Asset> pool;
    assert(!pool.find("gba|packaged|mips"));
    auto buffer=std::make_shared<int>(17);std::weak_ptr<int> lifetime=buffer;
    auto home=pool.publish("gba|packaged|mips",Asset{buffer,1});buffer.reset();
    auto room=pool.find("gba|packaged|mips");assert(room==home&&room->buffer==home->buffer);
    static_assert(std::is_const<typename decltype(room)::element_type>::value,"published records must be immutable");
    assert(!pool.find("gba|local|mips"));assert(!pool.find("gba|packaged|no-mips"));
    auto regional=pool.publish("gba|local|mips",Asset{std::make_shared<int>(23),2});
    assert(regional!=home&&regional->registration==2&&room->registration==1);
    home.reset();assert(!lifetime.expired());room.reset();assert(lifetime.expired());
    assert(!pool.find("gba|packaged|mips"));pool.prune();
    auto rebuilt=pool.publish("gba|packaged|mips",Asset{std::make_shared<int>(31),3});
    assert(*rebuilt->buffer==31&&rebuilt->registration==3);
    std::shared_ptr<const Asset> a,b;std::atomic<int> ready{0};
    auto publish=[&](std::shared_ptr<const Asset>&out,int id){++ready;while(ready<2)std::this_thread::yield();out=pool.publish("concurrent",Asset{std::make_shared<int>(id),id});};
    std::thread first(publish,std::ref(a),41),second(publish,std::ref(b),42);first.join();second.join();
    assert(a==b&&a->buffer==b->buffer);assert(pool.builds==5&&pool.hits==1);
    std::weak_ptr<int> concurrent=a->buffer;a.reset();assert(!concurrent.expired());b.reset();assert(concurrent.expired());
}
