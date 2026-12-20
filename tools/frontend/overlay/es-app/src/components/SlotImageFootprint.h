// Conservative output-surface forecasts; decoding still belongs to SDL_image (MIT).
#pragma once
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
namespace slot_scene {
inline size_t rgbaFootprint(uint32_t width,uint32_t height){
    if(!width||!height||width>32768||height>32768)return 0;
    const uint64_t bytes=uint64_t(width)*height*4;
    return bytes<=size_t(-1)?size_t(bytes):0;
}
inline size_t imageFootprint(const std::string&path){
    std::ifstream in(path,std::ios::binary);unsigned char header[24]={};
    if(!in.read(reinterpret_cast<char*>(header),24))return 0;
    const unsigned char png[8]={137,80,78,71,13,10,26,10};
    bool isPng=true;for(unsigned n=0;n<8;n++)isPng=isPng&&header[n]==png[n];
    auto big=[](const unsigned char*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];};
    if(isPng&&big(header+8)==13&&big(header+12)==0x49484452)return rgbaFootprint(big(header+16),big(header+20));
    if(header[0]!=0xff||header[1]!=0xd8)return 0;
    in.clear();in.seekg(2);
    // Bound metadata scanning. Unrecognised/truncated headers disable speculation;
    // they never change the decoder, accepted image formats or image pixels.
    while(in&&in.tellg()<1024*1024){
        int prefix=in.get();if(prefix!=0xff)return 0;int marker;
        do{marker=in.get();}while(marker==0xff);
        if(marker<0||marker==0xda||marker==0xd9)return 0;
        if(marker==0x01||(marker>=0xd0&&marker<=0xd8))continue;
        int hi=in.get(),lo=in.get();if(hi<0||lo<0)return 0;unsigned length=(hi<<8)|lo;if(length<2)return 0;
        if((marker>=0xc0&&marker<=0xcf)&&marker!=0xc4&&marker!=0xc8&&marker!=0xcc){
            if(length<8)return 0;unsigned char frame[5];if(!in.read(reinterpret_cast<char*>(frame),5))return 0;
            return rgbaFootprint((unsigned(frame[3])<<8)|frame[4],(unsigned(frame[1])<<8)|frame[2]);
        }
        in.seekg(length-2,std::ios::cur);
    }
    return 0;
}
}
