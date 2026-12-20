#include "SlotResourceBudget.h"
#include <cassert>
#include <iostream>
int main(){
    const size_t mib=1024u*1024;
    assert(slot_scene::sceneGpuBudget(0)==768u*mib); // missing /proc fallback
    assert(slot_scene::sceneGpuBudget(2027140)==size_t(1013570)*1024); // reference handheld
    assert(slot_scene::sceneGpuBudget(1024u*1024)==512u*mib);
    assert(slot_scene::sceneGpuBudget(512u*1024)==256u*mib);
    assert(slot_scene::sceneGpuBudget(8ull*1024*1024)==1024u*mib);
    assert(slot_scene::sceneDecodeBudget(2027140)==256u*mib);
    assert(slot_scene::sceneDecodeBudget(1024u*1024)==64u*mib);
    assert(slot_scene::sceneDecodeBudget(512u*1024)==32u*mib);
    assert(slot_scene::sceneDecodeBudget(0)==64u*mib);
    for(auto ram:{0ull,512ull*1024,1024ull*1024,2027140ull,8ull*1024*1024}){
        const auto allowance=slot_scene::sceneDecodeBudget(ram);
        for(unsigned ceiling:{32u,64u,256u}){
            const auto limited=slot_scene::sceneDecodeCeiling(allowance,ceiling);
            assert(limited<=allowance&&limited<=size_t(ceiling)*mib);
            assert(limited==std::min(allowance,size_t(ceiling)*mib));
        }
        for(unsigned invalid:{0u,1u,128u,1024u})assert(slot_scene::sceneDecodeCeiling(allowance,invalid)==allowance);
    }
    assert(!slot_scene::sceneReturnCanSpeculate(0,256u*mib)); // unknown header
    assert(!slot_scene::sceneReturnCanSpeculate(64u*mib,32u*mib)); // 4096 RGBA forecast
    assert(slot_scene::sceneReturnCanSpeculate(64u*mib,64u*mib)); // exact fit is admitted
    assert(slot_scene::sceneReturnCanSpeculate(64u*mib,256u*mib));
    assert(!slot_scene::sceneReturnCanSpeculate(size_t(-1),256u*mib));
    assert(slot_scene::sceneLabelBudget(2027140)==16u*mib);
    assert(slot_scene::sceneLabelBudget(1024u*1024)==8u*mib);
    assert(slot_scene::sceneLabelBudget(512u*1024)==2u*mib);
    assert(slot_scene::sceneLabelBudget(0)==4u*mib);
    assert(slot_scene::sceneDecodeWorkers(0)==1&&slot_scene::sceneDecodeWorkers(1)==1);
    assert(slot_scene::sceneDecodeWorkers(2)==1&&slot_scene::sceneDecodeWorkers(4)==3&&slot_scene::sceneDecodeWorkers(8)==3);
    assert(slot_scene::sceneCoreLimit(3ull*1024*1024,0)==3); // existing installs keep their limit
    assert(slot_scene::sceneCoreLimit(3ull*1024*1024,13)==13);
    assert(slot_scene::sceneCoreLimit(2ull*1024*1024,13)==8);
    assert(slot_scene::sceneCoreLimit(512ull*1024,13)==3);
    assert(slot_scene::sceneCoreLimit(3ull*1024*1024,999)==16);
    size_t previous=0;
    for(unsigned long long kb=128u*1024;kb<=8ull*1024*1024;kb+=1024){
        const auto budget=slot_scene::sceneGpuBudget(kb);
        assert(budget>=previous&&budget<=kb*1024/2&&budget<=1024u*mib);previous=budget;
    }
    std::cout<<"Resource budget: reference, constrained RAM, cap, monotonic bounds pass\n";
}
