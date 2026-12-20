#include "SlotLabelPaths.h"
#include <cassert>
#include <cstdio>
int main(){
    auto paths=slot_scene::genericLabelPaths("/theme/_slot/","snes","snes-us");
    assert(paths.size()==6&&paths[0]=="/theme/_slot/shells/snes.png");
    assert(paths[3]=="/theme/_slot/shells/snes-us.png");
    assert(paths==slot_scene::genericLabelPaths("/theme/_slot","snes","snes-us"));
    assert(slot_scene::genericLabelPaths("/theme/_slot/","gba","").size()==3);
    assert(slot_scene::genericLabelPaths("/theme/_slot/","gba","gba").size()==3);
    std::puts("Label prewarming: capture-compatible path spelling and regional variants pass.");
}
