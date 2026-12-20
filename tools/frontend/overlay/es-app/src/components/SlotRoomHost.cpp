#include "SlotRoomHost.h"
#include "SlotShelfCard.h"
#include "SlotDisplayProfile.h"
#include "SlotFramePacer.h"
#include "SlotThemeRoot.h"
#include "SlotPresentation.h"
#include "SlotHome.h"
#include "views/SystemView.h"
#include "views/ViewController.h"
#include "SystemData.h"
#include "ThemeData.h"
#include "Window.h"
#include "renderers/Renderer.h"
#include "Log.h"
#include "PowerSaver.h"
#include "SlotRoomTiming.h"
#include "components/TextComponent.h"
#include "resources/Font.h"
#include "components/VideoVlcComponent.h"
#include "math/Transform4x4f.h"
#include "SlotStatusSnapshot.h"
#include <GLES2/gl2.h>
#include <algorithm>
#include <atomic>
#include <set>
#include <cstdio>
#include <execinfo.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <thread>
#include <ctime>
#include <chrono>
#include <functional>
#include <unistd.h>
#ifdef SLOT_ROOM_TEST_DRIVER
#include "room_driver.inc"
#endif

namespace slot {
namespace {
struct Host {
    SlotTabletop* scene=nullptr;SlotTabletopFrame frame;
    unsigned texture=0,fbo=0;bool queued=false,ui=false,picture=false,powerPaused=false;Uint32 last=0;float clock=0;
    unsigned queues=0;
} host;
int executing=0;
// SLOT_SCENE_ROOMLOG only (evidence): when room frames stop for over a second while the
// room is live, a watchdog samples the main thread's stack every ~0.5 s into
// <log>.stalls.txt, so freezes outside every measured stage can be attributed. Frames are
// module offsets; symbolise them offline with addr2line against the unstripped candidate.
struct StallSampler {
    std::atomic<Uint32> beat{0};std::atomic<bool> armed{false},sampled{false};pthread_t main{};int fd=-1;
    static void sample(int){
        void*frames[48];const int n=backtrace(frames,48);
        if(stalls().fd>=0)backtrace_symbols_fd(frames,n,stalls().fd);
        stalls().sampled=true;
    }
    static StallSampler&stalls(){static StallSampler s;return s;}
    void start(const std::string&path){
        fd=open(path.c_str(),O_WRONLY|O_CREAT|O_APPEND|O_CLOEXEC,0644);if(fd<0)return;
        void*warm[2];backtrace(warm,2); // loads the unwinder outside the signal handler
        main=pthread_self();struct sigaction action{};action.sa_handler=sample;action.sa_flags=SA_RESTART;sigemptyset(&action.sa_mask);sigaction(SIGRTMIN+3,&action,nullptr);
        std::thread([this]{
            Uint32 last=0;int samples=0,total=0;
            for(;;){
                SDL_Delay(100);const Uint32 frame=beat;const Uint32 now=SDL_GetTicks();
                if(!armed||now-frame<1000){if(now-frame<1000)samples=0;continue;}
                if(samples>=8||total>=80||now-last<500)continue;
                dprintf(fd,"== tick %u: no room frame for %u ms\n",now,now-frame);
                sampled=false;pthread_kill(main,SIGRTMIN+3);for(int i=0;i<20&&!sampled;i++)SDL_Delay(5);
                last=now;samples++;total++;
            }
        }).detach();
    }
};
struct RoomTiming {
    FILE*file=nullptr;bool opened=false;Uint64 last=0,flushed=0;unsigned pending=0;double ui=0,scene=0,output=0;
    // Time inside Window::input/update and Home::render since the previous row,
    // so stalls outside ui/scene/output can be split into stock and room work.
    double stages[SlotRoomStage::Count]={};
    float native[3]={}; // slot_tabletop_frame_timing: owner wait, CPU, own GPU finish
    ~RoomTiming(){if(file)std::fclose(file);}
    void tick(SlotTabletop*scene,int gui){
        if(!opened){opened=true;if(const char*path=getenv("SLOT_SCENE_ROOMLOG")){file=std::fopen(path,"a");if(file){std::fprintf(file,"ticks\tphase\ttv\tframe_ms\tui_ms\tscene_call_ms\toutput_ms\tgui\tinput_ms\tupdate_ms\thome_ms\tnative_wait_ms\tnative_cpu_ms\tnative_finish_ms\tswap_ms\tmonotonic_ms\n");StallSampler::stalls().start(std::string(path)+".stalls.txt");}}}
        if(!file)return;const Uint64 now=SDL_GetPerformanceCounter();StallSampler::stalls().beat=SDL_GetTicks();StallSampler::stalls().armed=true;
        if(last&&scene){unsigned long long stats[6]={};slot_tabletop_stream_stats(scene,stats);const double monotonic=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();std::fprintf(file,"%u\t%llu\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%.6f\t%.6f\t%.6f\t%.3f\t%.3f\t%.3f\t%.6f\t%.3f\n",SDL_GetTicks(),stats[4],slot_tabletop_television(scene),1000.0*(now-last)/SDL_GetPerformanceFrequency(),ui,this->scene,output,gui,stages[SlotRoomStage::Input],stages[SlotRoomStage::Update],stages[SlotRoomStage::Home],native[0],native[1],native[2],stages[SlotRoomStage::Swap],monotonic);if(++pending%64==0||now-flushed>=SDL_GetPerformanceFrequency()/4){std::fflush(file);flushed=now;}}
        last=now;for(auto&stage:stages)stage=0;
    }
    double elapsed(Uint64 start)const{return 1000.0*(SDL_GetPerformanceCounter()-start)/SDL_GetPerformanceFrequency();}
} timing;
void prepareNote(const char*kind,int gui,unsigned before,unsigned during,double prepareMs,double paintMs){
    static FILE*file=[]()->FILE*{const char*path=getenv("SLOT_SCENE_ROOMLOG");if(!path)return nullptr;FILE*f=std::fopen((std::string(path)+".prepare.tsv").c_str(),"a");if(f)std::fprintf(f,"monotonic_ms\tkind\tgui\tprepared_queues\tpaint_queues\tprepare_ms\tpaint_ms\n");return f;}();
    if(!file)return;
    const auto now=std::chrono::steady_clock::now();
    std::fprintf(file,"%.3f\t%s\t%d\t%u\t%u\t%.6f\t%.6f\n",std::chrono::duration<double,std::milli>(now.time_since_epoch()).count(),kind,gui,before,during,prepareMs,paintMs);
    static auto flushed=now;if(kind[0]!='f'||now-flushed>=std::chrono::milliseconds(250)){std::fflush(file);flushed=now;}
}
// The room frame is opaque: copied without blending, so the picture never depends on its alpha
// (an uncomposited scene buffer's alpha need not be exactly 1 after faded carts).
void quad(unsigned texture,float width,float height,float x=0,float y=0,float top=1,float bottom=0){
    Renderer::setMatrix(Transform4x4f::Identity());Renderer::bindTexture(texture);
    Renderer::Vertex vertices[4]={{{x,y},{0,top},0xFFFFFFFF},{{x,y+height},{0,bottom},0xFFFFFFFF},
        {{x+width,y},{1,top},0xFFFFFFFF},{{x+width,y+height},{1,bottom},0xFFFFFFFF}};
    Renderer::drawTriangleStrips(vertices,4,Renderer::Blend::ONE,Renderer::Blend::ZERO);Renderer::bindTexture(0);
}
}
}
void slotRoomLifecycle(const char*event){slot::prepareNote(event,0,0,0,0,0);}
namespace slot {void roomRendererReady();}
void slotRoomRendererReady(){slot::roomRendererReady();}
SlotRoomStage::SlotRoomStage(Kind kind):kind(kind),started(slot::timing.file?SDL_GetPerformanceCounter():0){}
SlotRoomStage::~SlotRoomStage(){if(started)slot::timing.stages[kind]+=slot::timing.elapsed(started);}
static FILE*slotProbeFile(){
    static FILE*file=[]()->FILE*{
        const char*path=getenv("SLOT_SCENE_ROOMLOG");if(!path)return nullptr;
        FILE*f=std::fopen((std::string(path)+".probes.tsv").c_str(),"a");if(f)std::fprintf(f,"ticks\tlabel\tms\n");return f;
    }();
    return file;
}
SlotRoomProbe::SlotRoomProbe(const char*label):label(label),started(slotProbeFile()?SDL_GetPerformanceCounter():0){}
SlotRoomProbe::~SlotRoomProbe(){
    if(!started)return;const double ms=slot::timing.elapsed(started);
    if(ms>=10){std::fprintf(slotProbeFile(),"%u\t%s\t%.3f\n",SDL_GetTicks(),label,ms);std::fflush(slotProbeFile());}
}
static FILE*slotStartupFile(){
    static FILE*file=[]()->FILE*{const char*p=getenv("SLOT_SCENE_STREAMLOG");if(!p)return nullptr;FILE*f=std::fopen((std::string(p)+".startup.tsv").c_str(),"a");if(f)std::fprintf(f,"start_ms\tthread\tphase\ttag\twall_ms\tcpu_ms\n");return f;}();return file;
}
static double slotThreadCpu(){
#ifdef __linux__
    timespec ts;if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts)==0)return ts.tv_sec*1000.0+ts.tv_nsec/1000000.0;
