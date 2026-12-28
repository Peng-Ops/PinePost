// Standalone art desk. Compile the existing station renderer in this translation
// unit so the anonymous scene functions are available before the UI is drawn.
#include "story.cpp"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFontDatabase>
#include <cstdio>

namespace post::px {void pedalMail(Sheet&,int,int,double,qint64,int);}
namespace kit {
using namespace post::px;
using namespace post::paint;
using namespace post;
QString twoDigits(int x){return QString("%1").arg(x,2,10,QChar('0'));}
const QStringList uniforms{"松针绿","晴海蓝","枫邮红","巡林绿","夜雾紫","晨湾金","雪原白","梅子汽水"};
const QStringList actions{"等待","走路","捧信","带信走","接信","投递","跃起","思考","欢呼","沮丧","读信"};
struct Save {
    QDir dir;
    QJsonArray entries;
    explicit Save(QString out):dir(out){if(!dir.mkpath("."))qFatal("Cannot create output directory");}
    void put(QString name,QImage img,int cols=1,int rows=1,bool alpha=false){
        if(img.isNull()||img.width()%cols||img.height()%rows)qFatal("Invalid tile format");
        QString path=name+".png";
        if(!dir.mkpath(QFileInfo(path).path())||!img.save(dir.absoluteFilePath(path)))qFatal("Save failed");
        int w=img.width()/cols,h=img.height()/rows;
        QImage saved(dir.absoluteFilePath(path));
        if(saved.size()!=img.size())qFatal("Failed to read PNG back");
        for(int row=0;row<rows;row++)for(int col=0;col<cols;col++){
            int solid=0,clear=0;
            for(int y=h*row;y<h*(row+1);y++)for(int x=w*col;x<w*(col+1);x++){
                int a=qAlpha(saved.pixel(x,y));
                solid+=a>180;clear+=a==0;
            }
            if(solid<8||(alpha&&clear<5))qFatal("Invalid image: %s [%d,%d]",qPrintable(path),row,col);
        }
        entries.append(QJsonObject{{"file",path},{"width",img.width()},{"height",img.height()},
            {"columns",cols},{"rows",rows},{"tileWidth",w},{"tileHeight",h},{"transparent",alpha}});
    }
    void finish(){
        QJsonArray stops;
        for(int i=1;i<=12;i++){
            auto& desc=stop(i);
            stops.append(QJsonObject{{"name",desc.name},{"time",desc.time},{"topic",desc.topic},
                {"memento",desc.postmark},{"speaker",speaker(desc.speaker)},{"person",desc.speaker},
                {"greeting",desc.arrival}});
        }
        QJsonObject whole{{"game","Pine Post 0.9.0"},{"uniforms",QJsonArray::fromStringList(uniforms)},
            {"poses",QJsonArray::fromStringList(actions)},{"stations",stops},{"images",entries}};
        auto write=[&](QString name,const QByteArray& data){
            QFile file(dir.filePath(name));
            if(!file.open(QIODevice::WriteOnly)||file.write(data)!=data.size()||!file.flush())qFatal("Cannot write atlas");
        };
        QJsonDocument document(whole);
        write("atlas.json",document.toJson());
        // A classic script also works directly from local disk in a web browser.
        write("atlas.js","window.POST_ATLAS = "+document.toJson(QJsonDocument::Compact)+";\n");
        std::printf("Read back %d PNGs, checked every grid cell and wrote atlas.json.\n",int(entries.size()));
    }
};
QImage bike(int u,int cell){
    Sheet sheet(100,96);
    pedalMail(sheet,43,90,-cell*3.14159265359/4.,cell*65,u);
    return sheet.image;
}
// Some in-game lamps tint the completed scene. When we draw those objects
// alone, two mattes let us preserve both the lamp color and its falloff.
template <class Render>
QImage isolated(int w,int h,Render draw){
    Sheet dark(w,h),bright(w,h);
    dark.image.fill(0xff000000);bright.image.fill(0xffffffff);
    draw(dark);draw(bright);
    for(int y=0;y<h;y++){
        auto* row=reinterpret_cast<QRgb*>(dark.image.scanLine(y));
        for(int x=0;x<w;x++){
            QRgb a=row[x],b=bright.rgb(x,y);
            int remain=(qRed(b)-qRed(a)+qGreen(b)-qGreen(a)+qBlue(b)-qBlue(a)+1)/3;
            int alpha=std::clamp(255-remain,std::max({qRed(a),qGreen(a),qBlue(a)}),255);
            row[x]=qRgba(qRed(a),qGreen(a),qBlue(a),alpha);
        }
    }
    return dark.image;
}
void atlas(Save& save,Art& art){
    for(int u=0;u<8;u++){
        Sheet courier(70*8,65*11),blink(70*8,65*11),rider(100*4,96*4);
        for(int k=0;k<11;k++)for(int i=0;i<8;i++){
            courier.over(panda(Pose(k),i,false,u),70*i,65*k);
            blink.over(panda(Pose(k),i,true,u),70*i,65*k);
        }
        for(int i=0;i<16;i++)rider.over(bike(u,i),100*(i%4),96*(i/4));
        auto s=twoDigits(u+1);
        save.put("characters/courier-"+s,courier.image,8,11,true);
        save.put("characters/blink-"+s,blink.image,8,11,true);
        save.put("characters/bicycle-"+s,rider.image,4,4,true);
    }
    Sheet stamps(44*6,50*2),charms(24*6,24*2),faces(56*5,56*2),guests(84*4,88*2);
    for(int j=0;j<5;j++)for(int i=0;i<2;i++){
        faces.over(face(j,i),j*56,56*i);
        if(j){
            auto npc=isolated(84,88,[&](Sheet& c){post::stationGuest(c,37,80,j,i?5040:0);});
            guests.over(npc,(j-1)*84,i*88);
        }
    }
    save.put("characters/portraits",faces.image,5,2,true);
    save.put("characters/guests",guests.image,4,2,true);
    for(int i=0;i<12;i++){
        stamps.over(stamp(i+1),44*(i%6),50*(i/6));
        charms.over(souvenir(i+1),24*(i%6),24*(i/6));
        auto name=twoDigits(i+1);
        auto view=post::platform(art,i+1,2227,-1,0);
        save.put("scenery/platform-"+name,view);
        save.put("scenery/cabin-"+name,art.coach.frame(i,2281));
        art.route.load(i);Sheet panorama(312,106);art.route.paint(panorama,0,0,312,106,2081+(i+1)*8721);
        save.put("scenery/horizon-"+name,panorama.image);
        save.put("layers/sky-"+name,art.route.sky);
        save.put("layers/peaks-"+name,art.route.mountains,1,1,true);
        save.put("layers/town-"+name,art.route.town,1,1,true);
        save.put("layers/pines-"+name,art.route.foreground,1,1,true);
        auto objects=isolated(312,176,[&](Sheet& s){stationProps(s,i+1,2227,-1);});
        save.put("scenery/props-"+name,objects,1,1,true);
    }
    save.put("items/postage",stamps.image,6,2,true);
    save.put("items/charms",charms.image,6,2,true);
    save.put("items/arrival",art.coach.inBox,1,1,true);
    save.put("items/departure",art.coach.outBox,1,1,true);
    save.put("items/stack",art.coach.tray,1,1,true);
    save.put("scenery/carriage",art.coach.room,1,1,true);
    save.put("scenery/map",art.map);
    save.put("scenery/valley",art.title.lake);
    save.put("scenery/bridge",art.title.bridge,1,1,true);
    save.put("scenery/embankment",art.title.bank,1,1,true);
    save.put("items/train",art.title.locomotive,1,1,true);
    save.put("items/wordmark",art.title.emblem,1,1,true);
    save.put("items/panda",icon(),1,1,true);
    Sheet letter(25,19),parcel(39,25);
    package(letter,1,1,23,17,true);package(parcel,1,1,37,23);
    save.put("items/envelope",letter.image,1,1,true);save.put("items/parcel",parcel.image,1,1,true);
}
} // namespace kit
#include "covers.h"
#include "trail.h"
int main(int argc,char**argv){
    QApplication app(argc,argv);
    if(argc!=2)return 1;
    post::Art art;kit::Save save(app.arguments().at(1));
    kit::atlas(save,art);kit::trail(save);kit::covers(save,art);save.finish();
}
