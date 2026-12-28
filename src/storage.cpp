#include "window.h"
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace post {
namespace {
QJsonArray cards(const Script& p){
    QJsonArray a;for(auto c:p)a.append(QJsonArray{int(c.op),c.arg});return a;
}
bool readProgram(const QJsonValue& data,const Level& level,Script& result){
    if(!data.isArray()||data.toArray().size()>maxLines)return false;
    Script p;
    for(auto item:data.toArray()){
        auto pair=item.toArray();
        if(pair.size()!=2)return false;
        int op=pair[0].toInt(-1),arg=pair[1].toInt(-2);
        if(op<0||op>=int(Op::Count)||!level.allows(Op(op))||arg < -1||arg>999)return false;
        if(level.fixedCursor()&&def(Op(op)).arg==Arg::Node&&arg!=current)return false;
        p.push_back({Op(op),arg});
    }
    result=std::move(p);return true;
}
QJsonArray serialize(const std::vector<SaveEntry>& all){
    QJsonArray result;
    for(size_t m=0;m<all.size();m++){
        const auto& e=all[m];
        QJsonArray programs;for(auto& p:e.scripts)programs.append(cards(p));
        result.append(QJsonObject{{"mission",int(levels()[m].puzzle)},{"name",levels()[m].title},{"work",programs},
          {"tab",e.active},{"stars",e.medals},{"size",e.lines},{"time",e.time},{"cost",e.cost},{"data",e.data},{"custom",e.usingCustom},{"sample",e.chosenSample},{"visited",e.visited},
          {"express",e.expressCode},{"delivered",e.delivered}});
    }
    return result;
}
bool deserialize(const QJsonArray& records,std::vector<SaveEntry>& to,bool lab){
    const auto& all=levels();
    if(records.isEmpty()||records.size()>1000)return false;
    int count=0;
    for(auto rec:records){
        const auto t=rec.toObject();
        const auto id=t["mission"].toInt(-1);
        auto it=std::find_if(all.begin(),all.end(),[&](const Level& l){return int(l.puzzle)==id;});
        if(it==all.end())continue;
        SaveEntry e;
        auto list=t["work"].toArray();
        if(list.size()!=3)return false;
        for(int i=0;i<3;++i)if(!readProgram(list[i],*it,e.scripts[i]))return false;
        e.active=std::clamp(t["tab"].toInt(),0,2);
        e.visited=t["visited"].toBool();
        if(lab){
            e.data=t["data"].toString();
            e.usingCustom=t["custom"].toBool(!e.data.isEmpty());
            e.chosenSample=std::clamp(t["sample"].toInt(),0,int(it->samples.size())-1);
            e.expressCode=t["express"].toInt();
            e.delivered=t["delivered"].toInt();
            if(e.expressCode<0||e.expressCode>9999||e.delivered<0||e.delivered>9999)return false;
            if(e.expressCode)e.usingCustom=false;
            Sample test;if(!e.data.isEmpty()&&!decodeSample(*it,e.data,test).isEmpty())return false;
        }else{
            e.medals=t["stars"].toInt()&7;
            e.lines=std::clamp(t["size"].toInt(),0,maxLines);
            e.time=std::clamp(t["time"].toInt(),0,stepLimit);
            e.cost=std::clamp(t["cost"].toInt(-1),-1,99999);
        }
        to[size_t(it-all.begin())]=std::move(e);++count;
    }
    return count>0;
}
bool atomicWrite(const QString& path,const QByteArray& data){
    QSaveFile f(path);return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size()&&f.commit();
}
}
void Window::load(){
    if(saveFile.isEmpty())return;
    auto read=[&](QString path){
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly)||file.size()>2000000)return false;
        auto doc=QJsonDocument::fromJson(file.readAll());
        if(!doc.isObject()||doc["version"].toInt()!=3)return false;
        auto main=progress,work=bench;
        if(!deserialize(doc["route"].toArray(),main,false)||!deserialize(doc["workshop"].toArray(),work,true))return false;
        progress=std::move(main);bench=std::move(work);
        sound=doc["sound"].toBool(true);rate=std::clamp(doc["speed"].toInt(1),0,4);
        musicVolume=std::clamp(doc["music"].toInt(5),0,10);
        effectsVolume=std::clamp(doc["foley"].toInt(7),0,10);
        ambientVolume=std::clamp(doc["ambient"].toInt(4),0,10);
        reduceMotion=doc["reduced"].toBool(false);traditionalFont=doc["clearText"].toBool(false);
        fullScreenChoice=doc["full"].toBool(false);autoPause=doc["pause"].toBool(true);
        outfit=doc["uniform"].toInt(0);if(!earned(outfit))outfit=0;
        souvenir=doc["charm"].toInt(-1);
        if(souvenir<0||souvenir>11||clearedAt(souvenir+1)!=countIn(souvenir+1))souvenir=-1;
        seenEnding=doc["ending"].toBool(false);
        lastCampaign=std::clamp(doc["current"].toInt(),0,front());
        lastLab=std::clamp(doc["experiment"].toInt(),0,int(progress.size())-1);
        stampsRead=doc["letters"].toInt()&4095;
        mission=lastCampaign;
        return true;
    };
    if(!QFile::exists(saveFile)&&!QFile::exists(saveFile+".bak"))return;
    if(read(saveFile))return;
    if(read(saveFile+".bak")){
        // Do not overwrite the bad primary until a separate copy exists.
        if(QFile::exists(saveFile)&&!QFile::copy(saveFile,saveFile+".damaged-"+QString::number(QDateTime::currentMSecsSinceEpoch()))){
            canSave=false;return;
        }
        QFile bak(saveFile+".bak");
        if(!bak.open(QIODevice::ReadOnly)||!atomicWrite(saveFile,bak.readAll()))canSave=false;
        else notify("已从上一次存档恢复。损坏的原件已保留。",5200);
    }else canSave=false;
}
void Window::save(){
    if(saveFile.isEmpty()||!canSave)return;
    auto bytes=QJsonDocument(QJsonObject{
        {"version",3},{"uniform",outfit},{"charm",souvenir},{"route",serialize(progress)},{"workshop",serialize(bench)},
        {"current",lastCampaign},{"experiment",lastLab},{"ending",seenEnding},{"letters",stampsRead},
        {"music",musicVolume},{"foley",effectsVolume},{"ambient",ambientVolume},{"speed",rate},{"sound",sound},
        {"reduced",reduceMotion},{"clearText",traditionalFont},{"pause",autoPause},{"full",fullScreenChoice}
    }).toJson(QJsonDocument::Compact);
    bool ok=QDir().mkpath(QFileInfo(saveFile).absolutePath());
    QFile old(saveFile);
    if(ok&&old.exists()){
        if(!old.open(QIODevice::ReadOnly)||old.size()>2000000)ok=false;
        else{
            auto prior=old.readAll();old.close();if(prior==bytes)return;
            ok=QJsonDocument::fromJson(prior)["version"].toInt()==3&&atomicWrite(saveFile+".bak",prior);
        }
    }
    if(!ok||!atomicWrite(saveFile,bytes)){
        canSave=false;notify("存档写入失败，已保留原件。本次进度只在内存里。",5500);
    }
}
} // namespace post
