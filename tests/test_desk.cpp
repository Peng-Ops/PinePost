#include "window.h"
#include "effects.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>
#include <algorithm>
#include <cstdio>

namespace post {
static int checks=0;
#define CHECK(expr) do { ++checks; if(!(expr))qFatal("Desktop check failed at %d: %s",__LINE__,#expr); } while(0)

struct Harness {
    using A=Action;
    using M=Overlay;
    using O=Op;
    using P=Puzzle;
    static int id(P kind){
        for(int i=0;i<int(levels().size());++i)if(levels()[i].puzzle==kind)return i;
        qFatal("Missing puzzle %d",int(kind));
    }
    static void refresh(Window&w){w.repaint();QApplication::processEvents();}
    static QPoint visual(Window&w,QPointF pt){
        auto k=qMin(w.width()/1600.,w.height()/900.);
        return ((pt-QPointF(800,450))*k+QPointF(w.width()*.5,w.height()*.5)).toPoint();
    }
    static bool exists(Window&w,A action,int index=0){
        for(auto& h:w.hits)if(h.action==action&&h.id==index)return true;
        return false;
    }
    static QPoint locate(Window&w,A action,int index=0){
        for(auto &h:w.hits)if(h.action==action&&h.id==index)return visual(w,h.box.center());
        qFatal("Missing action %d/%d on mission %d overlay %d",int(action),index,w.mission,int(w.overlay));
    }
    static void click(Window&w,A action,int index=0){
        auto pos=locate(w,action,index);
        auto hit=w.hit(w.local(pos));
        if(hit.action!=action||hit.id!=index)qFatal("Obscured action %d/%d by %d/%d on %d",int(action),index,int(hit.action),hit.id,w.mission);
        CHECK(hit.action==action&&hit.id==index);
        QTest::mouseClick(&w,Qt::LeftButton,Qt::NoModifier,pos);
        refresh(w);
    }
    static void key(Window &w,Qt::Key k,Qt::KeyboardModifiers mods=Qt::NoModifier){
        QTest::keyClick(&w,k,mods);refresh(w);
    }
    static void drag(Window&w,A source,int index,QPointF dest){
        auto origin=locate(w,source,index),end=visual(w,dest);
        QTest::mousePress(&w,Qt::LeftButton,Qt::NoModifier,origin);
        QTest::mouseMove(&w,(origin+end)/2);
        QTest::mouseMove(&w,end);
        CHECK(w.dragging);
        QTest::mouseRelease(&w,Qt::LeftButton,Qt::NoModifier,end);
        refresh(w);CHECK(!w.dragging);
    }
    static void completeReview(Window& w){
        int left=1600;
        while(w.overlay==M::Checking&&left-->0)w.pulse(16);
        CHECK(w.overlay!=M::Checking);refresh(w);
    }
    static void advanceTime(Window&w,int ms=1500){w.clock+=ms;w.pulse(ms);refresh(w);}
    static void finish(Window&w){
        int left=stepLimit+2;
        while(!w.resolved&&--left){
            w.elapsed=w.duration;w.pulse(0);
            if(!w.playing&&!w.state.ended)break;
        }
        refresh(w);CHECK(w.resolved&&left>0);
    }
    static void answer(Window&w){
        click(w,A::Hint);CHECK(!exists(w,A::Answer));
        click(w,A::Reveal,1);CHECK(!exists(w,A::Answer));
        click(w,A::Reveal,2);click(w,A::Answer);CHECK(w.script()==w.level().example);
    }
    static void capture(Window &w,const QString& dest,const QString& label){
        w.hover={};w.toastEnd=0;w.down={};refresh(w);
        QImage img(w.size(),QImage::Format_ARGB32_Premultiplied);img.fill(0);
        w.QWidget::render(&img);
        if(!img.save(QDir(dest).filePath(label+".png")))qFatal("Could not save screenshot");
    }
    static void album(Window& w,const QString& dest){
        CHECK(QDir().mkpath(dest));w.clock=1923;
        auto shot=[&](QString name){capture(w,dest,name);};
        auto jump=[&](P puzzle,int steps=0){
            w.lab=false;w.changeLevel(id(puzzle));w.apply(w.level().example);
            for(int j=0;j<steps&&!w.state.ended;j++)w.doStep();
            w.elapsed=1620;
        };
        shot("title");w.openProfiles();shot("profiles");w.dismiss();
        w.loadMission(0,false);shot("arrival");w.storyAdvance();shot("arrival2");w.storyAdvance();
        shot("stage");w.openBook(false);shot("book");w.dismiss();
        w.setOverlay(M::Options);shot("preferences");w.dismiss();
        w.setOverlay(M::Help);shot("manual");w.helpPage=4;shot("manual-night");w.dismiss();
        w.setOverlay(M::Pause);shot("pause");w.dismiss();
        w.fastForward();shot("failed");w.dismiss();
        w.apply(w.level().example);w.fastForward();w.clock+=930;shot("success");
        w.dismiss();w.openLog();w.argPage=1;shot("logbook");w.dismiss();
        w.record().scripts[1]=w.level().starter;
        w.record().scripts[2]={{O::Empty,4},{O::In},{O::Out},{O::Jump,0},{O::End}};
        w.comparePrograms();shot("trials");w.dismiss();
        w.record().scripts[1].clear();w.record().scripts[2].clear();
        w.setOverlay(M::Hint);shot("hint");w.dismiss();
        w.editArg(2);shot("arg");w.dismiss();
        {
            refresh(w);auto a=locate(w,A::Param,2);
            auto b=visual(w,{1311,389});
            QTest::mousePress(&w,Qt::LeftButton,Qt::NoModifier,a);
            QTest::mouseMove(&w,b);refresh(w);
            CHECK(w.dragging);
            QImage img(w.size(),QImage::Format_ARGB32_Premultiplied);img.fill(0);
            w.QWidget::render(&img);CHECK(img.save(QDir(dest).filePath("target.png")));
            QTest::mouseRelease(&w,Qt::LeftButton,Qt::NoModifier,b);refresh(w);
        }
        for(int m=0;m<int(levels().size());m++){
            w.changeLevel(m);w.apply(w.level().example);
            auto done=simulate(w.level(),w.sample(),w.script());
            int split=int(done.steps*.53);
            for(int j=0;j<split;j++)w.doStep();
            w.elapsed=1380;shot(QString("mission-%1").arg(where(m)));
        }
        for(int ch=1;ch<=12;ch++){
            w.storyChapter=ch;w.storyIndex=0;w.setOverlay(M::Story);
            shot("station-"+QString::number(ch));
        }
        w.storyIndex=0;w.setOverlay(M::Ending);shot("ending");
        w.storyIndex=3;shot("ending2");w.seenEnding=true;
        w.setOverlay(M::Credits);shot("credits");
        for(int k=0;k<8;k++){w.clock+=190;shot("cycle-"+QString::number(k));}
        for(auto& f:w.progress){f.visited=true;f.medals=7;}
        for(int ch=1;ch<=12;ch++)w.bench[firstOf(ch)].delivered=1306;
        w.wear(6);w.souvenir=3;w.setOverlay(M::Badges);shot("locker");jump(P::Pairs,2);shot("clothes");w.wear(0);w.souvenir=-1;
        w.chapterView=7;w.setOverlay(M::Album);shot("album");
        w.storyChapter=1;w.setOverlay(M::Letter);shot("letter");
        w.home();w.openOrders(7);shot("orders");
        for(int ch=1;ch<=12;ch++){
            for(int k=0;k<3;k++){
                w.enterLeg(ch,k);w.apply(w.level().example);w.fastForward();completeReview(w);
                CHECK(w.overlay==M::Done);
                w.clock+=ch==7&&k==2?2180:860;
                shot(QString("relay-%1-%2").arg(ch).arg(k+1));
            }
            w.openOrders(ch);
        }
        shot("signed");w.home();
        jump(P::Match,11);shot("kmp");
        jump(P::Erase,1);shot("tree-delete");w.openProof();shot("proof");w.dismiss();w.doStep();w.elapsed=455;shot("tree-rotate");
        w.doStep();w.elapsed=1120;shot("tree-done");
        w.openProof();shot("proof-solved");w.dismiss();
        jump(P::Routes,3);shot("routes");
        jump(P::BPlus,5);shot("split");
        jump(P::Pairs,4);shot("pairs");
        jump(P::Balance,1);shot("gap");
        w.apply({{Op::Extract},{Op::PaintDark,Gap}});w.openClinic();
        w.updateReview();shot("checking");completeReview(w);shot("clinic");
        w.traceDrill(3);shot("trace");w.dismiss();
        w.openClinic();completeReview(w);w.study(3);
        w.apply(w.level().example);w.fastForward();completeReview(w);shot("clinic-win");w.dismiss();w.drill=-1;
        w.setOverlay(M::Samples);shot("cases");
        w.loadMission(id(P::Balance),true);w.showEditor();shot("custom");
        w.dismiss();w.openBook(true);shot("workshop");
        w.loadMission(id(P::Erase),true);w.showPacket();w.previewPacket(7103);shot("express");
        w.signPacket();w.apply(w.sampleAnswer());w.wear(7);shot("express-tree");
        w.fastForward();shot("express-win");w.dismiss();
        w.loadMission(id(P::Pairs),true);w.showPacket();w.previewPacket(1024);w.signPacket();
        w.apply(w.sampleAnswer());w.doStep();w.elapsed=w.duration;shot("soda");w.wear(0);
        for(QSize size:{QSize(896,504),QSize(1280,720),QSize(1366,768),QSize(1920,1080),QSize(1520,970)}){
            w.resize(size);
            auto suffix="-"+QString::number(size.width());
            jump(P::Balance,5);shot("gap"+suffix);
            jump(P::Delivery,1);shot("intro"+suffix);
        }
        w.resize(1600,900);
        w.home();w.openYard();
        using K=yard::Kind;using T=yard::Tool;
        for(int i=0;i<yard::count;++i){
            w.yardTab(i);w.yardDo(T::Demo);
            switch(K(i)){
            case K::Chain:w.yardPick(1);w.yardDo(T::MoveFirst);break;
            case K::Stack:w.yardDo(T::Duplicate);break;
            case K::Queue:w.yardDo(T::Shuffle);break;
            case K::Heap:w.yardDo(T::Build);break;
            case K::Telegraph:for(int j=0;j<4;j++)w.yardDo(T::Tick);break;
            case K::Tree:w.yardDo(T::DeleteNode);w.yardDo(T::Scan);break;
            case K::Archive:w.yardDo(T::Store);w.yardPick(2);w.yardView.value=16;w.yardDo(T::Range);break;
            case K::Hash:w.yardView.value=14;w.yardDo(T::Discard);w.yardView.value=28;w.yardDo(T::Find);break;
            case K::Rail:w.yardPick(0);w.yardPick(4);w.yardDo(T::Shortest);break;
            default:break;
            }
            CHECK(w.yardView.error.isEmpty());w.clock+=1000;shot("yard-"+QString::number(i));
        }
    }
static void play(Window&w){
        CHECK(w.overlay==M::Title&&w.completed()==0);
        click(w,A::Book,1);CHECK(exists(w,A::Choose,0)&&!exists(w,A::Choose,1));
        click(w,A::Station,12);CHECK(!exists(w,A::Choose,id(P::Balance)));
        key(w,Qt::Key_7);CHECK(w.overlay==M::Book);
        click(w,A::Close);
        key(w,Qt::Key_Up);CHECK(w.titlePick==5);key(w,Qt::Key_Down);CHECK(w.titlePick==0);
        key(w,Qt::Key_Return);CHECK(w.overlay==M::Story&&w.storyIndex==0);
        key(w,Qt::Key_Space);CHECK(w.storyIndex==1);
        click(w,A::Forward);CHECK(w.overlay==M::None);
        CHECK(w.script().size()==2);
        drag(w,A::Add,int(O::Jump),{1330,448});CHECK(w.script()==w.level().example);
        click(w,A::Param,2);CHECK(w.overlay==M::Argument);
        click(w,A::Option,1);CHECK(w.script()[2].arg==1);
        click(w,A::Undo);CHECK(w.script().back().arg==0);
        click(w,A::Redo);CHECK(w.script().back().arg==1);
        key(w,Qt::Key_Z,Qt::ControlModifier);CHECK(w.script().back().arg==0);
        drag(w,A::Row,1,{1330,324});
        CHECK(w.script()[0].op==O::Out&&w.script()[2].arg==1);
        click(w,A::Undo);CHECK(w.script()==w.level().example);
        drag(w,A::Row,2,{1020,445});CHECK(w.script().size()==2);
        click(w,A::Undo);CHECK(w.script()==w.level().example);
        click(w,A::Delete,0);CHECK(w.script().back().arg==-1);
        click(w,A::Fast);CHECK(w.overlay==M::Failed);
        click(w,A::Retry);click(w,A::Undo);
        click(w,A::Step);CHECK(w.state.hand==3&&w.state.steps==1);
        click(w,A::Step);CHECK(w.state.out==Numbers{3}&&!w.state.hand);
        click(w,A::Back);CHECK(w.state.hand==3&&w.state.out.empty());
        click(w,A::Reset);CHECK(!w.state.steps&&w.script()==w.level().example);
        click(w,A::Speed);CHECK(w.rate==2);
        click(w,A::Play);CHECK(w.playing);click(w,A::Play);CHECK(!w.playing);
        click(w,A::Reset);
        click(w,A::Breakpoint,1);click(w,A::Play);
        advanceTime(w);CHECK(w.stoppedOnLine&&!w.playing&&w.state.pc==1);
        click(w,A::Play);CHECK(w.state.out==Numbers{3});
        click(w,A::Breakpoint,1);CHECK(w.breakLine<0);
        finish(w);CHECK(w.overlay==M::Done&&w.completed()==1&&w.starNow==7);
        click(w,A::Continue);key(w,Qt::Key_T);
        CHECK(w.overlay==M::Log&&w.argPage==2&&w.state.steps==19);
        click(w,A::PrevPage);CHECK(w.argPage==1);
        click(w,A::SeekStep,10);CHECK(w.overlay==M::None&&w.state.steps==10&&w.history.size()==10);
        CHECK(w.state.hand.has_value()&&w.state.out.size()==3&&!w.resolved&&w.record().medals==7);
        click(w,A::Log);key(w,Qt::Key_Left);CHECK(w.argPage==0);
        key(w,Qt::Key_Right);CHECK(w.argPage==1);
        click(w,A::SeekStep,10);CHECK(w.state.steps==10);
        click(w,A::Fast);CHECK(w.overlay==M::Done&&w.state.steps==19&&w.starNow==7);
        click(w,A::Continue);click(w,A::Log);click(w,A::SeekStep,0);
        CHECK(!w.state.steps&&w.history.empty()&&w.record().medals==7);
        key(w,Qt::Key_T);CHECK(w.overlay==M::None);
        click(w,A::Copy);CHECK(w.record().active==1&&w.script()==w.level().example);
        click(w,A::Clear);click(w,A::Blank);CHECK(w.script().empty());
        key(w,Qt::Key_1);CHECK(w.script().size()==1&&w.script()[0].op==O::In);
        click(w,A::Tab,0);CHECK(w.script()==w.level().example);
        key(w,Qt::Key_D,Qt::ControlModifier);CHECK(w.record().active==2&&w.script()==w.level().example);
        click(w,A::Copy);CHECK(w.record().active==2);
        key(w,Qt::Key_Tab);CHECK(w.record().active==0);
        key(w,Qt::Key_Return,Qt::ControlModifier);CHECK(w.overlay==M::Done);
        for(int i=0;i<int(levels().size());i++){
            if(i>0){
                CHECK(w.mission==i);
                if(firstOf(w.level().chapter)==i){
                    CHECK(w.overlay==M::Story);click(w,A::Skip);
                }
                CHECK(w.overlay==M::None);
                answer(w);click(w,A::Fast);completeReview(w);
            }
            CHECK(w.overlay==M::Done&&w.verdict.checked==int(w.level().samples.size()));
            CHECK(w.completed()==i+1);
            if(w.starNow!=7)qWarning("Reference solution misses a bonus on mission %d",i);
            bool end=i==firstOf(w.level().chapter)+countIn(w.level().chapter)-1;
            int ch=w.level().chapter;
            click(w,A::Next);
            if(end){
                CHECK(w.overlay==M::Letter&&w.seals()==ch);
                click(w,A::Forward);
            }
        }
        CHECK(w.overlay==M::Ending&&w.seals()==12&&w.stampsRead==4095);
        for(int i=0;i<4;i++){CHECK(w.storyIndex==i);key(w,Qt::Key_Right);}
        CHECK(w.overlay==M::Credits&&w.seenEnding);click(w,A::Close);CHECK(w.overlay==M::Title);
        // Two missed letters after using the route map must not lose the finale.
        w.stampsRead&=~(1<<3);w.stampsRead&=~(1<<11);w.seenEnding=false;
        click(w,A::Start);CHECK(w.overlay==M::Letter&&w.storyChapter==4);
        click(w,A::Forward);CHECK(w.overlay==M::Letter&&w.storyChapter==12);
        click(w,A::Forward);CHECK(w.overlay==M::Ending&&w.stampsRead==4095);
        click(w,A::Skip);click(w,A::Close);CHECK(w.overlay==M::Title&&w.seenEnding);
        click(w,A::Badge);CHECK(w.overlay==M::Badges&&w.souvenir==0&&w.earned(6));
        click(w,A::Outfit,4);click(w,A::Charm,7);CHECK(w.outfit==4&&w.souvenir==7);key(w,Qt::Key_I);
        click(w,A::Album,3);
        for(int c=1;c<=12;c++){
            click(w,A::Postcard,c);CHECK(w.chapterView==c);click(w,A::Revisit,1);
            CHECK(w.overlay==M::Letter);click(w,A::Forward);CHECK(w.overlay==M::Album);
        }
        click(w,A::Revisit,0);CHECK(w.overlay==M::Story);click(w,A::Skip);CHECK(w.overlay==M::Album);
        click(w,A::Revisit,2);click(w,A::Skip);CHECK(w.overlay==M::Credits);
        click(w,A::Close);CHECK(w.overlay==M::Album);click(w,A::Close);CHECK(w.overlay==M::Title);
        click(w,A::Options,4);
        click(w,A::Volume,3);click(w,A::Volume,11+6);click(w,A::Volume,22+9);
        CHECK(w.musicVolume==3&&w.effectsVolume==6&&w.ambientVolume==9);
        click(w,A::Preference,0);CHECK(w.reduceMotion);
        click(w,A::Preference,1);CHECK(w.traditionalFont);
        click(w,A::Preference,2);CHECK(!w.autoPause);
        click(w,A::Credit);click(w,A::Close);CHECK(w.overlay==M::Options);
        click(w,A::Close);CHECK(w.overlay==M::Title);
        click(w,A::Start);CHECK(w.overlay==M::None&&w.mission==id(P::Balance));
        key(w,Qt::Key_Escape);click(w,A::Guide);
        for(int i=1;i<=4;i++){click(w,A::ManualPage,i);CHECK(w.helpPage==i);}
        click(w,A::Close);CHECK(w.overlay==M::Pause);
        click(w,A::Title);CHECK(w.overlay==M::Title);
    }
#include "interaction_checks.inc"
#include "night_checks.inc"
#include "yard_checks.inc"
    static void run(QString dest){
        Window w("");w.resize(1600,900);w.show();w.ticker.stop();refresh(w);
        if(!dest.isEmpty()){album(w,dest);return;}
        play(w);w.hide();experiments();files();profiles();longSheets();specials();comparison();clinicChecks();orderChecks();yardChecks();
        std::printf("Desktop integration checks: %d\n",checks);
    }
};
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
#ifdef Q_OS_WIN
    if(app.platformName()=="offscreen"){
        for(auto f:{"msyh.ttc","msyhbd.ttc","consola.ttf","consolab.ttf"})
            QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR")+"/Fonts/"+f);
    }
#endif
    post::Harness::run(app.arguments().value(1));
    std::puts("Desktop rendered.");
}
