#include "SlotLabelCache.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
using namespace slot_scene;
int main(int argc,char**argv){
    assert(argc==2);LabelCache<int> cache(10,2);auto a=std::make_shared<int>(1),b=std::make_shared<int>(2),c=std::make_shared<int>(3);
    std::weak_ptr<int> weak=a;cache.remember("a","a1",a,4);a.reset();cache.remember("b","b1",b,4);
    assert(!weak.expired()&&cache.find("a1"));cache.remember("c","c1",c,4);assert(!cache.find("b1")&&cache.stats().bytes==8);
    cache.remember("a","a2",std::make_shared<int>(4),4);assert(!cache.find("a1")&&weak.expired()&&*cache.find("a2")==4);
    cache.remember("huge","huge",c,11);assert(!cache.find("huge")&&cache.stats().bytes<=10);
    cache.remember("zero","zero",c,0);assert(!cache.find("zero"));
    auto pinned=cache.find("c1");cache.clear();assert(pinned&&*pinned==3&&cache.stats().bytes==0&&cache.stats().count==0);
    LabelCache<int> disabled(0);disabled.remember("a","a",b,1);assert(!disabled.find("a"));
    std::vector<std::thread> workers;for(int t=0;t<4;t++)workers.emplace_back([&,t]{for(int n=0;n<4000;n++){auto key=std::to_string(t)+":"+std::to_string(n%7);cache.remember(key,key,b,3);cache.find(key);if(n%19==0)cache.clear();auto s=cache.stats();assert(s.bytes<=s.limit&&s.count<=2);}});for(auto&t:workers)t.join();cache.clear();
    const std::string path=argv[1],replacement=path+".replacement";
    assert(labelFileRevision(path).empty());auto write=[](const std::string&p,const char*data){std::ofstream f(p,std::ios::binary);f<<data;};
    write(path,"first");const auto original=labelFileRevision(path);assert(!original.empty()&&original==labelFileRevision(path));
    struct stat info;assert(stat(path.c_str(),&info)==0);write(replacement,"other");
    timespec times[2]={info.st_atim,info.st_mtim};assert(utimensat(AT_FDCWD,replacement.c_str(),times,0)==0);
    assert(std::rename(replacement.c_str(),path.c_str())==0);assert(labelFileRevision(path)!=original); // same size/mtime, different inode/ctime
    const auto replaced=labelFileRevision(path);times[1].tv_sec+=1;assert(utimensat(AT_FDCWD,path.c_str(),times,0)==0);assert(labelFileRevision(path)!=replaced);
    assert(std::remove(path.c_str())==0&&labelFileRevision(path).empty());
    std::cout<<"Labels: bounded LRU, revisions, replacement, external pins, release, disabled mode and concurrency pass\n";
}
