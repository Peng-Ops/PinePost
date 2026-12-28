#pragma once
#include "draw.h"

namespace post::depot {
using paint::C;
using paint::R;
using paint::V;
// Small pixel sets and props shared between the operational desk and the yard.
void scene(QPainter&,R,yard::Kind,qint64 ms);
void bag(QPainter&,V center,double size,QString number,int state=0);
void coach(QPainter&,V center,double width,const QString& number,bool engine,bool focus);
void lamp(QPainter&,V,double radius,int key,bool red,bool focus,bool over,double flash=0);
struct LanternSelection {
    int focus=-1,hover=-1,gap=-1,missingAt=-1;
    bool missingLeft=false;
    Numbers trace;
};
std::map<int,R> orchard(QPainter&,R,const Tree&,const Tree& before,double mix,
                        const LanternSelection&,qint64 ms);
void cabinet(QPainter&,R,int slot,int value,bool focus,bool passed=false);
void telephone(QPainter&,R,const QString& letter,bool focus,bool done=false);
void page(QPainter&,R,bool active,bool index=false);
void bed(QPainter&,V a,V b,double lit=0,bool selected=false);
void depotHouse(QPainter&,V,const QString& label,C tile,bool active,bool marked);
void branch(QPainter&,V,V,C color,bool bright);
void shelf(QPainter&,R,int floors);
void crate(QPainter&,R,const QString&,bool focus);
} // namespace post::depot
