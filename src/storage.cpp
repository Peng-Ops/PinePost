#include "draw.h"
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QLockFile>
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
        // A draft may refer to a different sample or an as-yet unwritten jump.
        // Retain it when the parameter can exist on this kind of desk.
        switch(def(Op(op)).arg){
        case Arg::None:if(arg!=current)return false;break;
        case Arg::Node:if(arg>99||(level.fixedCursor()&&arg!=current))return false;break;
        case Arg::Line:if(arg>=maxLines)return false;break;
        case Arg::Edge:if(arg>=towns*(towns-1)/2)return false;break;
        case Arg::Pair:case Arg::Link:if(arg>7)return false;break;
        case Arg::Run:if(arg>14)return false;break;
        case Arg::Role:if(arg<Gap||arg>Distant)return false;break;
        }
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
    // Both v3 (0.9) and v4 contain the same 54 mission IDs. An interrupted
    // write must never silently turn missing progress into blank programs.
    if(size_t(records.size())!=all.size())return false;
    std::set<int> seen;
    for(auto rec:records){
        const auto t=rec.toObject();
        const auto id=t["mission"].toInt(-1);
        auto it=std::find_if(all.begin(),all.end(),[&](const Level& l){return int(l.puzzle)==id;});
        if(it==all.end()||!seen.insert(id).second)return false;
        SaveEntry e;
        auto list=t["work"].toArray();
        if(list.size()!=3)return false;
        for(int i=0;i<3;++i)if(!readProgram(list[i],*it,e.scripts[i]))return false;
        e.active=t["tab"].toInt(-1);
        if(e.active<0||e.active>2||!t["visited"].isBool())return false;
        e.visited=t["visited"].toBool();
        if(lab){
            if(!t["data"].isString()||!t["custom"].isBool()||t["sample"].toInt(-1)<0||
               t["sample"].toInt(-1)>=int(it->samples.size())||t["express"].toInt(-1)<0||t["delivered"].toInt(-1)<0)return false;
            e.data=t["data"].toString();
            e.usingCustom=t["custom"].toBool(!e.data.isEmpty());
            e.chosenSample=std::clamp(t["sample"].toInt(),0,int(it->samples.size())-1);
            e.expressCode=t["express"].toInt();
            e.delivered=t["delivered"].toInt();
            if(e.expressCode<0||e.expressCode>9999||e.delivered<0||e.delivered>9999)return false;
            if(e.expressCode)e.usingCustom=false;
            Sample test;if(!e.data.isEmpty()&&!decodeSample(*it,e.data,test).isEmpty())return false;
        }else{
            e.medals=t["stars"].toInt(-1);
            if(e.medals<0||e.medals>7||(e.medals&&!(e.medals&1)))return false;
            e.lines=t["size"].toInt(-1);e.time=t["time"].toInt(-1);e.cost=t["cost"].toInt(-2);
            if(e.lines<0||e.lines>maxLines||e.time<0||e.time>stepLimit||e.cost< -1||e.cost>99999)return false;
        }
        to[size_t(it-all.begin())]=std::move(e);
    }
    return seen.size()==all.size();
}
QJsonArray saveOrders(const DispatchBook& book){
    QJsonArray arr;
    for(int i=0;i<stationCount;i++){
        QJsonArray legs;
        for(int part=0;part<legCount;part++){
            auto& draft=book[i].drafts[part];
            QJsonArray scripts;
            for(auto& code:draft.scripts)scripts.append(cards(code));
            legs.append(QJsonObject{{"id",int(dispatch(i+1).tasks[part].kind)},{"work",scripts},{"tab",draft.active},
                {"visited",draft.visited},{"receipt",cards(book[i].stamps[part])}});
        }
        arr.append(QJsonObject{{"station",i+1},{"legs",legs}});
    }
    return arr;
}
bool readOrders(const QJsonArray& array,DispatchBook& book){
    if(array.size()!=stationCount)return false;
    std::set<int> seen;
    for(const QJsonValue obj:array){
        int station=obj["station"].toInt();auto legs=obj["legs"].toArray();
        if(station<1||station>stationCount||!seen.insert(station).second||legs.size()!=legCount)return false;
        auto& job=book[station-1];
        for(int k=0;k<legCount;k++){
            auto step=legs.at(k);auto work=step["work"].toArray();
            auto kind=dispatch(station).tasks[k].kind;
            if(step["id"].toInt(-1)!=int(kind)||work.size()!=3||!step["visited"].isBool())return false;
            auto& entry=job.drafts[k];entry.visited=step["visited"].toBool();entry.active=step["tab"].toInt(-1);
            auto& l=levels()[baseIndex(kind)];
            if(entry.active<0||entry.active>2||!readProgram(step["receipt"],l,job.stamps[k]))return false;
            for(int p=0;p<3;p++)if(!readProgram(work[p],l,entry.scripts[p]))return false;
            if(!entry.visited&&!job.stamps[k].empty())return false;
        }
        if(!validStamps(station,job.stamps))return false;
    }
    return true;
}
bool atomicWrite(const QString& path,const QByteArray& data){
    QSaveFile f(path);return f.open(QIODevice::WriteOnly)&&f.write(data)==data.size()&&f.commit();
}
constexpr int format=4;
constexpr int maxBytes=2000000;
struct DiskProfile {
    QJsonObject doc;
    QByteArray bytes;
    std::vector<SaveEntry> route,workshop;
    DispatchBook orders;
    yard::Workbook experiments;
    bool newer=false;
    bool read(QString path){
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly)||file.size()>maxBytes)return false;
        bytes=file.readAll();
        doc=QJsonDocument::fromJson(bytes).object();
        int version=doc["version"].toInt();
        newer=version>format;
        if(newer||version<3)return false;
        orders={};experiments={};
        if(version==format&&!experiments.decode(doc["yard"].toObject()))return false;
        if(version==format&&!readOrders(doc["orders"].toArray(),orders))return false;
        route.resize(levels().size());workshop.resize(levels().size());
        return deserialize(doc["route"].toArray(),route,false)&&deserialize(doc["workshop"].toArray(),workshop,true);
    }
};
}
QString Window::slotPath(int index)const{
    if(!index||firstFile.isEmpty())return firstFile;
    QFileInfo info(firstFile);
    return info.dir().filePath(info.completeBaseName()+QString("-%1.json").arg(index+1));
}
void Window::openProfiles(){
    if(overlay!=Overlay::Title)return;
    for(int i=0;i<3;i++){
        auto path=slotPath(i);
        auto& card=previews[i];card={};
        if(path.isEmpty()||(!QFile::exists(path)&&!QFile::exists(path+".bak")))continue;
        DiskProfile data;
        if(data.read(path))card.status=SlotInfo::Ready;
        else if(!data.newer&&data.read(path+".bak")){path+=".bak";card.status=SlotInfo::Backup;}
        else{card.status=SlotInfo::Unreadable;continue;}
        for(auto& order:data.orders)card.legs+=deliveredLegs(order.stamps);
        for(auto& sheet:data.experiments.entries)if(!sheet.moves.empty())++card.experiments;
        card.date=QFileInfo(path).lastModified().toString("MM/dd  HH:mm");
        for(auto& entry:data.route){
            if(entry.medals&1)card.deliveries++;
            for(int bit:{1,2,4})card.stars+=bool(entry.medals&bit);
        }
        card.chapter=levels()[std::min(card.deliveries,int(levels().size())-1)].chapter;
    }
    setOverlay(Overlay::Profiles);
}
void Window::selectProfile(int index){
    bool boot=index==-1;
    if(boot){
        index=0;
        if(!firstFile.isEmpty()){
            QFile marker(firstFile+".active");
            if(marker.open(QIODevice::ReadOnly)&&marker.size()==1){
                int n=marker.readAll().toInt();if(n>=1&&n<=3)index=n-1;
            }
        }
    }else{
        if(overlay!=Overlay::Profiles||index<0||index>=3)return;
        if(index==slot){setOverlay(Overlay::Title);return;}
        if(previews[index].status==SlotInfo::Unreadable){notify("该档案读不出，原文件已保留。");return;}
        save();
        if(!canSave&&(protectedState.isEmpty()||profileBytes()!=protectedState)){
            notify("本次进度只在内存中，为避免丢失，无法切换档案。",3800);return;
        }
    }
    slot=index;saveFile=slotPath(index);lastWritten.clear();protectedState.clear();canSave=true;
    experiments={};yardView={};
    dispatches={};assignment.reset();orderView=relayStation=1;leg=0;receiptText.clear();
    progress.clear();bench.clear();
    for(auto& l:levels()){progress.emplace_back(l.starter);bench.emplace_back(l.starter);}
    lastCampaign=lastLab=mission=stampsRead=outfit=batch=0;souvenir=-1;
    lab=seenEnding=resumeAfterLetter=storyReplay=false;drill=-1;review={};
    custom.reset();otherPapers={};undo.clear();redo.clear();trials={};packetPreview={};
    selected=selectedRow=breakLine=-1;titlePick=scroll=0;
    sound=true;rate=1;musicVolume=5;effectsVolume=7;ambientVolume=4;
    autoPause=true;reduceMotion=traditionalFont=fullScreenChoice=false;
    if(!boot)setOverlay(Overlay::Title);
    toastEnd=0;load();wear(outfit);
    paint::systemType=traditionalFont;
    chapterView=level().chapter;
    qint64 feedback=toastEnd;
    resetMachine();toastEnd=feedback;
    if(!canSave)protectedState=profileBytes();
    if(!boot){
        syncAudio();
        if(fullScreenChoice!=isFullScreen()&&isVisible())restoreDisplay();
        if(!firstFile.isEmpty()&&canSave){
            save();
            if(canSave&&!atomicWrite(firstFile+".active",QByteArray::number(slot+1)))notify("已切换，下次启动时请重新选择该档案。");
        }
        if(canSave&&toastEnd<=clock)notify(QString("已切换到存档 %1").arg(slot+1));
        fx(Effect::Page);
    }
}
void Window::load(){
    if(saveFile.isEmpty()||(!QFile::exists(saveFile)&&!QFile::exists(saveFile+".bak")))return;
    DiskProfile disk;
    QLockFile guard(saveFile+".write.lock");
    if(!guard.tryLock(120)){canSave=false;return;}
    if(!disk.read(saveFile)){
        if(disk.newer||!disk.read(saveFile+".bak")){canSave=false;return;}
        if(QFile::exists(saveFile)&&!QFile::copy(saveFile,saveFile+".damaged-"+QString::number(QDateTime::currentMSecsSinceEpoch()))){
            canSave=false;
        }
        if(canSave&&!atomicWrite(saveFile,disk.bytes))canSave=false;
        if(canSave)notify("已从上一次存档恢复。损坏的原件已保留。",5200);
    }
    lastWritten=disk.bytes;progress=std::move(disk.route);bench=std::move(disk.workshop);
    const auto& doc=disk.doc;
    experiments=std::move(disk.experiments);
    dispatches=std::move(disk.orders);orderView=std::clamp(doc["station"].toInt(1),1,stationCount);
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
}
QByteArray Window::profileBytes()const{
    return QJsonDocument(QJsonObject{
        {"version",format},{"uniform",outfit},{"charm",souvenir},{"route",serialize(progress)},{"workshop",serialize(bench)},
        {"yard",experiments.encode()},
        {"station",orderView},{"orders",saveOrders(dispatches)},
        {"current",lastCampaign},{"experiment",lastLab},{"ending",seenEnding},{"letters",stampsRead},
        {"music",musicVolume},{"foley",effectsVolume},{"ambient",ambientVolume},{"speed",rate},{"sound",sound},
        {"reduced",reduceMotion},{"clearText",traditionalFont},{"pause",autoPause},{"full",fullScreenChoice}
    }).toJson(QJsonDocument::Compact);
}

