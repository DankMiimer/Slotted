// Constructor reference path for controlled diagnosis; normal UI uses snapshots (MIT).
#pragma once
#include "SlotStatusSnapshot.h"
#include "watchers/BatteryLevelWatcher.h"
#include "watchers/NetworkStateWatcher.h"
#include <cstdlib>
#include <cstring>
namespace slot_status {
inline bool legacyReads(){static const bool legacy=[](){const char*p=std::getenv("SLOT_STATUS_READS");return p&&std::strcmp(p,"legacy")==0;}();return legacy;}
inline Utils::Platform::BatteryInformation batterySeed(){
    if(legacyReads())(void)WatchersManager::GetComponent<BatteryLevelWatcher>();
    return snapshot().battery<Utils::Platform::BatteryInformation>();
}
inline Network networkSeed(){
    if(legacyReads())(void)WatchersManager::GetComponent<NetworkStateWatcher>();
    return snapshot().network();
}
}
