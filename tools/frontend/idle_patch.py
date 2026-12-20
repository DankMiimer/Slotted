"""Audited quiet-main-menu activity and main-loop hooks for the exact frontend pin."""
def edits(source,pending,original,change):
    result={}
    def get(path):return result.get(path,pending.get(path)) or original(source,path)
    def replace(path,before,after):result[path]=change(get(path),before,after)
    def declare(path,name):
        text=get(path);start=text.index('class '+name+' :');end=text.index('public:',start)+len('public:')
        replace(path,text[start:end],text[start:end]+'\n    slot_frame::Activity slotFrameActivity() override;')
    path='es-core/src/GuiComponent.h'
    text='#include "SlotFrameActivity.h"\n'+get(path)
    text=change(text,'\t// AnimateTo methods','''    // Unknown component types stay active; audited owners opt into quiet frames.
    virtual slot_frame::Activity slotFrameActivity() { return slot_frame::Activity::busy(typeid(*this).name()); }
    slot_frame::Activity slotFrameChildren();
\t// AnimateTo methods''');result[path]=text
    path='es-core/src/GuiComponent.cpp'
    result[path]=get(path)+'''
slot_frame::Activity GuiComponent::slotFrameChildren() {
    if(!mAnimationMap.empty()||mStoryboardAnimator)return slot_frame::Activity::busy("gui-animation");
    auto activity=slot_frame::Activity::quiet();
    for(auto*child:mChildren)if(child)activity.merge(child->slotFrameActivity());
    return activity;
}
'''
    bodies={
      'MenuComponent':'auto a=slotFrameChildren();a.merge(mBackground.slotFrameActivity());a.merge(mGrid.slotFrameActivity());return a;',
      'ComponentGrid':'return slotFrameChildren();',
      'ComponentList':'''if(mScrollVelocity||mIsDragging||mPressedRow>=0)return slot_frame::Activity::busy("list-input");
    auto a=slotFrameChildren();a.merge(mScrollbar.slotFrameActivity());
    for(auto&entry:mEntries)for(auto&element:entry.data.elements)a.merge(element.component->slotFrameActivity());return a;''',
      'TextComponent':'''if(mAutoScroll==VERTICAL)return slot_frame::Activity::busy("vertical-text");
    if(mAutoScroll==HORIZONTAL&&mSize.x()>0&&mFont){
        const auto text=mUppercase?Utils::String::toUpper(mText):mText;
        if(mFont->sizeText(text).x()>mSize.x()-mPadding.x()-mPadding.z())return slot_frame::Activity::busy("marquee");
    }return slotFrameChildren();''',
      'ImageComponent':'''if(mPlaylist||mLoadingTexture||mFading||!mCustomShader.path.empty()||(mTexture&&!mTexture->isLoaded()))return slot_frame::Activity::busy("image-pending");return slotFrameChildren();''',
      'NinePatchComponent':'''if(mAnimateTiming>0||!mCustomShader.path.empty()||(mTexture&&!mTexture->isLoaded()))return slot_frame::Activity::busy("panel-animation");return slotFrameChildren();''',
      'ScrollbarComponent':'''if(mEnabled&&(mFadeOutTime>0||mVisibleTime>0))return slot_frame::Activity::busy("scrollbar");return slotFrameChildren();''',
      'ButtonComponent':'auto a=slotFrameChildren();a.merge(mBox.slotFrameActivity());return a;',
      'HelpComponent':'auto a=slotFrameChildren();if(mGrid)a.merge(mGrid->slotFrameActivity());return a;',
      'VolumeInfoComponent':'''if(mDisplayTime>=0)return slot_frame::Activity::busy("volume");return slotFrameChildren();''',
      'ControllerActivityComponent':'''for(const auto&pad:mPads)if(pad.timeOut)return slot_frame::Activity::busy("controller-flash");return slotFrameChildren();''',
      'BatteryIndicatorComponent':'return slotFrameChildren();',
      'BatteryTextComponent':'''if(getAutoScroll()==VERTICAL)return slot_frame::Activity::busy("battery-scroll");
    if(getAutoScroll()==HORIZONTAL&&mSize.x()>0&&getFont()&&getFont()->sizeText(getText()).x()>mSize.x()-mPadding.x()-mPadding.z())return slot_frame::Activity::busy("battery-scroll");return slotFrameChildren();''',
      'BatteryIconComponent':'return slotImageFrameActivity();',
      'NetworkIconComponent':'return slotImageFrameActivity();',
    }
    for name,body in bodies.items():
        path='es-core/src/components/'+name+'.h';declare(path,name)
        path='es-core/src/components/'+name+'.cpp'
        if name=='ImageComponent':
            header='es-core/src/components/ImageComponent.h';result[header]=get(header).replace('protected:','protected:\n    slot_frame::Activity slotImageFrameActivity();',1)
            result[path]=get(path)+'''\nslot_frame::Activity ImageComponent::slotFrameActivity(){
    if(typeid(*this)!=typeid(ImageComponent))return slot_frame::Activity::busy(typeid(*this).name());
    return slotImageFrameActivity();
}
slot_frame::Activity ImageComponent::slotImageFrameActivity(){'''+body+'}\n'
        else:result[path]=get(path)+'\nslot_frame::Activity '+name+'::slotFrameActivity(){\n    if(typeid(*this)!=typeid('+name+'))return slot_frame::Activity::busy(typeid(*this).name());\n    '+body+'\n}\n'
        if name=='BatteryTextComponent':result[path]='#include "resources/Font.h"\n'+get(path)
    path='es-app/src/guis/GuiMenu.h';declare(path,'GuiMenu')
    path='es-app/src/guis/GuiMenu.cpp';result[path]=get(path)+'''
slot_frame::Activity GuiMenu::slotFrameActivity(){
    if(typeid(*this)!=typeid(GuiMenu)||!Renderer::ScreenSettings::fullScreenMenus())return slot_frame::Activity::busy("other-menu");
    return slotFrameChildren();
}
'''
    path='es-core/src/Window.h';replace(path,'\tvoid renderContents(); // ordinary GUI stack, optionally on the room TV','\tvoid renderContents(); // ordinary GUI stack, optionally on the room TV\n    slot_frame::Activity slotFrameActivity();')
    result[path]='#include "SlotFrameActivity.h"\n'+get(path)
    path='es-core/src/Window.cpp';result[path]='#include "SlotFrameWake.h"\n'+get(path)
    for anchor in ('\tmFunctions.push_back(pf);','\tmNotificationMessages.push_back(msg);'):
        replace(path,anchor,anchor+'\n    lock.unlock();slotFrameWake();')
    replace(path,'\tfor (auto func : functions)\n\t\tTRYCATCH','    if(!functions.empty())slotFramePostedWork();\n\tfor (auto func : functions)\n\t\tTRYCATCH')
    replace(path,'\tNotificationMessage msg = mNotificationMessages.back();','    slotFramePostedWork();\n\tNotificationMessage msg = mNotificationMessages.back();')
    replace(path,'\t\tpeekGui()->update(deltaTime);','\t\tpeekGui()->update(slotFrameGuiDelta(deltaTime));')
    replace(path,'updateNotificationPopups(deltaTime);','updateNotificationPopups(slotFrameGuiDelta(deltaTime));')
    replace(path,'updateAsyncNotifications(deltaTime);','updateAsyncNotifications(slotFrameGuiDelta(deltaTime));')
    replace(path,'\t\textra->update(deltaTime);','\t\textra->update(slotFrameGuiDelta(deltaTime));')
    result[path]=get(path)+'''
slot_frame::Activity Window::slotFrameActivity(){
    if(mGuiStack.size()!=2||mSleeping||mRenderScreenSaver||mMouseCapture||mCalibrationText||mTransitionOffset||mLastShowCursor>=0||Settings::DrawFramerate()||!InputManager::getInstance()->getGuns().empty())return slot_frame::Activity::busy("window");
    if(!mNotificationPopups.empty()||!mAsyncNotificationComponent.empty())return slot_frame::Activity::busy("notification");
    {std::unique_lock<std::mutex> lock(mNotificationMessagesLock,std::try_to_lock);
     if(!lock.owns_lock()||!mFunctions.empty()||!mNotificationMessages.empty())return slot_frame::Activity::busy("posted-work");}
    if(!ThemeData::getMenuTheme()->Background.shader.path.empty())return slot_frame::Activity::busy("menu-shader");
    auto a=peekGui()->slotFrameActivity();
    for(auto*extra:mScreenExtras)if(extra)a.merge(extra->slotFrameActivity());
    if(mHelp)a.merge(mHelp->slotFrameActivity());
    if(mClock)a.merge(mClock->slotFrameActivity());
    if(mBackgroundOverlay)a.merge(mBackgroundOverlay->slotFrameActivity());
    if(mVolumeInfo)a.merge(mVolumeInfo->slotFrameActivity());
    if(mControllerActivity&&mControllerActivity->isVisible())a.merge(mControllerActivity->slotFrameActivity());
    if(mBatteryIndicator&&mBatteryIndicator->isVisible())a.merge(mBatteryIndicator->slotFrameActivity());
    const unsigned saver=Settings::ScreenSaverTime();if(saver&&saver>mTimeSinceLastInput)a.merge(slot_frame::Activity::quiet(saver-mTimeSinceLastInput));
    return a;
}
'''
    path='es-core/src/watchers/WatchersManager.cpp'
    result[path]='#include "SlotFrameWake.h"\n#include "SlotStatusSnapshot.h"\n'+get(path)
    replace(path,'\t\t// Notification Lock','    const auto batteryBefore=slot_status::snapshot().battery();const auto networkBefore=slot_status::snapshot().network();\n\t\t// Notification Lock')
    replace(path,'\t\t}\t\t\n\t}\n}','''\t\t}
        const auto batteryAfter=slot_status::snapshot().battery();const auto networkAfter=slot_status::snapshot().network();
        if(!slot_status::sameBattery(batteryBefore,batteryAfter)||networkBefore.connected!=networkAfter.connected||networkBefore.planeMode!=networkAfter.planeMode)slotFrameWake();
\t}
}''')
    path='es-app/src/main.cpp';result[path]='#include "components/SlotFramePacer.h"\n'+get(path)
    replace(path,'\t\tbool ps_standby =','        const int roomWait=slot::roomWaitMs(&window);bool roomEvent=false;\n\t\tbool ps_standby =')
    replace(path,'if(ps_standby ? SDL_WaitEventTimeout(&event, PowerSaver::getTimeout()) : SDL_PollEvent(&event))','if(roomWait>0 ? SDL_WaitEventTimeout(&event,roomWait) : ps_standby ? SDL_WaitEventTimeout(&event, PowerSaver::getTimeout()) : SDL_PollEvent(&event))')
    replace(path,'\t\t\t\tTRYCATCH("InputManager::parseEvent",','                roomEvent=true;slot::roomInputEvent(event);\n\t\t\t\tTRYCATCH("InputManager::parseEvent",')
    anchor="\t\t\tSDL_Delay(1); // this doesn't need to be accurate, we're just giving up our CPU time until something wakes us up\n\t\t\tcontinue;\n\t\t}\n\n\t\tint curTime = SDL_GetTicks();"
    replace(path,anchor,anchor.replace('\t\tint curTime', '        if(roomWait>0&&slot::roomHadInput())lastTime=SDL_GetTicks();\n        slot::roomFrameBegin(roomEvent);\n\t\tint curTime'))
    return result