void Window::save(){
    if(saveFile.isEmpty()||!canSave)return;
    auto bytes=profileBytes();
    if(bytes==lastWritten)return;
    bool ok=bytes.size()<=maxBytes&&QDir().mkpath(QFileInfo(saveFile).absolutePath());
    QLockFile guard(saveFile+".write.lock");
    if(ok)ok=guard.tryLock(120);
    QFile old(saveFile);
    if(ok&&old.exists()){
        if(!old.open(QIODevice::ReadOnly)||old.size()>maxBytes)ok=false;
        else{
            auto prior=old.readAll();old.close();
            // Another copy or editor may have touched this slot. Preserve its bytes.
            ok=prior==lastWritten;
            if(ok&&QJsonDocument::fromJson(prior)["version"].toInt()==3&&!QFile::exists(saveFile+".v3"))
                ok=QFile::copy(saveFile,saveFile+".v3");
            if(ok)ok=atomicWrite(saveFile+".bak",prior);
        }
    }else if(!lastWritten.isEmpty())ok=false;
    if(!ok||!atomicWrite(saveFile,bytes)){
        canSave=false;notify("存档写入失败，已保留原件。本次进度只在内存里。",5500);
    }else lastWritten=bytes;
}

void Window::profiles(QPainter& p){
    using namespace paint;
    basePanel(p,{179,158,1242,583},"值班档案","每份档案独立保存  ·  按 1 / 2 / 3 切换");
    for(int i=0;i<3;i++){
        const auto& info=previews[i];
        bool active=i==slot,missing=info.status==SlotInfo::Empty,bad=info.status==SlotInfo::Unreadable;
        double x=229.+i*387;
        note(p,{x,282,368,308},art.paper);
        pix(p,{x+24,305,181,54},QString("邮袋 %1").arg(two(i+1)),30,ink,left,2);
        if(active)tag(p,{x+210,316,130,32},green,white,"当前档案");
        line(p,{x+23,370},{x+345,370},brass,2,true);
        sprite(p,{x+27,396,87,99},art.stamps[info.chapter-1]);
        pix(p,{x+139,393,201,42},bad?"无法读取":missing?"新旅程":stop(info.chapter).name,24,brown,left,1);
        txt(p,{x+139,445,204,36},bad?"已保留原件":missing?"从松针镇出发":QString("已投递  %1 / 54").arg(info.deliveries),20,ink,left);
        if(!missing&&!bad)txt(p,{x+30,486,308,32},QString("急令 %1 / 36    ·    沙盒 %2 / 9").arg(info.legs).arg(info.experiments),18,brown);
        star(p,{x+48,545},15,info.stars>0);
        txt(p,{x+76,521,93,48},QString::number(info.stars),21,ink,left);
        txt(p,{x+148,521,188,48},info.status==SlotInfo::Backup?"可恢复备份":info.date,18,brown,right);
        button(p,{x+1,605,366,57},Action::SelectProfile,active?Glyph::Tick:Glyph::Mail,
            active?"返回标题":missing?"启用新档案":bad?"无法切换":"换这份档案","保留其他档案",active?3:0,!bad||active,i);
    }
    txt(p,{225,670,1150,45},"切换时保留原档案。下次启动会自动打开最后使用的邮袋。",19,sky);
}
} // namespace post
