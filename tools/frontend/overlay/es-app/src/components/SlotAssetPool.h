// Immutable assets are retained by scenes, never by this lookup table (MIT).
#pragma once
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

namespace slot_scene {
template<class T> class AssetPool {
    std::mutex mutex;
    std::map<std::string,std::weak_ptr<const T>> entries;
public:
    std::atomic<unsigned long long> hits{0},builds{0};
    std::shared_ptr<const T> find(const std::string&key){
        std::lock_guard<std::mutex> lock(mutex);
        auto i=entries.find(key);if(i==entries.end())return {};
        auto asset=i->second.lock();if(asset)++hits;else entries.erase(i);return asset;
    }
    // No lock is held during I/O, decode, GL upload or upload-ticket waits.
    // Concurrent first builders may finish independently; both adopt the first
    // published record. Waiting for the worker on the render thread can deadlock.
    std::shared_ptr<const T> publish(const std::string&key,T value){
        auto made=std::make_shared<const T>(std::move(value));++builds;
        std::lock_guard<std::mutex> lock(mutex);
        auto&entry=entries[key];if(auto existing=entry.lock())return existing;
        entry=made;return made;
    }
    void prune(){
        std::lock_guard<std::mutex> lock(mutex);
        for(auto i=entries.begin();i!=entries.end();)if(i->second.expired())i=entries.erase(i);else ++i;
    }
};
}
