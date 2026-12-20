#include "SlotDisplayProfile.h"
#include <cassert>
#include <cstdio>
int main(){
    auto p=slot::displayProfile(1280,480,true);
    assert(p.dual&&p.sceneWidth==640&&p.sceneHeight==960);
    assert(p.television.x==0&&p.television.y==0&&p.television.width==640&&p.television.height==480);
    assert(p.hardware.x==640&&p.hardware.y==0&&p.hardware.width==640&&p.hardware.height==480);
    auto single=slot::displayProfile(720,480,false);
    assert(!single.dual&&single.sceneWidth==720&&single.sceneHeight==480);
    assert(single.television.width==720&&single.hardware.x==0);
    assert(!slot::displayProfile(1279,480,true).dual);
    std::puts("Display profile: the two 640x480 camera views share a 640x960 render target.");
}
