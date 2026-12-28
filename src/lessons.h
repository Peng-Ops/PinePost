#pragma once
#include "journey.h"
namespace post::practice {
void addLevels(std::vector<Level>&);
void prepare(const Level&,const Sample&,State&);
bool applyOp(const Level&,const Sample&,Card,State&);
Numbers expected(const Level&,const Sample&);
QString audit(const Level&,const Sample&,const State&);
QString objective(const Level&,const Sample&);
QString insight(Puzzle);
QString metric(Puzzle);
QString sampleGuide(Puzzle);
QString parse(const Level&,const QString&,Sample&);
QString toText(const Level&,const Sample&);
int optionCount(const Level&,const Sample&);
}
