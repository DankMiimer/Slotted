#pragma once
#include <SDL_events.h>
class Window;
namespace slot {
void roomFrameInit();int roomWaitMs(Window*);
void roomInputEvent(const SDL_Event&);bool roomHadInput();
void roomFrameBegin(bool event);void roomFrameReset();bool roomFrameResetAnimation();
}
