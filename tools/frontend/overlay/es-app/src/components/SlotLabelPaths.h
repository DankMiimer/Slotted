// Generic label residency uses exactly the same path spelling as capture() (MIT).
#pragma once
#include <string>
#include <vector>
namespace slot_scene {
inline std::vector<std::string> genericLabelPaths(std::string root,const std::string&system,const std::string&regional){
    if(root.empty())return {};
    while(root.size()>1&&root.back()=='/')root.pop_back();
    if(root.back()!='/')root+='/';
    root+="shells/";
    std::vector<std::string> paths;
    for(const auto&model:{system,regional}){
        if(model.empty()||(model==regional&&regional==system&&paths.size()))continue;
        for(const char*suffix:{".png","-tzakol.png",".disc.png"})paths.push_back(root+model+suffix);
    }
    return paths;
}
}
