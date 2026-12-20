// Host-only checks of the real widget classes, after SDL/Renderer initialisation.
#include "SlotStatusSnapshot.h"
#include "components/BatteryIconComponent.h"
#include "components/BatteryTextComponent.h"
#include "components/NetworkIconComponent.h"
#include "components/ControllerActivityComponent.h"
#include <stdexcept>
static void roomTestStatusWidgets(Window*window,const std::string&out){
    if(!getenv("SLOT_ROOM_TEST_STATUS"))return;
    static bool tested=false;if(tested)return;tested=true;
    unsigned checks=0;
    auto require=[&](bool good,const char*why){if(!good)throw std::runtime_error(std::string("Status widget check: ")+why);checks++;};
    auto ends=[](const std::string&path,const std::string&suffix){return path.size()>=suffix.size()&&path.compare(path.size()-suffix.size(),suffix.size(),suffix)==0;};
    auto&state=slot_status::snapshot();const auto savedBattery=state.battery();const auto savedNetwork=state.network();
    const auto savedMode=Settings::getInstance()->getString("ShowBattery");const auto savedIndicator=Settings::ShowNetworkIndicator();
    Settings::getInstance()->setString("ShowBattery","text");Settings::getInstance()->setBool("ShowNetworkIndicator",true);
    state.publishBattery(slot_status::Battery{true,17,false});state.publishNetwork(false,false);
    struct Controller:ControllerActivityComponent {
        explicit Controller(Window*w):ControllerActivityComponent(w){mView=BATTERY|NETWORK|PLANEMODE;mBatteryInfoChanged=true;}
        bool connected()const{return mNetworkConnected;}bool plane()const{return mPlanemodeEnabled;}
        int level()const{return mBatteryInfo.level;}bool charging()const{return mBatteryInfo.isCharging;}
    };
    {
        BatteryIconComponent icon(window);BatteryTextComponent text(window);NetworkIconComponent network(window);Controller controller(window);
        const auto file=out+"/status-widget-theme.xml";
        {std::ofstream xml(file);xml<<"<theme><formatVersion>7</formatVersion><view name=\"system\"><networkIcon name=\"probe\" extra=\"true\"><path>:/battery/75.svg</path><planemodeIcon>:/battery/incharge.svg</planemodeIcon></networkIcon></view></theme>";}
        auto theme=std::make_shared<ThemeData>();theme->loadFile("snes",{},file);network.applyTheme(theme,"system","probe",ThemeFlags::ALL);
        auto update=[&]{icon.update(16);text.update(16);network.update(16);controller.update(16);};update();
        require(icon.isVisible()&&ends(icon.getImagePath(),"/25.svg"),"17 percent icon");require(text.isVisible()&&text.getText()=="17%","17 percent text");require(controller.hasBattery()&&controller.level()==17,"controller battery");require(!network.isVisible()&&!controller.connected()&&!controller.plane(),"offline state");
        state.publishBattery(slot_status::Battery{true,17,true});state.publishNetwork(true,false);update();
        require(ends(icon.getImagePath(),"/incharge.svg")&&controller.charging(),"charging transition");require(network.isVisible()&&ends(network.getImagePath(),"/75.svg")&&controller.connected(),"connected transition");
        state.publishBattery(slot_status::Battery{true,83,false});state.publishNetwork(false,true);update();
        require(ends(icon.getImagePath(),"/full.svg")&&text.getText()=="83%"&&!controller.charging(),"83 percent transition");require(network.isVisible()&&ends(network.getImagePath(),"/incharge.svg")&&!controller.connected()&&controller.plane(),"airplane transition");
        state.publishBattery(slot_status::Battery{false,0,false});state.publishNetwork(false,false);update();require(!icon.isVisible()&&!text.isVisible()&&!controller.hasBattery()&&!network.isVisible(),"absent battery and disconnected");
        state.publishBattery(slot_status::Battery{true,-1,false});update();require(!text.isVisible(),"unknown percentage text");
        state.publishBattery(slot_status::Battery{true,51,false});Settings::getInstance()->setString("ShowBattery","");update();require(!icon.isVisible()&&!text.isVisible(),"disabled battery widgets");
        Settings::getInstance()->setString("ShowBattery","text");update();require(icon.isVisible()&&text.isVisible()&&text.getText()=="51%","setting enables current snapshot");
        state.publishNetwork(true,false);Settings::getInstance()->setBool("ShowNetworkIndicator",false);update();require(!network.isVisible(),"disabled network indicator");
        Settings::getInstance()->setBool("ShowNetworkIndicator",true);update();require(network.isVisible(),"re-enabled network indicator");
        {std::ofstream xml(file);xml<<"<theme><formatVersion>7</formatVersion><view name=\"system\"><networkIcon name=\"probe\" extra=\"true\"><path>:/battery/full.svg</path></networkIcon></view></theme>";}
        auto next=std::make_shared<ThemeData>();next->loadFile("snes",{},file);network.applyTheme(next,"system","probe",ThemeFlags::ALL);update();require(ends(network.getImagePath(),"/full.svg"),"theme refresh without sensor change");
    }
    state.publishBattery(savedBattery);state.publishNetwork(savedNetwork.connected,savedNetwork.planeMode);Settings::getInstance()->setString("ShowBattery",savedMode);Settings::getInstance()->setBool("ShowNetworkIndicator",savedIndicator);
    std::ofstream result(out+"/status-widgets.json");result<<"{\"passed\":true,\"checks\":"<<checks<<"}\n";
}
