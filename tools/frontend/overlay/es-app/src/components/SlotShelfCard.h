// The RGDS room's TV card. Keep each text layout until its value changes (MIT).
#pragma once
#include "components/TextComponent.h"
#include <array>
#include <memory>
#include <string>

namespace slot {
class ShelfCard {
public:
    void paint(Window*,const std::string& category,const std::string& title,
               const std::string& detail,const std::string& action,const std::string& hint,
               const std::string& page="", bool backAction=false);
private:
    struct Line {
        std::unique_ptr<TextComponent> text;
        std::string value;
    };
    std::array<Line,7> mLines;
};
}
