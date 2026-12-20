#include "SlotImageFootprint.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <vector>
int main(int argc,char**argv){
    assert(argc==2);const std::string path=argv[1];
    auto write=[&](const std::vector<unsigned char>&bytes){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());f.close();return slot_scene::imageFootprint(path);};
    assert(write({})==0);
    std::vector<unsigned char> png={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,16,0,0,0,16,0};
    assert(write(png)==64u*1024*1024);png[16]=128;assert(write(png)==0);png[16]=0;png[23]=0;png[22]=0;assert(write(png)==0);
    for(int marker:{0xc0,0xc2}){
        std::vector<unsigned char> jpg={255,216,255,225,0,4,1,2,255,(unsigned char)marker,0,17,8,16,0,8,0,3,1,0,2,0,3,0,0};
        assert(write(jpg)==4096u*2048*4);jpg[11]=1;assert(write(jpg)==0);
    }
    assert(write(std::vector<unsigned char>(32,0))==0);assert(!slot_scene::rgbaFootprint(0,4096));
    assert(!slot_scene::rgbaFootprint(65536,65536));assert(slot_scene::rgbaFootprint(1,3)==12);
    std::remove(path.c_str());std::cout<<"Image forecast: PNG, baseline/progressive JPEG, metadata, truncation and invalid bounds pass\n";
}
