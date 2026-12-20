// Faster lossless PNG decoding for room textures (MIT). Uses Wuffs 0.3 (Apache-2.0, vendored
// unmodified in third_party/wuffs with its licence). Only 8-bit truecolour PNGs without tRNS
// are decoded here, where SDL_image's output is known byte for byte (RGB -> RGB24, RGBA ->
// RGBA32): on the RG34XXSP all 80 installed PNG textures decoded identically, ~1.5x faster.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#endif
#define WUFFS_IMPLEMENTATION
#define WUFFS_CONFIG__MODULES
#define WUFFS_CONFIG__MODULE__ADLER32
#define WUFFS_CONFIG__MODULE__AUX__BASE
#define WUFFS_CONFIG__MODULE__AUX__IMAGE
#define WUFFS_CONFIG__MODULE__BASE
#define WUFFS_CONFIG__MODULE__CRC32
#define WUFFS_CONFIG__MODULE__DEFLATE
#define WUFFS_CONFIG__MODULE__PNG
#define WUFFS_CONFIG__MODULE__ZLIB
#include "third_party/wuffs/wuffs-v0.3.c"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include "SlotPngDecode.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <utility>
#include <vector>
namespace {
// Decodes straight into an SDL surface with SDL's own pitch. Wuffs' image API offers BGR, not
// RGB, for three bytes per pixel; slotDecodePng swaps those rows in place afterwards.
struct IntoSurface:wuffs_aux::DecodeImageCallbacks {
    bool alpha=false;SDL_Surface*surface=nullptr;
    wuffs_base__pixel_format SelectPixfmt(const wuffs_base__image_config&)override{
        return wuffs_base__make_pixel_format(alpha?WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL:WUFFS_BASE__PIXEL_FORMAT__BGR);
    }
    AllocPixbufResult AllocPixbuf(const wuffs_base__image_config&config,bool)override{
        const uint32_t w=config.pixcfg.width(),h=config.pixcfg.height();
        surface=SDL_CreateRGBSurfaceWithFormat(0,int(w),int(h),alpha?32:24,alpha?SDL_PIXELFORMAT_RGBA32:SDL_PIXELFORMAT_RGB24);
        if(!surface)return AllocPixbufResult(std::string("Could not allocate the texture surface"));
        wuffs_base__pixel_buffer pixbuf;
        const wuffs_base__status status=pixbuf.set_from_table(&config.pixcfg,wuffs_base__make_table_u8((uint8_t*)surface->pixels,size_t(w)*(alpha?4:3),h,size_t(surface->pitch)));
        if(status.repr)return AllocPixbufResult(std::string(status.message()));
        return AllocPixbufResult(wuffs_aux::MemOwner(nullptr,&std::free),pixbuf);
    }
};
uint32_t bigEndian(const unsigned char*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
}
SDL_Surface* slotDecodePng(const std::string& path){
    std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return nullptr;
    const std::streamoff size=in.tellg();if(size<45||size>std::streamoff(256)*1024*1024)return nullptr;
    std::vector<unsigned char> data(size_t(size),0);in.seekg(0);if(!in.read((char*)data.data(),size))return nullptr;
    static const unsigned char magic[8]={0x89,'P','N','G',0x0d,0x0a,0x1a,0x0a};
    if(std::memcmp(data.data(),magic,8)||std::memcmp(data.data()+12,"IHDR",4))return nullptr;
    const unsigned depth=data[24],type=data[25];if(depth!=8||(type!=2&&type!=6))return nullptr;
    // Colour-keyed transparency (tRNS) stays with SDL_image, like every other PNG kind.
    for(size_t at=8;at+8<=data.size();){
        if(!std::memcmp(&data[at+4],"tRNS",4))return nullptr;if(!std::memcmp(&data[at+4],"IDAT",4))break;
        at+=12+size_t(bigEndian(&data[at]));
    }
    IntoSurface into;into.alpha=type==6;wuffs_aux::sync_io::MemoryInput input(data.data(),data.size());
    const wuffs_aux::DecodeImageResult result=wuffs_aux::DecodeImage(into,input);
    if(!result.error_message.empty()||!into.surface){if(into.surface)SDL_FreeSurface(into.surface);return nullptr;}
    if(!into.alpha)for(int y=0;y<into.surface->h;y++){
        unsigned char*row=(unsigned char*)into.surface->pixels+size_t(y)*into.surface->pitch;
        for(int x=0;x<into.surface->w;x++)std::swap(row[3*x],row[3*x+2]);
    }
    return into.surface;
}
