// Quiet-menu pacing only. Unknown views/animations retain the normal loop (MIT).
#include "SlotFramePacer.h"
#include "SlotRoomHost.h"
#include "SlotThemeRoot.h"
#include "SlotFrameActivity.h"
#include "SlotFrameWake.h"
#include "Window.h"
#include <SDL.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <chrono>
namespace {
slot_frame::Policy policy;slot_frame::WakePulse pulse;
std::atomic<unsigned> wakeType{0};std::atomic<bool> enabled{false};
uint32_t rendered=0;uint64_t lastInput=0;int waited=0;bool input=false,resetAnimation=false;
FILE*idleLog=nullptr;bool initialized=false;int previousWait=-1;const char*previousReason=nullptr;
uint64_t nowMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
void note(const char*event,int wait,const char*reason){if(idleLog){std::fprintf(idleLog,"%llu\t%s\t%d\t%s\t%u\n",(unsigned long long)nowMs(),event,wait,reason,pulse.revision());std::fflush(idleLog);}}
}
void slotFrameWake(){
    if(!enabled.load(std::memory_order_acquire))return;
    pulse.notify([]{const unsigned type=wakeType.load(std::memory_order_acquire);if(!type)return false;SDL_Event event{};event.type=type;return SDL_PushEvent(&event)==1;});
}
void slotFramePostedWork(){if(waited>0)resetAnimation=true;}
int slotFrameGuiDelta(int elapsed){return resetAnimation?0:elapsed;}
namespace slot {
void roomFrameInit(){
    if(initialized||!roomControls())return;initialized=true;
    const char*mode=getenv("SLOT_FRAME_IDLE");if(mode&&std::strcmp(mode,"off")==0)return;
    const unsigned type=SDL_RegisterEvents(1);if(type==unsigned(-1))return;
    wakeType.store(type,std::memory_order_release);enabled.store(true,std::memory_order_release);
    if(!idleLog)if(const char*path=getenv("SLOT_SCENE_ROOMLOG")){idleLog=std::fopen((std::string(path)+".idle.tsv").c_str(),"a");if(idleLog)std::fprintf(idleLog,"monotonic_ms\tevent\twait_ms\treason\trevision\n");}
}
int roomWaitMs(Window*window){
    input=false;waited=0;if(!enabled.load(std::memory_order_acquire)||!roomControls())return 0;
    const uint64_t now=nowMs();auto activity=window->slotFrameActivity();
    if(now-lastInput<250)activity=slot_frame::Activity::busy("input-grace");
    if(!activity.active&&!roomMenuQuiet())activity=slot_frame::Activity::busy("scene-motion-or-worker");
    const auto revision=pulse.acknowledge();if(revision!=rendered)activity=slot_frame::Activity::busy("revision");
    waited=int(policy.wait(now,activity));
    if((waited>0)!=(previousWait>0)||activity.reason!=previousReason){note("policy",waited,activity.reason);previousWait=waited;previousReason=activity.reason;}
#ifdef SLOT_ROOM_TEST_DRIVER
    waited=0; // Fixed-clock native scripts verify pixels; device trials verify waits.
#endif
    return waited;
}
void roomInputEvent(const SDL_Event&event){
    switch(event.type){
    case SDL_KEYDOWN:case SDL_KEYUP:case SDL_TEXTINPUT:case SDL_MOUSEMOTION:case SDL_MOUSEBUTTONDOWN:case SDL_MOUSEBUTTONUP:case SDL_MOUSEWHEEL:
    case SDL_JOYAXISMOTION:case SDL_JOYHATMOTION:case SDL_JOYBUTTONDOWN:case SDL_JOYBUTTONUP:
    case SDL_CONTROLLERAXISMOTION:case SDL_CONTROLLERBUTTONDOWN:case SDL_CONTROLLERBUTTONUP:case SDL_FINGERDOWN:case SDL_FINGERUP:case SDL_FINGERMOTION:
        input=true;lastInput=nowMs();if(waited>0)note("input-wake",waited,"input");break;
    default:break;
    }
}
bool roomHadInput(){return input;}
void roomFrameBegin(bool event){resetAnimation=waited>0&&event;rendered=pulse.acknowledge();policy.frameBegin(nowMs());}
void roomFrameReset(){enabled.store(false,std::memory_order_release);wakeType.store(0,std::memory_order_release);policy={};rendered=pulse.acknowledge();waited=0;resetAnimation=false;initialized=false;}
bool roomFrameResetAnimation(){return resetAnimation;}
}
