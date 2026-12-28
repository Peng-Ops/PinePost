#pragma once
#include "game.h"
#include <array>

namespace post {
// A path ends at one specific absent child, not just its parent.
// Count black vertices including both the root (if black) and the NIL leaf.
struct BlackPath {
    Numbers keys;
    bool right=false;
    int black=1;
};
struct TreeInspection {
    std::vector<BlackPath> paths;
    bool ordered=true,rootBlack=true;
    int redParent=-1,redChild=-1;
    int shortest=0,longest=0;
    bool equal()const{return paths[shortest].black==paths[longest].black;}
    explicit TreeInspection(const Tree&);
};
} // namespace post
