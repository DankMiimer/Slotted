// Optional, source-validated prepared pixels. Original PNG remains authoritative (MIT).
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#endif
namespace slot_scene { namespace pixels {
using Hash=std::array<unsigned char,32>;
// Use the frontend's already-loaded crypto implementation. No new dependency:
// firmware without these symbols simply decodes the original image.
struct Crypto {
    void*(*create)()=nullptr;void(*destroy)(void*)=nullptr;
    const void*(*sha256)()=nullptr;int(*init)(void*,const void*,void*)=nullptr;
    int(*update)(void*,const void*,size_t)=nullptr;int(*finish)(void*,unsigned char*,unsigned*)=nullptr;
    bool available()const{return create&&destroy&&sha256&&init&&update&&finish;}
};
inline const Crypto&crypto(){
    static const Crypto api=[](){Crypto c;
#if defined(__unix__) || defined(__APPLE__)
        c.create=reinterpret_cast<decltype(c.create)>(dlsym(RTLD_DEFAULT,"EVP_MD_CTX_new"));
        c.destroy=reinterpret_cast<decltype(c.destroy)>(dlsym(RTLD_DEFAULT,"EVP_MD_CTX_free"));
        c.sha256=reinterpret_cast<decltype(c.sha256)>(dlsym(RTLD_DEFAULT,"EVP_sha256"));
        c.init=reinterpret_cast<decltype(c.init)>(dlsym(RTLD_DEFAULT,"EVP_DigestInit_ex"));
        c.update=reinterpret_cast<decltype(c.update)>(dlsym(RTLD_DEFAULT,"EVP_DigestUpdate"));
        c.finish=reinterpret_cast<decltype(c.finish)>(dlsym(RTLD_DEFAULT,"EVP_DigestFinal_ex"));
#endif
        return c;}();return api;
}
struct Digest {
    const Crypto&api=crypto();void*ctx=nullptr;bool good=false;
    Digest(){if(api.available()){ctx=api.create();good=ctx&&api.init(ctx,api.sha256(),nullptr)==1;}}
    ~Digest(){if(ctx)api.destroy(ctx);}
    Digest(const Digest&)=delete;Digest&operator=(const Digest&)=delete;
    bool add(const void*data,size_t n){return good=good&&api.update(ctx,data,n)==1;}
    bool end(Hash&hash){unsigned length=0;return good&&api.finish(ctx,hash.data(),&length)==1&&length==hash.size();}
};
inline bool hash(const void*data,size_t n,Hash&out){Digest d;return d.add(data,n)&&d.end(out);}
inline bool hash(std::istream&in,Hash&out){
    Digest d;char buffer[65536];uint64_t total=0;
    while(in){in.read(buffer,sizeof buffer);const auto n=in.gcount();total+=n;if(total>128u*1024*1024||!d.add(buffer,size_t(n)))return false;}
    return in.eof()&&d.end(out);
}
inline uint32_t big(const unsigned char*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
struct Payload {std::vector<unsigned char> bytes;uint32_t width=0,height=0;unsigned channels=0;};
inline bool read(const std::string&source,const std::string&cache,Payload&out){
    if(!crypto().available())return false;
    std::ifstream encoded(cache,std::ios::binary|std::ios::ate);if(!encoded)return false;
    const auto size=encoded.tellg();if(size<98||size>128*1024*1024)return false;encoded.seekg(0);
    unsigned char header[76];if(!encoded.read(reinterpret_cast<char*>(header),sizeof header)||std::memcmp(header,"SLOTQOI1",8))return false;
    const uint32_t length=uint32_t(header[72])|uint32_t(header[73])<<8|uint32_t(header[74])<<16|uint32_t(header[75])<<24;
    if(uint64_t(length)+sizeof header!=uint64_t(size))return false;
    std::ifstream original(source,std::ios::binary);unsigned char png[26];
    if(!original.read(reinterpret_cast<char*>(png),sizeof png)||std::memcmp(png,"\211PNG\r\n\032\n",8)||big(png+8)!=13||std::memcmp(png+12,"IHDR",4)||png[24]!=8||(png[25]!=2&&png[25]!=6))return false;
    const auto w=big(png+16),h=big(png+20);if(!w||!h||w>4096||h>4096)return false;
    original.clear();original.seekg(0);Hash sourceHash,payloadHash;
    if(!hash(original,sourceHash)||std::memcmp(sourceHash.data(),header+8,32))return false;
    Payload candidate;candidate.bytes.resize(length);
    if(!encoded.read(reinterpret_cast<char*>(candidate.bytes.data()),length)||!hash(candidate.bytes.data(),length,payloadHash)||std::memcmp(payloadHash.data(),header+40,32))return false;
    const auto*p=candidate.bytes.data();const unsigned channels=png[25]==2?3:4;
    if(length<22||std::memcmp(p,"qoif",4)||big(p+4)!=w||big(p+8)!=h||p[12]!=channels||p[13]>1||std::memcmp(p+length-8,"\0\0\0\0\0\0\0\1",8))return false;
    candidate.width=w;candidate.height=h;candidate.channels=channels;out=std::move(candidate);return true;
}
}}