#endif
    return -1;
}
SlotStartupProbe::SlotStartupProbe(const char*phase,const std::string&tag):phase(phase),tag(tag){if(slotStartupFile()){for(char&c:this->tag)if(c=='\t'||c=='\n'||c=='\r')c=' ';started=SDL_GetPerformanceCounter();cpu=slotThreadCpu();}}
SlotStartupProbe::~SlotStartupProbe(){
    if(!started)return;const auto now=SDL_GetPerformanceCounter();const double endCpu=slotThreadCpu();
    std::fprintf(slotStartupFile(),"%.3f\t%zu\t%s\t%s\t%.3f\t%.3f\n",1000.0*started/SDL_GetPerformanceFrequency(),std::hash<std::thread::id>{}(std::this_thread::get_id()),phase,tag.c_str(),1000.0*(now-started)/SDL_GetPerformanceFrequency(),cpu<0||endCpu<0?-1:endCpu-cpu);std::fflush(slotStartupFile());
}
static bool slotReturning=false,slotReturnRendered=false;
void slotReturnStep(const char*step){
    static FILE*file=[]()->FILE*{const char*p=getenv("SLOT_SCENE_STREAMLOG");if(!p)return nullptr;FILE*f=std::fopen((std::string(p)+".return.tsv").c_str(),"a");if(f)std::fprintf(f,"monotonic_ms\tstep\twall_ms\tcpu_ms\n");return f;}();
    static double last=0,lastCpu=0;if(!file||(step&&!slotReturning))return;
    const double now=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(),cpu=slotThreadCpu();
    if(!step){slotReturning=true;slotReturnRendered=false;std::fprintf(file,"%.3f\tgame-ended\t0\t0\n",now);}
    else std::fprintf(file,"%.3f\t%s\t%.3f\t%.3f\n",now,step,now-last,cpu<0||lastCpu<0?-1:cpu-lastCpu);
    std::fflush(file);last=now;lastCpu=cpu;
}
void slotReloadNote(const char*type,double ms){
    static FILE*file=[]()->FILE*{const char*p=getenv("SLOT_SCENE_STREAMLOG");if(!p)return nullptr;FILE*f=std::fopen((std::string(p)+".reload.tsv").c_str(),"a");if(f)std::fprintf(f,"monotonic_ms\ttype\tms\n");return f;}();
    if(!file||!slotReturning)return;
    std::fprintf(file,"%.3f\t%s\t%.3f\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(),type,ms);std::fflush(file);
}
namespace slot {
int roomSceneWidth(){return displayProfile(Renderer::getWindowWidth(),Renderer::slotOutputHeight(),dualDisplayRequested()).sceneWidth;}
int roomSceneHeight(){return displayProfile(Renderer::getWindowWidth(),Renderer::slotOutputHeight(),dualDisplayRequested()).sceneHeight;}
RoomStatus roomStatus(){
    const auto battery=slot_status::snapshot().battery();const auto network=slot_status::snapshot().network();
    return {battery.hasBattery?battery.level:-1,battery.isCharging,network.connected};
}
bool roomMenuQuiet(){return host.scene&&slot_tabletop_menu_quiet(host.scene)&&host.frame.phase==0&&host.frame.moving<0;}
void roomStartup(){
    roomFrameInit();
    roomStatus();
    // The first VideoVlcComponent runs libvlc_new (~0.2 s on the RG34XXSP),
    // which otherwise froze the first console opened from the home table.
    if(roomControls())VideoVlcComponent::init();
}
void roomGameEnded(){
    // The table reopens synchronously on the first room frame after a game, bounded by
    // decoding its 4K textures; start that now, while the frontend re-initialises.
    slotReturnStep(nullptr);
    if(roomControls())slot_tabletop_predecode_remembered();
    slotReturnStep("predecode-queued");
}
void roomRendererReady(){if(roomControls())slot_tabletop_return_renderer_ready();}
RoomExecution::RoomExecution():active(roomControls()){if(active)executing++;}
RoomExecution::~RoomExecution(){if(active)executing--;}
bool roomSplash(Window*,bool swap){
    if(!roomControls())return false;
    SlotStartupProbe startupProbe("room-splash",swap?"present":"draw");
    // The ordinary launch owner releases GL memory for actual game/app execution.
    if(executing||!Renderer::getSDLWindow())return true;
    if(!host.scene){host.scene=SlotPresentation::homeTable({});SlotPresentation::preloadType();}
    if(!host.scene)return true;
    auto frame=host.frame;const Uint32 now=SDL_GetTicks();
    frame.delta=host.last?std::min(.1f,(now-host.last)/1000.f):.016f;host.last=now;
#ifdef SLOT_ROOM_TEST_FIXED_STATUS
    frame.delta=1.f/60.f;  // host screenshot fixture: a deterministic animation clock
#endif
#if defined(SLOT_ROOM_TEST_FIXED_STATUS) && defined(SLOT_ROOM_TEST_DRIVER)
    host.clock=roomTestClock;
#else
    host.clock+=frame.delta;
#endif
    frame.seconds=host.clock;
    frame.selected=-1;frame.automatic=false;
    if(dualDisplayRequested()){
        // The authored overview still supplies navigation and flight coordinates.
        frame.dockCameras=true;
        frame.cameraView=0;frame.automatic=false;frame.yaw=frame.elevation=frame.inspection=frame.zoom=0;
    }
    slot_tabletop_reduced_motion(host.scene,Settings::getInstance()->getString("subset.slotted-motion")=="reduced");
    slot_tabletop_crt(host.scene,Settings::getInstance()->getString("subset.slotted-crt")!="off");
    const auto texture=slot_tabletop_frame(host.scene,frame);
    if(texture){
        const int w=Renderer::getWindowWidth(),h=Renderer::slotOutputHeight();
        const auto panels=displayProfile(w,h,dualDisplayRequested());RenderTarget output(w,h);
        if(panels.dual){
            quad(texture,panels.television.width,panels.television.height,panels.television.x,panels.television.y,1,.5f);
            quad(texture,panels.hardware.width,panels.hardware.height,panels.hardware.x,panels.hardware.y,.5f,0);
        }else quad(texture,w,h);
    }
#ifdef SLOT_ROOM_TEST_DRIVER
    roomTestBootstrap(Renderer::getWindowWidth(),Renderer::slotOutputHeight());
#endif
    if(swap)Renderer::swapBuffers();return true;
}
void roomQueue(SlotTabletop*scene,const SlotTabletopFrame&frame,bool ui,bool picture){++host.queues;host.scene=scene;host.frame=frame;host.queued=true;host.ui=ui;host.picture=picture;}
static std::string shelfTitle(Font& font,const std::string& title,int width){
    auto wrapped=font.wrapText(title,width);
    size_t start=0;
    for(int line=0;line<3;++line){
        const size_t end=wrapped.find('\n',start);
        if(end==std::string::npos)return wrapped;
        if(line<2){start=end+1;continue;}
        auto last=wrapped.substr(start,end-start);
        while(!last.empty()&&font.sizeText(last+"…").x()>width){
            size_t boundary=last.size()-1;
            while(boundary&&(static_cast<unsigned char>(last[boundary])&0xC0)==0x80)--boundary;
            last.resize(boundary);
        }
        return wrapped.substr(0,start)+last+"…";
    }
    return wrapped;
}
void ShelfCard::paint(Window* window,const std::string& category,const std::string& title,
                      const std::string& detail,const std::string& action,const std::string& hint,
                      const std::string& page,bool backAction){
    if(window->getGuiStackSize()==1)window->suppressHelpPrompts();
    const auto transform=Transform4x4f::Identity();
    auto line=[&](size_t index,const std::string& value,int x,int y,int width,int height,int size,unsigned colour){
        auto& entry=mLines[index];
        if(!entry.text){
            entry.text=std::make_unique<TextComponent>(window);
            entry.text->setFont(Font::get(size/Renderer::ScreenSettings::fontScale(),slot::assetRoot()+"fonts/OpenSans-SemiBold.ttf"));
            entry.text->setSize(width,height);
            entry.text->setPosition(x,y);
            entry.text->setColor(colour);
            if(index==1){
                entry.text->setMultiLine(TextComponent::MULTILINE);
                entry.text->setVerticalAlignment(ALIGN_TOP);
                entry.text->setLineSpacing(1.05f);
            }
            if(index==5)entry.text->setHorizontalAlignment(ALIGN_CENTER);
            if(index==6)entry.text->setHorizontalAlignment(ALIGN_RIGHT);
        }
        if(value!=entry.value){
            entry.value=value;
            entry.text->setText(index==1?shelfTitle(*entry.text->getFont(),value,width-6):value);
        }
        entry.text->render(transform);
    };
    Renderer::setMatrix(transform);
    Renderer::drawRect(0,0,640,480,0x151A20FF);
    Renderer::drawRect(32,28,576,68,0x222A32FF);
    Renderer::drawRect(32,28,6,68,0xF7BE71FF);
    Renderer::drawRect(32,332,576,2,0x485059FF);
    Renderer::drawRect(32,358,48,48,0xF7BE71FF);
    line(0,category,54,39,318,46,25,0xF7BE71FF);
    line(6,page,369,39,215,46,24,0xCFDBE2FF);
    Renderer::pushClipRect(32,118,576,160);
    line(1,title,32,118,576,160,45,0xFFF5E8FF);
    Renderer::popClipRect();
    line(2,detail,32,279,576,48,26,0xB7C5CCFF);
    line(3,action,96,358,512,48,29,0xFFF5E8FF);
    line(4,hint,32,420,576,38,22,0xB7C5CCFF);
    const char* button=backAction?BUTTON_BACK:BUTTON_OK;
    line(5,button[0]=='b'?"B":"A",32,358,48,48,29,0x181A1EFF);
}
void roomForget(SlotTabletop*scene){
    if(host.scene==scene){roomFrameReset();host.scene=nullptr;host.queued=false;}
    timing.last=0;StallSampler::stalls().armed=false;if(timing.file)std::fflush(timing.file);
    if(host.powerPaused){PowerSaver::resume();host.powerPaused=false;}
    if(host.fbo){glDeleteFramebuffers(1,&host.fbo);host.fbo=0;}
    if(host.texture){Renderer::destroyTexture(host.texture);host.texture=0;}
}
void roomMenuTheme(){
    if(!roomControls())return;
    const auto&menu=ThemeData::getMenuTheme();if(!menu)return;
    static std::shared_ptr<ThemeData::ThemeMenu>owner;static std::unique_ptr<ThemeData::ThemeMenu>base;static std::string previous;
    if(owner!=menu){owner=menu;base.reset(new ThemeData::ThemeMenu(*menu));previous.clear();}
    const std::string tv=host.scene?slot_tabletop_television(host.scene):Settings::getInstance()->getString("subset.slot-tv-model");
    if(tv==previous)return;previous=tv;*menu=*base;
    // Use the actual cabinet selected by the saved scene, which may differ
    // from the home TV preference. Existing menu logic/widgets remain intact.
    unsigned bg=0x0B1A7AFF,text=0xF2F4FFFF,dim=0x9DB0FFFF,hi=0xFFE14AFF,sel=0xFFE14AFF,selText=0x0B1A7AFF;
    if(tv=="pvm"){bg=0x050806FF;text=0xD9E4D6FF;dim=0x7E9A82FF;hi=0x45FF7AFF;sel=0x1E6B34FF;selText=0xE8FFE9FF;}
    else if(tv=="oldtv"||tv=="retro"){bg=0x000000FF;text=0xFFFFFFFF;dim=0x00FFFFFF;hi=0xFFFF00FF;sel=0x0000D0FF;selText=0xFFFF00FF;}
    menu->Background.color=menu->Background.centerColor=bg;menu->Title.color=hi;
    for(auto*element:{&menu->Text,&menu->TextSmall,&menu->Footer}){element->color=text;element->selectedColor=selText;element->selectorColor=element->selectorGradientColor=sel;element->separatorColor=dim;}
    menu->Group.color=hi;menu->Group.backgroundColor=bg;menu->Group.separatorColor=dim;
}
bool roomRenderWindow(Window*window){
    if(!roomControls()){roomFrameReset();if(host.powerPaused){PowerSaver::resume();host.powerPaused=false;}return false;}
    roomFrameInit();
    if(slotReturning&&!slotReturnRendered){slotReturnRendered=true;slotReturnStep("first-room-pass");}
    timing.tick(host.scene,int(window->getGuiStackSize()));
    const Uint64 uiStarted=SDL_GetPerformanceCounter();
    // The live room animates even on the system/home view. The ordinary idle
    // event wait adds 40 ms per frame there; pause it with paired ownership,
    // preserving the user's configured power-saving mode for other themes/apps.
    if(!host.powerPaused){PowerSaver::pause();host.powerPaused=true;}
    const int outputWidth=Renderer::getWindowWidth(),outputHeight=Renderer::slotOutputHeight();
    GLint previous=0;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&previous);
    if(!host.texture){
        host.texture=Renderer::createTexture(Renderer::Texture::RGBA,true,false,640,480,nullptr);
        glGenFramebuffers(1,&host.fbo);glBindFramebuffer(GL_FRAMEBUFFER,host.fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,host.texture,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            LOG(LogError)<<"Slotted TV framebuffer is incomplete";glBindFramebuffer(GL_FRAMEBUFFER,previous);return true;
        }
    }
    host.queued=false;host.queues=0;
    roomMenuTheme();
    // Prepare native state independently of painting the TV. Keep the same
    // logical dimensions as the following GUI pass, without binding its FBO.
    {RenderTarget target(640,480);window->prepareRoomFrame();}
    const unsigned preparedQueues=host.queues;
    const Uint64 paintStarted=SDL_GetPerformanceCounter();
    glBindFramebuffer(GL_FRAMEBUFFER,host.fbo);
    {
        RenderTarget target(640,480);Renderer::bindTexture(0);glClearColor(.025f,.03f,.04f,1);glClear(GL_COLOR_BUFFER_BIT);
        window->renderContents();
        if(host.scene&&slot_tabletop_stream_failed(host.scene)){
            const auto skin=ThemeData::getMenuTheme();
            Renderer::setMatrix(Transform4x4f::Identity());Renderer::drawRect(0,0,640,480,skin->Background.centerColor);
            auto text=[&](const std::string&value,float y){TextComponent row(window,value,skin->Text.font,skin->Text.color);row.setPosition(28,y);row.setSize(584,110);row.render(Transform4x4f::Identity());};
            text("COULD NOT OPEN LAYOUT",28);text(slot_tabletop_error(host.scene),150);text("B  RETURN   /   L2 R2  ANOTHER SYSTEM",340);host.ui=true;
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER,previous);
    prepareNote("frame",window->getGuiStackSize(),preparedQueues,host.queues-preparedQueues,1000.0*(paintStarted-uiStarted)/SDL_GetPerformanceFrequency(),timing.elapsed(paintStarted));
    timing.ui=timing.elapsed(uiStarted);
    if(!host.scene||(!host.queued&&window->getGuiStackSize()==1)){
        // Games/apps release native GL memory through the ordinary launch owner.
        // A TV-only list belongs to the original home table, including after
        // returning from a modelled collection game. Console menus keep their
        // current furniture/arrangement instead.
        const auto systems=ViewController::get()->getSystemListView()->getObjects();
        std::vector<SystemData*>consoles;std::vector<std::string>models;std::set<std::string>seen;
        for(auto*system:systems){const auto model=system->isCollection()?"":roomModel(system->getName());if(!model.empty()&&seen.insert(model).second){consoles.push_back(system);models.push_back(model);}}
        std::vector<SlotTabletopItem>items;for(size_t i=0;i<consoles.size();i++)items.push_back({consoles[i]->getName().c_str(),models[i].c_str(),""});
        host.scene=SlotPresentation::homeTable(items);host.frame=SlotTabletopFrame();host.ui=true;
    }
    if(!host.scene)return true;
    const Uint32 now=SDL_GetTicks();float dt=host.last?std::min(.1f,(now-host.last)/1000.f):.016f;host.last=now;if(roomFrameResetAnimation())dt=0;
#ifdef SLOT_ROOM_TEST_FIXED_STATUS
    dt=1.f/60.f;  // host screenshot fixture: a deterministic animation clock
#endif
#if defined(SLOT_ROOM_TEST_FIXED_STATUS) && defined(SLOT_ROOM_TEST_DRIVER)
    host.clock=roomTestClock;
#else
    host.clock+=dt;
#endif
    auto frame=host.frame;frame.seconds=host.clock;frame.delta=dt;
    if(host.picture){frame.screen=host.texture;frame.screenU=frame.screenV=1;frame.screenTopDown=false;frame.screenLeft=0;}
    if(window->getGuiStackSize()>1||!host.queued||host.ui){
        frame.screen=host.texture;frame.screenU=frame.screenV=1;frame.screenTopDown=false;frame.screenLeft=0;
        if(!dualDisplayRequested())frame.cameraView=5;
        frame.automatic=false;
        if(!dualDisplayRequested()||!host.queued)frame.selected=-1;
        frame.inspection=0;frame.yaw=frame.elevation=0;
        // Menus do not change retained media or queue a game launch.
        frame.zoom=frame.power=0;
    }
    slot_tabletop_reduced_motion(host.scene,Settings::getInstance()->getString("subset.slotted-motion")=="reduced");
    slot_tabletop_crt(host.scene,Settings::getInstance()->getString("subset.slotted-crt")!="off");
    if(dualDisplayRequested()){
        frame.cameraView=0;frame.automatic=false;frame.yaw=frame.elevation=frame.zoom=0;
    }
    frame.shelfFocus=frame.dockCameras=dualDisplayRequested();
    const Uint64 sceneStarted=SDL_GetPerformanceCounter();const auto scene=slot_tabletop_frame(host.scene,frame);timing.scene=timing.elapsed(sceneStarted);
    if(slotReturning&&scene){slotReturnStep("first-room-frame");slotReturning=false;}
    slot_tabletop_frame_timing(host.scene,timing.native);
    const Uint64 outputStarted=SDL_GetPerformanceCounter();
    if(scene){
        const auto panels=displayProfile(outputWidth,outputHeight,dualDisplayRequested());RenderTarget output(outputWidth,outputHeight);
        if(panels.dual){
            quad(scene,panels.television.width,panels.television.height,panels.television.x,panels.television.y,1,.5f);
            quad(scene,panels.hardware.width,panels.hardware.height,panels.hardware.x,panels.hardware.y,.5f,0);
        }else quad(scene,outputWidth,outputHeight);
    }
    timing.output=timing.elapsed(outputStarted);
    // Stock menu/notification closures can resume idle polling independently
    // of the room's paired pause. Keep the live frame loop active without
    // adding pause counters; roomForget still restores ordinary ownership.
    PowerSaver::lock(false);
#ifdef SLOT_ROOM_TEST_DRIVER
    roomTestFrame(window,host.scene,frame,host.fbo,outputWidth,outputHeight);
#endif
    return true;
}
}
bool slotRoomRenderWindow(Window*window){return slot::roomRenderWindow(window);}
bool slotRoomSplash(Window*window,bool swap){return slot::roomSplash(window,swap);}
