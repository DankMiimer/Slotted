// Physical output geometry; the default remains the existing single-panel room (MIT).
#pragma once
#include <cstdlib>
#include <cstring>
namespace slot {
struct DisplayRect { int x=0,y=0,width=0,height=0; };
struct DisplayProfile {
    DisplayRect television,hardware;
    int sceneWidth=0,sceneHeight=0;bool dual=false;
};
inline DisplayProfile displayProfile(int width,int height,bool dual){
    DisplayProfile p;
    p.television=p.hardware={0,0,width,height};
    p.sceneWidth=width;p.sceneHeight=height;
    if(dual&&width>=640&&height>=240&&width%2==0){
        p.dual=true;p.television={0,0,width/2,height};p.hardware={width/2,0,width/2,height};
        p.sceneWidth=width/2;p.sceneHeight=height*2;
    }
    return p;
}
inline bool dualDisplayRequested(){
    const char*value=std::getenv("SLOT_DISPLAY_PROFILE");
    return value&&std::strcmp(value,"dual-horizontal")==0;
}
inline int shelfPageSize(){return dualDisplayRequested()?8:12;}
}
