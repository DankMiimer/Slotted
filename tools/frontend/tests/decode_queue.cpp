#include "SlotDecodeQueue.h"
#include <atomic>
#include <cassert>
#include <chrono>
#include <future>
#include <iostream>
using namespace std::chrono;
struct Image {size_t bytes;std::string key;static std::atomic<int> live;Image(size_t b,std::string k):bytes(b),key(std::move(k)){++live;}~Image(){--live;}};
std::atomic<int> Image::live{0};
using Queue=slot_scene::DecodeQueue<Image>;
size_t weight(const Image*p){return p->bytes;}
template<class F>void eventually(F f){const auto end=steady_clock::now()+seconds(3);while(!f()){assert(steady_clock::now()<end);std::this_thread::yield();}}
int main(){
    {
        Queue q(12,2,[](const std::string&k){return std::make_shared<Image>(4,k);},weight);
        for(int i=0;i<6;i++)assert(q.add(std::to_string(i),4));
        eventually([&]{return q.stats().decoded==3;}); // optional ready images fill the budget
        auto requested=std::async(std::launch::async,[&]{return q.take("5");});
        assert(requested.wait_for(seconds(3))==std::future_status::ready);
        auto value=requested.get();assert(value->key=="5");value.reset();
        for(int i=4;i>=0;i--){auto p=q.take(std::to_string(i));assert(p->key==std::to_string(i));}
        assert(q.stats().peak<=12&&q.stats().evicted>0);q.cancel();assert(q.stats().used==0);
    }
    assert(Image::live==0);
    {
        std::atomic<int> calls{0};Queue q(8,2,[&](const std::string&k){++calls;return std::make_shared<Image>(8,k);},weight);
        assert(!q.add("unknown",0)&&!q.add("oversize",9));
        q.add("a",8);auto held=q.take("a");q.add("b",8);
        std::this_thread::sleep_for(milliseconds(20));assert(calls==1&&q.stats().used==8);
        held.reset();auto next=q.take("b");assert(next->key=="b"&&calls==2);
        q.cancel();assert(q.stats().used==8);next.reset();assert(q.stats().used==0);
    }
    {
        std::shared_ptr<Image> held;
        {Queue q(8,1,[](const std::string&k){return std::make_shared<Image>(8,k);},weight);q.add("lifetime",8);held=q.take("lifetime");}
        assert(Image::live==1);held.reset();assert(Image::live==0); // consumer can outlive its queue
    }
    {
        Queue q(8,2,[](const std::string&k){if(k=="bad")throw std::runtime_error("bad file");return std::make_shared<Image>(k=="wrong"?8:4,k);},weight);
        q.add("bad",4);try{q.take("bad");assert(false);}catch(const std::runtime_error&){}
        q.add("wrong",4);try{q.take("wrong");assert(false);}catch(const std::runtime_error&){}
        q.add("good",4);q.add("good",4);{auto p=q.take("good");assert(p->key=="good");}
        q.cancel();assert(q.stats().used==0&&q.stats().decoded==3);
    }
    {
        std::promise<void> started,finish;auto gate=finish.get_future().share();
        Queue q(8,1,[&](const std::string&k){started.set_value();gate.wait();return std::make_shared<Image>(8,k);},weight);
        q.add("running",8);started.get_future().wait();
        auto stop=std::async(std::launch::async,[&]{q.cancel();});
        finish.set_value();assert(stop.wait_for(seconds(3))==std::future_status::ready);stop.get();assert(q.stats().used==0);
        assert(!q.add("later",1)&&!q.take("running"));
    }
    for(int round=0;round<12;round++){
        Queue q(12,3,[](const std::string&k){return std::make_shared<Image>(1+std::stoi(k)%6,k);},weight);
        for(int i=0;i<80;i++)q.add(std::to_string(i),1+i%6);
        for(int i=79;i>=0;i--){auto p=q.take(std::to_string(i));assert(p->key==std::to_string(i)&&q.stats().used<=12);}
        q.cancel();assert(q.stats().used==0&&q.stats().peak<=12);
    }
    for(int round=0;round<40;round++){
        Queue q(4,1,[](const std::string&k){return std::make_shared<Image>(4,k);},weight);
        q.add("race",4);eventually([&]{return q.stats().decoded==1;});
        auto take=std::async(std::launch::async,[&]{return q.take("race");});q.cancel();
        assert(take.wait_for(seconds(3))==std::future_status::ready);auto p=take.get();p.reset();assert(q.stats().used==0);
    }
    assert(Image::live==0);
    {
        // takeReady: completion order, no foreground demand, failures, unknown keys, cancel.
        Queue q(16,2,[](const std::string&k){if(k=="slow")std::this_thread::sleep_for(milliseconds(150));if(k=="bad")throw std::runtime_error("bad");return std::make_shared<Image>(4,k);},weight);
        for(const char*k:{"slow","fast","bad"})assert(q.add(k,4));
        std::vector<std::string> keys{"slow","fast","bad","absent"};std::string key;
        auto first=q.takeReady(keys,key);assert(first&&key=="fast");first.reset();
        auto second=q.takeReady(keys,key);assert(!second&&key=="bad");
        auto third=q.takeReady(keys,key);assert(third&&key=="slow");third.reset();
        assert(keys.size()==1&&!q.takeReady(keys,key)&&keys.size()==1);
        assert(q.add("late",4));keys={"late"};auto waiter=std::async(std::launch::async,[&]{std::string k;return q.takeReady(keys,k);});
        auto late=waiter.get();assert(late&&late->key=="late");late.reset();
        assert(q.add("left",4));q.cancel();keys={"left"};assert(!q.takeReady(keys,key)&&keys.size()==1);
        assert(q.stats().used==0);
    }
    assert(Image::live==0);
    std::cout<<"Decode queue: bounds, foreground priority, claimed leases, cancellation, failure, dedup, takeReady and stress pass\n";
}
