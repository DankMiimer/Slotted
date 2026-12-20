"""Separate room preparation and Window lifecycle from TV paint at the pinned source."""

def edits(source,pending,original,change):
    result={}
    def get(path):return result.get(path,pending.get(path)) or original(source,path)
    def replace(path,before,after):result[path]=change(get(path),before,after)
    path='es-core/src/GuiComponent.h'
    replace(path,'    slot_frame::Activity slotFrameChildren();','''    slot_frame::Activity slotFrameChildren();
    // Only explicit room owners prepare native frames. Ordinary widgets do nothing.
    virtual void prepareRoomFrame(const Transform4x4f&) {}''')
    for path,anchor in [('es-app/src/views/ViewController.h','\tvoid render(const Transform4x4f& parentTrans) override;'),('es-app/src/views/SystemView.h','\tvirtual void render(const Transform4x4f& parentTrans) override;'),('es-app/src/views/gamelist/CarouselGameListView.h','    void moveSlotCursor(int direction);')]:
        replace(path,anchor,anchor+'\n    void prepareRoomFrame(const Transform4x4f& parentTrans) override;')
    path='es-app/src/views/ViewController.cpp'
    text=get(path);start=text.index('void ViewController::render(const Transform4x4f& parentTrans)\n{');end=text.index('\n\tif(mWindow->peekGui() == this)',start)
    routing=text[start:end].replace('void ViewController::render(','void ViewController::prepareRoomFrame(').replace('->render(trans);','->prepareRoomFrame(trans);')+'\n}\n\n'
    result[path]=text[:start]+routing+text[start:]
    path='es-app/src/views/SystemView.cpp'
    replace(path,'mSlotHome.render(getObjects());','mSlotHome.paint();')
    result[path]=get(path)+'''
void SystemView::prepareRoomFrame(const Transform4x4f&){
    if(slot::roomControls()){SlotRoomStage stage(SlotRoomStage::Home);mSlotHome.prepareFrame(getObjects());}
}
'''
    path='es-app/src/views/gamelist/CarouselGameListView.cpp'
    result[path]=get(path)+'''
void CarouselGameListView::prepareRoomFrame(const Transform4x4f&parentTrans){
    if(mSlotEnabled&&mSlot.isVisible())mSlot.prepareRoomFrame(parentTrans*getTransform());
}
'''
    path='es-core/src/Window.h'
    replace(path,'\tvoid renderContents(); // ordinary GUI stack, optionally on the room TV','''\tvoid renderContents(); // ordinary GUI stack, optionally on the room TV
    void prepareRoomFrame();''')
    replace(path,'\tvoid onSleep();','''    unsigned startScreenSaverIfDue();
    void finishFrameLifecycle(unsigned screensaverTime);
\tvoid onSleep();''')
    path='es-core/src/Window.cpp'
    due='''\tunsigned int screensaverTime = (unsigned int)Settings::ScreenSaverTime();
\tif (mTimeSinceLastInput >= screensaverTime && screensaverTime != 0)
\t\tstartScreenSaver();'''
    sleep='''\tif (mTimeSinceLastInput >= screensaverTime && screensaverTime != 0)
\t{
\t\tif (mAllowSleep && (!mScreenSaver || mScreenSaver->allowSleep()))
\t\t{
\t\t\t// go to sleep
\t\t\tif (mSleeping == false) {
\t\t\t\tmSleeping = true;
\t\t\t\tonSleep();
\t\t\t}
\t\t}
\t}'''
    replace(path,due,'    const unsigned screensaverTime=startScreenSaverIfDue();')
    replace(path,sleep,'    finishFrameLifecycle(screensaverTime);')
    result[path]=get(path)+'''
void Window::prepareRoomFrame(){
    // Match the bottom-GUI visibility decision in renderContents().
    if(!mGuiStack.empty()&&mMenuBackgroundShaderTextureCache==-1)
        mGuiStack.front()->prepareRoomFrame(Transform4x4f::Identity());
}
unsigned Window::startScreenSaverIfDue(){
    const unsigned screensaverTime=Settings::ScreenSaverTime();
    if(screensaverTime&&mTimeSinceLastInput>=screensaverTime){
        if(!mRenderScreenSaver)slotRoomLifecycle("saver-due");
        startScreenSaver();
        // Existing startup stays at the same point between GUI and overlays.
    }
    return screensaverTime;
}
void Window::finishFrameLifecycle(unsigned screensaverTime){
    if(screensaverTime&&mTimeSinceLastInput>=screensaverTime&&mAllowSleep&&(!mScreenSaver||mScreenSaver->allowSleep())&&!mSleeping){
        mSleeping=true;slotRoomLifecycle("sleep");onSleep();
    }
}
'''
    replace(path,'\t\tmRenderScreenSaver = true;','\t\tmRenderScreenSaver = true;\n        slotRoomLifecycle("saver-started");')
    replace(path,'void Window::onWake()\n{','void Window::onWake()\n{\n    slotRoomLifecycle("wake");')
    return result
