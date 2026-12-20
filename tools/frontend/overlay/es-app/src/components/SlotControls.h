// Controls that some handhelds lack (MIT). H700 models without analog sticks (RG35XX
// Plus/SP/2024, RG28XX, RG34XX) map no r3/l3; Slotted then offers shoulder stand-ins.
#pragma once
#include "InputConfig.h"
#include "InputManager.h"
namespace slot {
// The controller that sent an event maps that control.
inline bool maps(InputConfig*config,const char*name){Input input;return config&&config->getInputByName(name,&input);}
// For help prompts: a connected controller (not the keyboard) maps it, or none is connected.
inline bool anyMaps(const char*name){
    bool joystick=false;
    for(auto*config:InputManager::getInstance()->getInputConfigs()){
        if(!config||config->getDeviceId()==DEVICE_KEYBOARD)continue;
        joystick=true;if(maps(config,name))return true;
    }
    return !joystick;
}
}
