// Bounded optional label residency and source revision identity (MIT).
#pragma once
#include <cstddef>
#include <list>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <sys/stat.h>
namespace slot_scene {
// Check only when requesting/loading artwork, never per rendered frame. Include
// inode/ctime so atomic replacements and preserved mtimes invalidate old labels.
inline std::string labelFileRevision(const std::string&path){
    struct stat s;if(stat(path.c_str(),&s)!=0||!S_ISREG(s.st_mode))return {};
    std::string key=std::to_string(s.st_dev)+":"+std::to_string(s.st_ino)+":"+std::to_string(s.st_size)+":"+std::to_string(s.st_mtime)+":"+std::to_string(s.st_ctime);
#if defined(__APPLE__)
    key+=":"+std::to_string(s.st_mtimespec.tv_nsec)+":"+std::to_string(s.st_ctimespec.tv_nsec);
#elif defined(__linux__)
    key+=":"+std::to_string(s.st_mtim.tv_nsec)+":"+std::to_string(s.st_ctim.tv_nsec);
#endif
    return key;
}
template<class T> class LabelCache {
    struct Entry {std::string path;std::shared_ptr<T> held;size_t bytes;typename std::list<std::string>::iterator position;};
    std::mutex mutex;std::map<std::string,Entry> entries;std::list<std::string> lru;
    const size_t limit,maxCount;size_t used=0;unsigned long long hits=0;
    void erase(typename std::map<std::string,Entry>::iterator i){used-=i->second.bytes;lru.erase(i->second.position);entries.erase(i);}
public:
    struct Stats {size_t bytes,limit,count;unsigned long long hits;};
    explicit LabelCache(size_t bytes,size_t count=64):limit(bytes),maxCount(count){}
    std::shared_ptr<T> find(const std::string&key){
        std::lock_guard<std::mutex> lock(mutex);auto i=entries.find(key);if(i==entries.end())return {};
        lru.splice(lru.end(),lru,i->second.position);++hits;return i->second.held;
    }
    void remember(const std::string&path,const std::string&key,std::shared_ptr<T> held,size_t bytes){
        std::lock_guard<std::mutex> lock(mutex);
        for(auto i=entries.begin();i!=entries.end();)if(i->second.path==path&&i->first!=key){auto old=i++;erase(old);}else ++i;
        if(!held||!bytes||bytes>limit||!maxCount)return;
        auto i=entries.find(key);if(i!=entries.end()){lru.splice(lru.end(),lru,i->second.position);return;}
        while(used>limit-bytes||entries.size()>=maxCount)erase(entries.find(lru.front()));
        lru.push_back(key);entries.emplace(key,Entry{path,std::move(held),bytes,std::prev(lru.end())});used+=bytes;
    }
    void clear(){std::lock_guard<std::mutex> lock(mutex);entries.clear();lru.clear();used=0;}
    Stats stats(){std::lock_guard<std::mutex> lock(mutex);return {used,limit,entries.size(),hits};}
};
}
