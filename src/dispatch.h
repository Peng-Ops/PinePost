#pragma once
#include "game.h"

namespace post {
constexpr int stationCount=12,legCount=3;
struct Order {
    Puzzle kind;
    QString title,brief;
};
struct Dispatch {
    QString title,letter,reply;
    std::array<Order,legCount> tasks;
};
using Stamps=std::array<Script,legCount>;
const Dispatch& dispatch(int chapter);
int baseIndex(Puzzle);
int deliveredLegs(const Stamps&);
// Only confirmed programs can supply an input to the next leg. No board
// or output is trusted from disk. Replay the chain from its original data.
std::optional<Level> makeLeg(int chapter,int part,const Stamps&);
bool validStamps(int chapter,const Stamps&);
QString handover(int chapter,int part,const Sample&,const State&);
Numbers rescuePath(const Sample&,const std::set<int>& built);
QString routeCheck(const Sample&,const std::set<int>& built);
} // namespace post
