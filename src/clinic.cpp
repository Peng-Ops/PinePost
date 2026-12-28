#include "draw.h"
#include <algorithm>
#include <numeric>

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using M=Overlay;

int Window::trialCount()const{
    if(grouped())return int(training().groups[drill].indices.size());
    return oneInput()?1:int(level().samples.size());
}
int Window::standardIndex(int i)const{
    if(grouped())return training().groups[drill].indices.at(i);
    return oneInput()?batch:i;
}
int Window::trialIndex()const{
    if(!grouped())return oneInput()?0:batch;
    const auto& v=training().groups[drill].indices;
    auto it=std::find(v.begin(),v.end(),batch);
    return it==v.end()?0:int(it-v.begin());
}

// Run in short slices on the Qt event loop. The editor and the live machine
// are untouched, and partial results are not published on cancellation.
void Window::beginReview(ReviewRun::Purpose purpose){
    review={};
    review.purpose=purpose;
    review.previous=overlay;
    review.perTab=purpose==ReviewRun::Diagnose?int(level().samples.size()):trialCount();
    review.firstMiss.fill(-1);
    if(purpose==ReviewRun::Compare){
        for(int i=0;i<3;i++)if(!record().scripts[i].empty()){
            review.tabs.push_back(i);
            review.rows[i].cases.reserve(review.perTab);
        }
    }else if(!script().empty())review.tabs.push_back(record().active);
    review.total=int(review.tabs.size())*review.perTab;
    if(review.total>64){setOverlay(M::Checking);return;}
    updateReview();
}
void Window::updateReview(){
    auto& job=review;
    QElapsedTimer budget;budget.start();
    int stopAt=job.total<=64?job.total:std::min(job.total,job.checked+36);
    while(job.checked<stopAt){
        int tab=job.tabs.at(job.checked/job.perTab),i=job.checked%job.perTab;
        int number=job.purpose==ReviewRun::Diagnose?i:standardIndex(i);
        const auto& test=(oneInput()&&job.purpose!=ReviewRun::Diagnose)?sample():level().samples.at(number);
        const auto& code=record().scripts[tab];
        auto scene=simulate(level(),test,code);
        auto issue=judge(level(),test,scene);
        ++job.checked;
        if(job.purpose==ReviewRun::Compare){
            auto& row=job.rows[tab];
            if(!i)row.work=workScore(level(),scene);
            if(issue.isEmpty())++row.count;
            else if(row.firstError<0)row.firstError=i;
            row.total+=scene.steps;
            if(i&&scene.steps>row.cases[row.longest].steps)row.longest=i;
            row.cases.push_back({scene.steps,std::move(issue)});
        }else if(job.purpose==ReviewRun::Grade){
            auto& result=job.result;
            result.maxSteps=std::max(result.maxSteps,scene.steps);
            result.maxWork=std::max(result.maxWork,workScore(level(),scene));
            if(!issue.isEmpty()){
                result.reason=issue;result.index=number;gradeResult(result);return;
            }
            ++result.checked;
        }else{
            int group=training().labels.at(number);
            if(issue.isEmpty())++job.passed[group];
            else if(job.firstMiss[group]<0){
                job.firstMiss[group]=number;
                job.reasons[group]=QString("样例 %1    第 %2 行停下    %3").arg(number+1).arg(two(scene.last+1)).arg(issue);
            }
        }
        if(job.total>64&&budget.elapsed()>=6)break;
    }
    if(job.checked<job.total){update();return;}
    if(job.purpose==ReviewRun::Compare){
        trials=std::move(job.rows);argPage=trialIndex()/8;
        setOverlay(M::Compare);fx(Effect::Page);
    }else if(job.purpose==ReviewRun::Grade){
        job.result.passed=job.total>0;gradeResult(job.result);
    }else{setOverlay(M::Clinic);fx(Effect::Page);}
}
void Window::cancelReview(){
    if(overlay!=M::Checking)return;
    auto back=review.previous;review={};setOverlay(back);
    notify("已取消，现场和成绩保持原样。");
}
void Window::reviewMeter(QPainter& p){
    basePanel(p,{401,262,798,376},review.purpose==ReviewRun::Compare?"正在试跑":review.purpose==ReviewRun::Grade?"正在验收":"检查六种树形",
              QString("%1 / %2").arg(review.checked).arg(review.total),false);
    double ratio=review.checked/double(qMax(1,review.total));
    plate(p,{468,415,664,23},4,deep,mute,2);
    p.fillRect(R(472,419,656*ratio,15),teal);
    sprite(p,{456+632*ratio,368,52,47},art.faces[0]);
    txt(p,{451,453,698,58},"检查时保留当前程序和现场，完成后才记录成绩。",20,sky);
    button(p,{647,532,306,58},A::CancelReview,G::Close,"取消检查","取消  ·  Esc",2);
}
void Window::gradeResult(Verdict result){
    verdict=std::move(result);
    if(verdict.passed){finishDelivery();return;}
    wrongBatch=verdict.index;failure=verdict.reason;fx(Effect::Error);setOverlay(M::Failed);
}
void Window::openClinic(){
    if(level().puzzle==Puzzle::Balance)beginReview(ReviewRun::Diagnose);
}
void Window::study(int id){
    if(overlay!=M::Clinic||id< -1||id>drillCount)return;
    if(id<0){
        drill=-1;setOverlay(M::None);
        notify(lab?"已回到工坊，只检查当前输入。":"已回到主线，验收全部样例。");return;
    }
    drill=id==drillCount&&!lab?-1:id;
    batch=0;
    if(grouped()){
        int first=review.firstMiss[id];
        batch=first>=0?first:training().groups[id].indices.front();
    }
    selected=selectedRow=-1;custom.reset();
    if(lab){
        record().expressCode=0;record().usingCustom=false;record().chosenSample=batch;
    }
    resetMachine();setOverlay(M::None);save();
    if(grouped())announceSample(training().groups[drill].hint);
    else announceSample(lab?"总练习会检查全部 410 组，不计入主线。":"已回到主线，按 Ctrl + Enter 开始总验收。");
}
void Window::traceDrill(int id){
    if(overlay!=M::Clinic||id<0||id>=drillCount||review.firstMiss[id]<0||script().empty())return;
    // Rebuild only this counterexample with full snapshots. The survey of
    // all 410 inputs keeps just the group statistics and the first failure.
    study(id);
    while(!state.ended)recordStep(level(),sample(),script(),state,history);
    resolved=true;failure=judge(level(),sample(),state);seeRow(state.last);
    openLog();
}
void Window::nextDrill(){
    if(!grouped()){openClinic();return;}
    const int next=drill+1;
    review.firstMiss.fill(-1);
    setOverlay(M::Clinic);study(next);
}
void Window::clinic(QPainter& p){
    basePanel(p,{113,39,1374,824},"黑印修复班",QString("12-08   ·   程序 %1   ·   410 组").arg(QChar('A'+record().active)));
    const auto& bank=training();
    const int solved=std::accumulate(review.passed.begin(),review.passed.end(),0);
    note(p,{162,161,1276,101},art.paper,false);
    sprite(p,{187,176,70,70},art.faces[1]);
    bool preview=hover.action==A::TraceDrill&&hover.id>=0&&hover.id<drillCount;
    txt(p,{279,170,904,42},preview?review.reasons[hover.id]:
        "按删除后的初始树形分组。旋转后，同一棵树可能还要处理别的情况。",21,ink,left);
    txt(p,{279,209,936,39},preview?bank.groups[hover.id].hint:
        "点复盘查看组内首个错例的执行记录。点练习从头调试，保留已有程序。",19,brown,left,false);
    pix(p,{1223,171,185,80},QString("%1 / 410").arg(solved),27,green);
    for(int i=0;i<drillCount;++i){
        const auto& group=bank.groups[i];const int n=int(group.indices.size());
        const bool pass=review.passed[i]==n;
        int bad=wrongBatch>=0?wrongBatch:batch;
        bool focus=!custom&&bad>=0&&bad<int(bank.labels.size())&&bank.labels[bad]==i;
        double y=284.+i*71;
        plate(p,{161,y,1278,62},4,focus?C("#443343"):i%2?C("#2c2d47"):deep,focus?brass:deck,2);
        tag(p,{180,y+11,55,39},pass?green:focus?brown:deck,pass?teal:cream,two(i+1),20);
        pix(p,{255,y+3,202,54},group.title,25,pass?teal:white,left,1);
        txt(p,{432,y+4,481,52},group.focus,18,sky,left);
        txt(p,{916,y+1,153,51},QString("%1 / %2").arg(review.passed[i]).arg(n),20,pass?teal:white,right,true,2);
        p.fillRect(R(920,y+48,144,4),C("#454863"));
        p.fillRect(R(920,y+48,144.*review.passed[i]/std::max(n,1),4),teal);
        if(review.firstMiss[i]>=0)
            button(p,{1083,y+7,142,46},A::TraceDrill,G::Eye,QString("复盘 %1").arg(review.firstMiss[i]+1),
                QString("调出首个错例的记录  ·  Ctrl + %1").arg(i+1),0,true,i);
        else txt(p,{1081,y+4,140,52},pass?"已通过":"未试跑",18,pass?teal:sky);
        button(p,{1233,y+7,186,46},A::Study,pass?G::Tick:G::Pen,pass?"再练习":"练习",group.hint,focus?1:3,true,i);
    }
    line(p,{164,719},{1435,719},brass,2,true);
    button(p,{166,751,202,61},A::Close,G::Prev,"保留现场","返回  ·  Esc");
    if(lab)button(p,{386,751,199,61},A::Study,G::Pen,"单组工坊","退出分组练习",0,true,-1);
    txt(p,{596,745,469,70},lab?"工坊练习不改变主线成绩。":"分组练习不发星，主线总验收才发星。",19,sky,right);
    button(p,{1090,751,344,61},A::Study,G::Flag,lab?"练习全部 410 组":"进入主线总验收","装入第 1 组，保留程序",1,true,drillCount);
}
void Window::drillSummary(QPainter& p){
    const bool all=drill==drillCount;
    const QString name=all?"全部树形":training().groups[drill].title;
    note(p,{381,186,838,445},art.paper);
    sprite(p,{1032,234,112,125},art.stamps.back());
    pix(p,{435,236,570,70},name+"  ·  练习通过",35,ink,left,2);
    txt(p,{437,314,570,50},QString("本组通过 %1 / %1     最多旋转 %2 次").arg(verdict.checked).arg(verdict.maxWork),23,green,left);
    line(p,{436,382},{1160,382},brass,2,true);
    para(p,{437,404,712,102},all?"同一份程序已经处理了所有树形。回到主线后仍需要正式验收。":training().groups[drill].hint,24,ink,false,36,left);
    txt(p,{437,528,717,57},"本次只记录练习，程序会带到下一组。",21,brown,left);
    button(p,{389,652,196,62},A::Continue,G::Eye,"看现场",{},0);
    button(p,{599,652,228,62},A::Clinic,G::Chart,"查看各组",{},3);
    button(p,{843,652,364,62},A::Next,G::Next,all?"返回修复班":drill==5?lab?"练习全部 410 组":"进入主线总验收":"练习下一组","继续  ·  Enter",1);
}
} // namespace post
