#include "pixel.h"
#include <QDir>
#include <QApplication>
#include <QFontDatabase>
#include <QDebug>
using namespace post::px;
int main(int argc,char **argv){
    QApplication app(argc,argv);
    auto id=QFontDatabase::addApplicationFont(":/rail/fusion.ttf");
    if(id<0)return 3;
    qDebug()<<QFontDatabase::applicationFontFamilies(id);
    QDir dir(argc>1?QString::fromLocal8Bit(argv[1]):QString("frames"));dir.mkpath(".");
    auto save=[&](const QImage& image,const QString& name,int zoom){
        if(!image.scaledToWidth(image.width()*zoom,Qt::FastTransformation).save(dir.filePath(name+".png")))qFatal("writing frame failed");
    };
    Sheet a(70*4,65*3);a.box(0,0,a.w,a.h,0x3e4270);
    for(int i=0;i<12;i++)a.over(panda(Pose(i%11),i, i==11),i%4*70,i/4*65);
    save(a.image,"cast",5);save(icon(),"icon",1);
    TitleArt title;
    Sheet shot(title.frame(900));
    shot.over(title.emblem,23,33,false,2);
    save(shot.image,"night",3);
    Coach coach;
    for(int i:{0,3,5,8,11}){
        Sheet r(coach.frame(i,5481));r.over(coach.inBox,12,106);r.over(coach.outBox,244,106);r.over(coach.tray,176,153);
        r.over(panda(Pose::Carry,2),99,121,true);
        save(r.image,"coach"+QString::number(i),4);
    }
    // EXTRA FRAMES
    return 0;
}
