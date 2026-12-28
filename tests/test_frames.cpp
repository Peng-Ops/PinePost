#include "window.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QElapsedTimer>
#include <algorithm>
#include <random>
#include <cstdio>
namespace post {
struct Harness {
    Window w{""};
    QImage frame;
    int rendered=0,problems=0,targets=0,overlaps=0;
    QString dest;
    std::vector<qint64> nanos;
    explicit Harness(QString folder):frame(1280,720,QImage::Format_ARGB32_Premultiplied),dest(folder){
        w.ticker.stop();w.resize(frame.size());
        if(!dest.isEmpty()&&!QDir().mkpath(dest))qFatal("Cannot create inspection folder");
    }
    void issue(const Hit& button,const char* reason){
        if(problems++<8){
            std::fprintf(stderr,"Frame error: %s, mission %s, step %d, action %d, id %d, %.1f/%.1f\n",
                reason,qPrintable(where(w.mission)),w.state.steps,int(button.action),button.id,
                button.box.center().x(),button.box.center().y());
            save("problem-"+QString::number(problems));
        }
    }
    void save(QString name){
        if(!dest.isEmpty()&&!frame.save(QDir(dest).filePath(name+".png")))qFatal("Could not save inspection frame");
    }
    void paint(double elapsed=1,bool inspect=true){
        w.clock+=33;w.elapsed=elapsed*w.duration;
        QElapsedTimer timer;timer.start();
        QPainter p(&frame);p.scale(frame.width()/1600.,frame.height()/900.);
        w.render(p);p.end();nanos.push_back(timer.nsecsElapsed());++rendered;
        if(!inspect)return;
        for(auto& h:w.hits){
            if(h.action==Action::Forward)continue;
            ++targets;
            if(h.box.width()<=0||h.box.height()<=0||!QRectF(-2,-2,1604,904).contains(h.box.center()))issue(h,"out of bounds");
            else if(!(w.hit(h.box.center())==h))issue(h,"obscured center");
            if(h.action==Action::Edge||h.action==Action::YardEdge){
                for(auto& next:w.hits)if(next.action==h.action&&next.id<h.id&&h.box.adjusted(5,4,-5,-4).intersects(next.box.adjusted(5,4,-5,-4)))++overlaps;
            }
        }
    }
    void prepare(int mission,const Sample& sample,const Script& solution){
        w.loadMission(mission,true,false);
        w.custom=sample;w.script()=solution;w.resetMachine();w.scroll=0;
    }
    void checkRun(int mission,const Sample& sample,const Script& program,bool solved){
        prepare(mission,sample,program);paint();
        auto finish=simulate(w.level(),w.sample(),program);
        int mid=finish.steps/2;
        int budget=stepLimit+2;
        while(!w.state.ended){
            if(!budget--||w.script().empty())qFatal("Unexpected non-terminating playback");
            w.doStep();
            if(w.state.steps==mid)paint(.6,false);
        }
        paint();
        if(solved&&!judge(w.level(),w.sample(),w.state).isEmpty())qFatal("Solution did not finish");
    }
    void specialDesks(){
        using T=yard::Tool;using K=yard::Kind;
        w.home();w.openYard();
        auto test=[&](K k){
            w.yardTab(int(k));w.yardDo(T::Clear);paint();
            w.yardDo(T::Demo);paint(.5,false);w.clock+=430;paint();
        };
        for(int i=0;i<yard::count;i++)test(K(i));
        w.yardDo(T::Clear);
        for(int i=0;i<15;i++){
            w.yardView.value=i;w.yardDo(T::AddNode);w.clock+=430;paint();
        }
        save("yard-spine");
        w.yardView.value=2;w.yardDo(T::RotateLeft);w.clock+=430;paint();
        w.yardTab(int(K::Rail));
        for(int i=0;i<5;i++)for(int j=i+1;j<5;j++){
            w.yardView.mark=i;w.yardView.dest=j;w.yardView.value=90+i+j;
            w.yardDo(T::Connect);paint();
        }
        w.yardDo(T::Roads);w.clock+=430;paint();save("yard-complete");
        w.yardTab(int(K::Telegraph));
        for(int i=0;i<3;++i)w.yardDo(T::Text);
        for(int i=0;i<4;++i)w.yardDo(T::Pattern);
        w.yardDo(T::Run);w.clock+=430;paint();save("yard-longest");
        w.yardTab(int(K::Archive));w.yardDo(T::Clear);
        for(int i=0;i<11;i++){w.yardView.value=10+i;w.yardDo(T::Store);}
        w.clock+=430;paint();save("yard-pages");
        w.dismiss();w.openOrders(1);paint();
        for(int i=1;i<=stationCount;i++){
            w.orderView=i;paint();
            for(int part=0;part<legCount;part++){
                w.enterLeg(i,part);paint();w.apply(w.level().example);w.fastForward();
                while(w.overlay==Overlay::Checking)w.updateReview();
                if(w.overlay!=Overlay::Done)qFatal("Bad relay %d/%d",i,part);
                w.clock+=2400;paint();
            }
            w.openOrders(i);
        }
        w.home();w.openProfiles();paint();w.dismiss();
    }
    void stress(){
        std::mt19937 rng(798);
        int mission=0;
        for(auto& level:levels()){
            for(auto& t:level.samples)checkRun(mission,t,level.example,true);
            for(int code:{1,511,7777,9999}){
                auto extra=makeExpress(level,code);
                checkRun(mission,extra.input,extra.solution,true);
                if(code==511)save("end-"+where(mission));
            }
            for(int j=0;j<5;j++){
                auto& t=level.samples[rng()%level.samples.size()];
                auto p=level.example;
                int k=int(rng()%p.size());
                p[k]={level.palette[rng()%level.palette.size()],int(rng()%30)-1};
                checkRun(mission,t,p,false);
            }
            if(level.puzzle==Puzzle::Routes||level.puzzle==Puzzle::Districts){
                Sample t;
                for(int i=0;i<5;i++)for(int j=i+1;j<5;j++)t.graph.push_back({i,j,11+int(rng()%88)});
                for(int i=0;i<60;i++){
                    std::shuffle(t.graph.begin(),t.graph.end(),rng);
                    prepare(mission,t,{});paint();
                    if(i==0)save("dense-"+where(mission));
                }
            }
            if(level.puzzle==Puzzle::Balance){
                const auto& t=level.samples.back();prepare(mission,t,level.example);
                w.doStep();paint();save("tall");w.openProof();paint();save("tall-proof");w.dismiss();
            }
            if(level.puzzle==Puzzle::Pairs||level.puzzle==Puzzle::Merge||level.puzzle==Puzzle::Inorder){
                prepare(mission,level.samples.front(),level.example);
                for(int k=0;k<stepLimit;k++)w.state.out.push_back(k%97);
                paint();save("very-long-"+where(mission));
            }
            w.lab=false;w.changeLevel(mission);
            w.record().scripts={level.example,level.starter,Script{{level.palette[0]}}};
            w.comparePrograms();
            while(w.overlay==Overlay::Checking)w.updateReview();
            for(w.argPage=0;w.argPage*8<w.trialCount();++w.argPage)paint();
            w.dismiss();
            if(level.puzzle==Puzzle::Balance){
                w.loadMission(mission,true,false);w.comparePrograms();paint();save("trials-single");w.dismiss();
            }
            ++mission;
        }
        specialDesks();
        std::sort(nanos.begin(),nanos.end());
        std::printf("Rendered %d frames, %d interactive targets, %d blocked, %d overlapping edge labels. Software draw at 1280x720, median %.2f ms, p95 %.2f ms.\n",
            rendered,targets,problems,overlaps,nanos[nanos.size()/2]*1e-6,nanos[nanos.size()*95/100]*1e-6);
    }
};
}
int main(int argc,char**argv){
    QApplication app(argc,argv);
    if(app.platformName()=="offscreen")for(auto font:{"msyh.ttc","msyhbd.ttc","consola.ttf","consolab.ttf"})
        QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR")+"/Fonts/"+font);
    post::Harness h(app.arguments().value(1));h.stress();return h.problems||h.overlaps?1:0;
}
