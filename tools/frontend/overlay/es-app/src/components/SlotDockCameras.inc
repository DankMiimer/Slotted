// RGDS views share one draw queue, one MSAA target and one context hand-off.
// The TV uses the upper viewport and the selected hardware uses the lower one.
namespace {
struct DockBounds {
    Vec low={1e9f,1e9f,1e9f},high={-1e9f,-1e9f,-1e9f};
    bool empty() const{return low.x>high.x;}
    void include(Vec a,Vec b,const Mat& matrix){
        for(int i=0;i<8;++i){
            const auto p=transform(matrix,{i&1?b.x:a.x,i&2?b.y:a.y,i&4?b.z:a.z});
            low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
            high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
        }
    }
};

DockBounds hardwareBounds(const SlotTabletop* s,const SlotTabletopFrame& f,const Mat& root){
    DockBounds bounds;
    int group=-2;  // console in a game room
    if(s->home){
        group=-1;
        if(f.selected>=0)
            for(size_t i=0;i<s->homeItems.size();++i)
                if(homeEntry(s,i)==f.selected){group=int(i);break;}
    }else if(f.selected>=0&&size_t(f.selected)<s->items.size()&&
             (!s->hasResident||s->items[f.selected].id!=s->resident.id)){
        group=f.selected;
    }
    if(group!=-1){
        // Use final draw transforms so the close-up follows lifts and insertion.
        for(const auto& call:s->calls)
            if(call.flightGroup==group)bounds.include(call.mesh->low,call.mesh->high,call.model);
    }
    if(bounds.empty()){
        const Mat stand=product(root,s->layout.nodes[0].matrix());
        const float bottom=s->table.low.y*s->layout.tableScale.y;
        const float left=s->table.low.x*s->layout.tableScale.x;
        const float right=s->table.high.x*s->layout.tableScale.x;
        bounds.include({left,bottom,0},{right,0,s->table.high.z*s->layout.tableScale.z},stand);
    }
    return bounds;
}

Mat dockCamera(SlotTabletop* s,const SlotTabletopFrame& f,int panel,float aspect){
    const Mat root=s->world?s->world->root:identity();
    const float fov=radians(panel==0?38.f:42.f);
    const float tangent=std::tan(fov*.5f);
    Vec point,eye;
    if(panel==0){
        // Fit the whole front edge of the cabinet plus the status strip above it.
        const Mat tv=product(root,s->tvPose);
        const auto low=s->television.low,high=s->television.high;
        const float height=high.y-low.y+34.f;
        const float distance=1.14f*std::max(height/(2*tangent),(high.x-low.x)/(2*tangent*aspect));
        const Vec front={(low.x+high.x)*.5f,low.y+height*.49f,high.z};
        point=transform(tv,front);
        eye=transform(tv,add(front,{0,distance*.025f,distance}));
    }else{
        const auto bounds=hardwareBounds(s,f,root);
        const Vec span=sub(bounds.high,bounds.low);
        point=mul(add(bounds.low,bounds.high),.5f);
        // The whole cabinet has fixed bounds, so it can use more of the panel.
        // Selected hardware keeps extra room for lifting and insertion.
        const bool overview=s->home&&f.selected<0;
        const float framing=overview?1.53f:1.32f;
        const float depthMargin=overview?.30f:.50f;
        const float distance=std::max(68.f,std::max(span.y,span.x/aspect)/(framing*tangent)+span.z*depthMargin);
        const Vec front=unit(sub(transform(root,{0,0,1}),transform(root,{0,0,0})));
        eye=add(point,add(mul(front,distance),Vec{0,distance*.14f,0}));
    }
    auto& state=s->dock[panel];
    if(!state.cameraReady||panel==0){state.point=point;state.eye=eye;state.cameraReady=true;}
    else {
        float step=1.f-std::exp(-std::max(0.f,f.delta)*(s->reducedMotion?30.f:16.f));
        if(dot(sub(point,state.point),sub(point,state.point))<.04f&&
           dot(sub(eye,state.eye),sub(eye,state.eye))<.04f)step=1;
        state.point=mix(state.point,point,step);
        state.eye=mix(state.eye,eye,step);
    }
    return product(perspective(fov,aspect,panel==0?30.f:6.f,12000.f),lookAt(state.eye,state.point));
}

bool sameDockCalls(const std::vector<DrawCall>& now,const std::vector<DrawCall>& before){
    if(now.size()!=before.size())return false;
    for(size_t i=0;i<now.size();++i){
        const auto& a=now[i];const auto& b=before[i];
        if(a.mesh!=b.mesh||a.texture!=b.texture||a.paint!=b.paint||a.fade!=b.fade||
           a.screen!=b.screen||a.cutout!=b.cutout||a.unlit!=b.unlit||
           a.crop!=b.crop||a.window!=b.window||a.offset!=b.offset||
           !std::equal(a.model.v,a.model.v+16,b.model.v))return false;
    }
    return true;
}

void dockSubmit(SlotTabletop* s,const SlotTabletopFrame& f){
    const int width=s->width,height=s->height/2;
    const float aspect=static_cast<float>(width)/height;
    glBindFramebuffer(GL_FRAMEBUFFER,s->sceneFbo);
    glEnable(GL_SCISSOR_TEST);
    for(int panel=0;panel<2;++panel){
        auto& cache=s->dock[panel];
        const Mat view=dockCamera(s,f,panel,aspect);
        const Mat eyeView=lookAt(cache.eye,cache.point);
        const float tanY=std::tan(radians(panel==0?19.f:21.f))*1.025f;
        auto& draws=cache.visible;
        draws.clear();
        draws.reserve(s->calls.size());
        for(const auto& call:s->calls){
            const int group=call.flightGroup;
            // The top panel is a clean TV shot. Hide flying consoles and carts.
            if(panel==0&&group!=-3&&group!=-1&&group!=-6)continue;
            // Keep the lower panel about objects on the shelves and omit any TV
            // pixels it might pick up while the camera moves between selections.
            if(panel==1&&(group==-3||group==-7))continue;
            DepthRange depth;
            if(s->cull&&!boxDepth(depth,eyeView,call.model,call.mesh->low,call.mesh->high,tanY*aspect,tanY))continue;
            draws.push_back(call);
        }
        // The live picture is a mutable texture. Only the lower view may reuse
        // its pixels, once the camera and the objects in that view have settled.
        if(panel==1&&s->reuse&&s->cacheValid&&
           std::equal(view.v,view.v+16,cache.matrix.v)&&sameDockCalls(draws,cache.previous)){
            ++s->reused;
            continue;
        }
        const int y=panel==0?height:0;
        glScissor(0,y,width,height);glViewport(0,y,width,height);
        glClearColor(.025f,.030f,.040f,1.f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        for(const auto& p:s->shading){
            glUseProgram(p.program);glUniformMatrix4fv(p.vp,1,GL_FALSE,view.v);glUniform1i(p.texture,0);
            glUniform1f(p.cel,s->cel);glUniform3f(p.paint,s->paintColor.x,s->paintColor.y,s->paintColor.z);
        }
        for(const auto& p:s->plain)if(p.program){
            glUseProgram(p.program);glUniformMatrix4fv(p.vp,1,GL_FALSE,view.v);glUniform1i(p.texture,0);
        }
        int active=-1,offset=0;
        for(const auto& call:draws)issue(s,call,active,offset);
        if(offset)glDisable(GL_POLYGON_OFFSET_FILL);
        if(panel==1){cache.matrix=view;cache.previous.swap(draws);}
        ++s->rendered;
    }
    glDisable(GL_SCISSOR_TEST);
    if(!s->sceneLinear){
        glBindTexture(GL_TEXTURE_2D,s->sceneTexture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        s->sceneLinear=true;
    }
    s->cacheValid=true;
    s->output=s->sceneTexture;
    s->calls.clear();
}
}
