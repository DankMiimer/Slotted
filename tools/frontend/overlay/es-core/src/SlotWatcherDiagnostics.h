// Explicit tmpfs-only trial probe, inert unless armed by the developer tools (MIT).
#pragma once
#include "SlotRoomTiming.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
namespace slot_status {
inline void diagnosticHold(){
    static const std::string root=[](){const char*p=std::getenv("SLOT_WATCHER_TEST_DIR");return p?std::string(p):std::string();}();
    if(root.compare(0,24,"/tmp/slotted-trial-logs/")!=0||root.find("..")!=std::string::npos)return;
    const auto trigger=root+"/watcher-trigger";int ms=0;{std::ifstream in(trigger);if(!(in>>ms)||ms!=5000)return;}
    if(std::remove(trigger.c_str())!=0)return;
    SlotStartupProbe probe("watcher-hold","controlled-registry-lock");
    {std::ofstream ready(root+"/watcher-held");ready<<"5000\n";}
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    {std::ofstream done(root+"/watcher-released");done<<"done\n";}
}
}
