// Byte allowance for optional scene residency on devices with unified memory (MIT).
#pragma once
#include <cstddef>
#include <algorithm>
namespace slot_scene {
// Soft cache allowance; MemAvailable's 256 MiB reserve always applies. Resources
// still in use may exceed it. Keep at most half physical RAM and 1 GiB, without
// changing resolution or geometry. Unknown RAM keeps the old 768 MiB allowance.
inline size_t sceneGpuBudget(unsigned long long totalKB){
    constexpr size_t mib=1024u*1024;
    if(!totalKB)return 768u*mib;
    return size_t(std::max(64ull*1024,std::min(1024ull*1024,totalKB/2)))*1024;
}
// Byte allowance for decoded outputs (including a claimed image during upload).
// SDL_image's internal temporary allocations are outside this output allowance.
inline size_t sceneDecodeBudget(unsigned long long totalKB){
    const size_t mib=1024u*1024;
    return (totalKB>=1536u*1024?256u:totalKB&&totalKB<768u*1024?32u:64u)*mib;
}
// Diagnostic ceilings can exercise constrained profiles on a larger host, but
// cannot increase the allowance selected from the device's physical RAM.
inline size_t sceneDecodeCeiling(size_t allowance,unsigned ceilingMB){
    if(ceilingMB!=32&&ceilingMB!=64&&ceilingMB!=256)return allowance;
    return std::min(allowance,size_t(ceilingMB)*1024u*1024);
}
// If the first foreground image requires synchronous fallback, DecodeBatch::take
// cancels speculation. Do not decode later return assets only to discard them.
inline bool sceneReturnCanSpeculate(size_t firstImage,size_t allowance){
    return firstImage&&firstImage<=allowance;
}
inline unsigned sceneDecodeWorkers(unsigned cores){return cores>1?std::min(3u,cores-1):1u;}
// Optional whole-library prewarming on larger devices. Existing single-screen
// installs retain three cores unless their device profile explicitly opts in.
inline unsigned sceneCoreLimit(unsigned long long totalKB,unsigned requested){
    const unsigned maximum=totalKB>=2560ull*1024?16:totalKB>=1536ull*1024?8:3;
    return requested?std::max(3u,std::min(maximum,requested)):3u;
}
// Recently viewed label textures only; part of the scene GPU estimate above.
// This optional residency ends at game handoff, including on high-RAM devices.
inline size_t sceneLabelBudget(unsigned long long totalKB){
    const size_t mib=1024u*1024;
    return (totalKB>=1536u*1024?16u:totalKB>=768u*1024?8u:totalKB?2u:4u)*mib;
}
}
