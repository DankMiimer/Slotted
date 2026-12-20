// CPU-only, byte-bounded speculative decoding with foreground priority (MIT).
#pragma once
#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace slot_scene {
template<class T> class DecodeQueue {
public:
    using Value=std::shared_ptr<T>;
    using Decode=std::function<Value(const std::string&)>;
    using Weight=std::function<size_t(const T*)>;
    struct Stats {size_t used=0,peak=0,limit=0;unsigned decoded=0,consumed=0,evicted=0,running=0;};
private:
    struct Budget {
        std::mutex mutex;std::condition_variable wake;bool stop=false;
        Stats stats;
        explicit Budget(size_t limit){stats.limit=limit;}
        void release(size_t size){
            {std::lock_guard<std::mutex> lock(mutex);stats.used-=size;}
            wake.notify_all();
        }
    };
    enum State {Queued,Running,Ready,Failed};
    struct Task {size_t estimate;State state=Queued;Value result;std::exception_ptr error;explicit Task(size_t n):estimate(n){}};
    std::shared_ptr<Budget> budget;
    std::map<std::string,std::shared_ptr<Task>> tasks;
    std::deque<std::string> order;std::string demand;
    Decode decode;Weight weight;std::vector<std::thread> workers;
    // All task/scheduling changes hold budget->mutex. No decoding or destruction
    // of a ready result happens under it: result deleters return their bytes.
    void run(){
        auto b=budget;
        for(;;){
            std::shared_ptr<Task> task;std::string key;
            {
                std::unique_lock<std::mutex> lock(b->mutex);
                for(;;){
                    if(b->stop)return;
                    for(const auto&name:order){
                        auto i=tasks.find(name);if(i==tasks.end()||i->second->state!=Queued)continue;
                        if(!demand.empty()&&name!=demand)continue;
                        if(i->second->estimate>b->stats.limit-b->stats.used)continue;
                        key=name;task=i->second;break;
                    }
                    if(task)break;
                    b->wake.wait(lock);
                }
                task->state=Running;b->stats.used+=task->estimate;
                b->stats.peak=std::max(b->stats.peak,b->stats.used);++b->stats.running;
            }
            Value result;std::exception_ptr error;size_t actual=0;
            try{
                result=decode(key);if(!result)throw std::runtime_error("Decoder returned no image");
                actual=weight(result.get());
                if(actual>task->estimate)throw std::runtime_error("Decoded image exceeds its forecast");
            }catch(...){result.reset();actual=0;error=std::current_exception();}
            // A claimed value keeps its reservation until its final consumer
            // releases it, including the time spent uploading it on the GL thread.
            Value held;
            if(result){auto*raw=result.get();held=Value(raw,[result=std::move(result),b,actual](T*)mutable{result.reset();b->release(actual);});}
            {
                std::lock_guard<std::mutex> lock(b->mutex);
                b->stats.used-=task->estimate-actual;--b->stats.running;++b->stats.decoded;
                task->error=error;task->state=error?Failed:Ready;
                if(!b->stop)task->result=std::move(held);
            }
            b->wake.notify_all(); // held, if canceled, is destroyed outside the lock
        }
    }
public:
    DecodeQueue(size_t limit,unsigned concurrency,Decode decoder,Weight bytes):budget(std::make_shared<Budget>(limit)),decode(std::move(decoder)),weight(std::move(bytes)){
        if(!limit||!concurrency)throw std::invalid_argument("Decode queue requires a budget and workers");
        try{for(unsigned n=0;n<concurrency;n++)workers.emplace_back([this]{run();});}
        catch(...){cancel();throw;}
    }
    DecodeQueue(const DecodeQueue&)=delete;DecodeQueue&operator=(const DecodeQueue&)=delete;
    ~DecodeQueue(){cancel();}
    bool add(const std::string&key,size_t estimate){
        std::lock_guard<std::mutex> lock(budget->mutex);
        if(budget->stop||!estimate||estimate>budget->stats.limit||tasks.size()>=256)return false;
        if(!tasks.count(key)){tasks.emplace(key,std::make_shared<Task>(estimate));order.push_back(key);}
        budget->wake.notify_all();return true;
    }
    // One foreground consumer; returned leases may be released on any thread.
    Value take(const std::string&key){
        auto b=budget;std::unique_lock<std::mutex> lock(b->mutex);
        auto i=tasks.find(key);if(i==tasks.end()||b->stop)return {};
        auto task=i->second;demand=key;
        for(;;){
            if(b->stop){lock.unlock();return {};}
            if(task->state==Ready||task->state==Failed){
                auto result=std::move(task->result);auto error=task->error;
                tasks.erase(key);order.erase(std::remove(order.begin(),order.end(),key),order.end());
                demand.clear();++b->stats.consumed;lock.unlock();b->wake.notify_all();
                if(error)std::rethrow_exception(error);return result;
            }
            // A caller may need assets in a different order than speculation.
            // Drop optional ready surfaces, then requeue them, to admit that
            // caller. Otherwise a full queue can deadlock on an unready image.
            if(task->state==Queued&&task->estimate>b->stats.limit-b->stats.used){
                std::vector<Value> release;
                for(auto&entry:tasks)if(entry.first!=key&&entry.second->state==Ready){
                    release.push_back(std::move(entry.second->result));entry.second->state=Queued;++b->stats.evicted;
                }
                if(!release.empty()){lock.unlock();release.clear();b->wake.notify_all();lock.lock();continue;}
            }
            b->wake.notify_all();b->wake.wait(lock);
        }
    }
    // Background consumer: whichever of `keys` finishes first, without foreground priority
    // (workers keep their own order). Its key leaves `keys`; a failed one yields no value.
    // Returns {} with `keys` left unchanged once canceled or when none of them is queued.
    Value takeReady(std::vector<std::string>&keys,std::string&key){
        auto b=budget;std::unique_lock<std::mutex> lock(b->mutex);
        for(;;){
            if(b->stop)return {};
            bool any=false;
            for(auto k=keys.begin();k!=keys.end();++k){
                auto i=tasks.find(*k);if(i==tasks.end())continue;any=true;
                auto task=i->second;if(task->state!=Ready&&task->state!=Failed)continue;
                key=*k;keys.erase(k);auto result=std::move(task->result);
                tasks.erase(key);order.erase(std::remove(order.begin(),order.end(),key),order.end());
                ++b->stats.consumed;lock.unlock();b->wake.notify_all();return task->error?Value():result;
            }
            if(!any)return {};
            b->wake.wait(lock);
        }
    }
    Stats stats()const{std::lock_guard<std::mutex> lock(budget->mutex);return budget->stats;}
    void cancel(){
        std::map<std::string,std::shared_ptr<Task>> release;
        {std::lock_guard<std::mutex> lock(budget->mutex);budget->stop=true;release.swap(tasks);order.clear();}
        release.clear();budget->wake.notify_all();
        for(auto&worker:workers)if(worker.joinable())worker.join();workers.clear();
    }
};
}
