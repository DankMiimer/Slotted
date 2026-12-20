#include "SlotPixelCache.h"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace slot_scene::pixels;
int main(int argc,char**argv){
    assert(argc>=2);
    if(std::string(argv[1])=="--no-crypto"){assert(!crypto().available());Payload p;assert(!read("missing","missing",p));std::cout<<"Missing crypto safely disables optional cache\n";return 0;}
    void*library=dlopen("libcrypto.so.3",RTLD_NOW|RTLD_GLOBAL);assert(library&&crypto().available());
    Hash empty,abc;assert(hash("",0,empty)&&hash("abc",3,abc));
    auto hex=[](const Hash&h){const char*digits="0123456789abcdef";std::string out;for(auto b:h){out+=digits[b>>4];out+=digits[b&15];}return out;};
    assert(hex(empty)=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    assert(hex(abc)=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const std::string source=std::string(argv[1])+".png",cache=std::string(argv[1])+".sqoi";
    std::vector<unsigned char> png={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,2};
    std::vector<unsigned char> qoi={113,111,105,102,0,0,0,1,0,0,0,1,3,0,254,1,2,3,0,0,0,0,0,0,0,1};
    auto save=[](const std::string&path,const std::vector<unsigned char>&v){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(v.data()),v.size());};
    auto packet=[&](){Hash a,b;assert(hash(png.data(),png.size(),a)&&hash(qoi.data(),qoi.size(),b));std::vector<unsigned char> v={'S','L','O','T','Q','O','I','1'};v.insert(v.end(),a.begin(),a.end());v.insert(v.end(),b.begin(),b.end());for(int i=0;i<4;i++)v.push_back(qoi.size()>>(8*i));v.insert(v.end(),qoi.begin(),qoi.end());return v;};
    save(source,png);auto good=packet();save(cache,good);Payload p;assert(read(source,cache,p)&&p.width==1&&p.height==1&&p.channels==3&&p.bytes==qoi);
    for(size_t at:{size_t(0),size_t(8),size_t(40),size_t(72),size_t(90)}){auto bad=good;bad[at]^=128;save(cache,bad);assert(!read(source,cache,p));}
    auto truncated=good;truncated.pop_back();save(cache,truncated);assert(!read(source,cache,p));
    save(cache,good);png.back()=6;save(source,png);assert(!read(source,cache,p)); // same size, modified source
    png.back()=2;save(source,png);qoi[8]=128;save(cache,packet());assert(!read(source,cache,p)); // checksum-valid, unsafe dimensions
    qoi[8]=0;png[24]=16;save(source,png);save(cache,packet());assert(!read(source,cache,p));
    std::remove(source.c_str());std::remove(cache.c_str());
    std::cout<<"Pixel cache: hashes, source changes, corruption, truncation, shape and bit-depth guards pass\n";
}
