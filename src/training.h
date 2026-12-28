#pragma once
#include "game.h"

namespace post {
constexpr int drillCount=6;
struct Drill {
    QString title,focus,hint;
    Numbers indices;
};
struct TrainingSet {
    std::array<Drill,drillCount> groups;
    Numbers labels;
    explicit TrainingSet(const Level&);
};
// Group by the initial position immediately after deletion. Later operations
// may legitimately turn one case into a different one.
const TrainingSet& training();
int repairFamily(const State&);
} // namespace post
