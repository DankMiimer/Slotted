"""Pinned-source status publishers and UI readers; no watcher-lifetime changes."""
def edits(source,original,change):
    result={}
    def section(text,start,end,replacement):
        assert text.count(start)==text.count(end)==1
        before=text[text.index(start):text.index(end)]
        return change(text,before,replacement)
    for name in ['BatteryIconComponent','BatteryTextComponent','NetworkIconComponent','ControllerActivityComponent']:
        path='es-core/src/components/'+name+'.h';text=original(source,path)
        text=change(text,', IWatcherNotify','')
        text=change(text,'#include "watchers/WatchersManager.h"','')
        text=change(text,'\tvoid OnWatcherChanged(IWatcher* component) override;','')
        result[path]=text
        path='es-core/src/components/'+name+'.cpp';text=original(source,path)
        text='#include "SlotStatusRead.h"\n'+text
        next_method='init' if name=='ControllerActivityComponent' else 'update'
        text=section(text,'void '+name+'::OnWatcherChanged','void '+name+'::'+next_method,'')
        text=section(text,name+'::~'+name,'void '+name+'::'+next_method,name+'::~'+name+'() {}\n\n')
        if name.startswith('Battery'):
            start=text.index(name+'::'+name);end=text.index(name+'::~'+name)
            constructor=text[start:end];at=constructor.index('\tmBatteryInfo = Utils::Platform::BatteryInformation();')
            text=change(text,constructor,constructor[:at]+'\tmBatteryInfo = slot_status::batterySeed();\n}\n\n')
            condition='Settings::getInstance()->getString("ShowBattery").empty()' if name=='BatteryIconComponent' else 'Settings::getInstance()->getString("ShowBattery") != "text"'
            poll='''    auto info = slot_status::snapshot().battery<Utils::Platform::BatteryInformation>();
    if (CONDITION) info.hasBattery = false;
    if (!slot_status::sameBattery(info,mBatteryInfo)) { mBatteryInfo=info; mDirty=true; }
'''.replace('CONDITION',condition)
            text=change(text,'\tif (!mDirty)',poll+'\n\tif (!mDirty)')
            start=text.index('\tif ('+condition+')');end=text.index('\tsetVisible(',start)
            text=change(text,text[start:end],'')
        elif name=='NetworkIconComponent':
            start=text.index(name+'::'+name);end=text.index(name+'::~'+name)
            text=change(text,text[start:end],'''NetworkIconComponent::NetworkIconComponent(Window* window) : ImageComponent(window), mConnected(false), mPlaneMode(false), mDirty(true)
{
    setVisible(false);const auto info=slot_status::networkSeed();mConnected=info.connected;mPlaneMode=info.planeMode;
}

''')
            text=change(text,'\tif (mDirty)','''    const auto info=slot_status::snapshot().network();
    if (info.connected!=mConnected || info.planeMode!=mPlaneMode) { mConnected=info.connected;mPlaneMode=info.planeMode;mDirty=true; }
    if ((Settings::ShowNetworkIndicator() && (mConnected || mPlaneMode))!=isVisible()) mDirty=true;
\tif (mDirty)''')
        else:
            text=change(text,'\tWatchersManager::getInstance()->RegisterNotify(this);','')
            start=text.index('\tmNetworkConnected = false;');end=text.index('\tupdateBatteryInfo();',start)
            text=change(text,text[start:end],'''    const auto network=slot_status::networkSeed();mNetworkConnected=network.connected;mPlanemodeEnabled=network.planeMode;
    mWatchedBatteryInfo=slot_status::batterySeed();mBatteryInfoChanged=true;

''')
            text=change(text,'\tGuiComponent::update(deltaTime);','''\tGuiComponent::update(deltaTime);
    const auto battery=slot_status::snapshot().battery<Utils::Platform::BatteryInformation>();
    if (!slot_status::sameBattery(battery,mWatchedBatteryInfo)) {mWatchedBatteryInfo=battery;mBatteryInfoChanged=true;}
    const auto network=slot_status::snapshot().network();mNetworkConnected=network.connected;mPlanemodeEnabled=network.planeMode;''')
        if name in ('BatteryIconComponent','NetworkIconComponent'):
            at=text.rfind('\n}')
            text=text[:at]+'\n    mDirty=true;'+text[at:]
        result[path]=text
    path='es-core/src/watchers/BatteryLevelWatcher.h';text=original(source,path)
    text=change(text,'#include "WatchersManager.h"','#include "WatchersManager.h"\n#include "SlotStatusSnapshot.h"')
    text=change(text,'public:\n','public:\n    BatteryLevelWatcher(){slot_status::snapshot().resetBattery();}\n')
    result[path]=text
    path='es-core/src/watchers/BatteryLevelWatcher.cpp';text=original(source,path)
    text=change(text,'\tmBatteryInfo = batteryInfo;','\tmBatteryInfo = batteryInfo;\n    slot_status::snapshot().publishBattery(batteryInfo);')
    result[path]=text
    path='es-core/src/watchers/NetworkStateWatcher.cpp';text=original(source,path)
    text=change(text,'#include "NetworkStateWatcher.h"','#include "NetworkStateWatcher.h"\n#include "SlotStatusSnapshot.h"')
    text=change(text,'\tmIsPlaneModeSupported =','    slot_status::snapshot().resetNetwork();\n\tmIsPlaneModeSupported =')
    text=change(text,'\tmIsPlaneMode = planemodeEnabled;','\tmIsPlaneMode = planemodeEnabled;\n    slot_status::snapshot().publishNetwork(networkConnected,planemodeEnabled);')
    result[path]=text
    path='es-core/src/watchers/WatchersManager.cpp';text=original(source,path)
    text=change(text,'#include "WatchersManager.h"','#include "WatchersManager.h"\n#include "SlotWatcherDiagnostics.h"\n#include <typeinfo>')
    text=change(text,'\t\t\tauto now =','            slot_status::diagnosticHold();\n\t\t\tauto now =')
    text=change(text,'\t\t\t\tif (item->component->check())','                SlotStartupProbe checkProbe("watcher-check",typeid(*item->component).name());\n\t\t\t\tif (item->component->check())')
    result[path]=text
    return result
