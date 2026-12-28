#include "draw.h"
#include <algorithm>

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;

// Work on fresh states. A comparison never commits medals, alters a sheet or
// destroys the execution history, even when a trial beats a challenge score.
void Window::comparePrograms(){
    trials={};
    int count=trialCount();
    for(int tab=0;tab<3;tab++){
        const auto& code=record().scripts[tab];
        if(code.empty())continue;
        auto& row=trials[tab];row.cases.reserve(count);
        for(int i=0;i<count;i++){
            const auto& input=lab?sample():level().samples[i];
            auto run=simulate(level(),input,code);
            auto issue=judge(level(),input,run);
            if(!i)row.work=workScore(level(),run);
            if(issue.isEmpty())++row.count;
            else if(row.firstError<0)row.firstError=i;
            row.total+=run.steps;
            if(i&&run.steps>row.cases[row.longest].steps)row.longest=i;
            row.cases.push_back({run.steps,std::move(issue)});
        }
    }
    argPage=lab?0:batch/8;
    setOverlay(Overlay::Compare);fx(Effect::Page);
}
void Window::studyTrial(int tab,int sampleNumber){
    if(tab<0||tab>=3||sampleNumber<0||sampleNumber>=trialCount())return;
    const auto& runs=trials[tab].cases;
    if(!lab&&!runs.empty())batch=sampleNumber;
    switchPaper(tab);
    selected=-1;selectedRow=-1;
    resetMachine();setOverlay(Overlay::None);save();fx(Effect::Tap);
    if(runs.empty())notify(QString("程序 %1 还没有指令。").arg(QChar('A'+tab)));
    else if(!runs.at(sampleNumber).issue.isEmpty())notify(runs.at(sampleNumber).issue,3700);
    else notify(QString("已装入程序 %1。按 → 单步，按空格运行。").arg(QChar('A'+tab)));
}

void Window::trialPanel(QPainter& p){
    const auto& l=level();int n=trialCount(),pages=(n+7)/8;
    QString group=orderId()?expressName(orderId()):custom?"自拟数据":"样例 "+two(batch+1);
    basePanel(p,{141,43,1318,814},"试跑对比",jobTitle(mission)+"     ·     "+(lab?"工坊   "+group:QString("主线   %1 组样例").arg(n)));
    auto letterOf=[](int i){return QString(QChar('A'+i));};
    auto head=[&](double x,double w,QString text){txt(p,{x,151,w,42},text,19,sky,left);};
    head(207,85,"程序");head(300,149,"通过");head(452,129,"行数");
    head(590,204,(lab?QString():"首组 ")+workName());head(800,145,"总步数");
    head(954,196,lab?"本组结果":"首个错误或最慢组");
    for(int k=0;k<3;k++){
        auto& r=trials[k];
        double y=199+k*82;bool active=k==record().active,empty=r.cases.empty();
        bool pass=!empty&&r.count==n;
        plate(p,{188,y,1224,75},6,active?C("#35364e"):deep,active?brass:C("#38374d"),2);
        R ticket=box(232,y+37,49,47);
        cut(p,ticket,4,active?gold:C("#3a465c"));
        txt(p,ticket,letterOf(k),28,active?ink:white,center,true,2);
        auto stat=[&](double x,double w,QString s,C color){txt(p,{x,y+5,w,64},s,24,color,left);};
        if(empty){
            txt(p,{300,y,828,74},"空白程序单，按 Ctrl + D 可把当前程序复制到一张空白单。",19,mute,left);
        }else{
            stat(300,149,QString("%1 / %2").arg(r.count).arg(n),pass?teal:warm);
            auto lines=int(record().scripts[k].size());
            auto challenge=[&](double x,int amount,int par){
                stat(x,130,QString::number(amount),white);
                if(!lab&&pass&&amount<=par)star(p,{x+74,y+37},11,true);
            };
            challenge(452,lines,l.parLines);challenge(590,r.work,l.parWork);
            stat(800,141,QString::number(r.total),white);
            auto i=r.focus();
            QString where=lab?group:QString("第 %1 组").arg(two(i+1));
            glyph(p,{967,y+38},22,pass?G::Tick:G::Close,pass?teal:red,3);
            txt(p,{989,y,170,75},lab?(pass?"通过":"未通过"):where+"   "+QString::number(r.cases[i].steps)+" 步",20,pass?teal:warm,left);
        }
        QString tip=empty?"打开空白程序单":pass?(lab?"回到本组起点":"载入执行步数最多的样例"):r.cases[r.firstError].issue;
        button(p,{1182,y+12,207,49},A::TrialFocus,empty?G::Pen:pass?G::Eye:G::Back,
               empty?"去编写":lab?"单步检查":pass?"看最慢组":"查错",tip,pass?3:empty?0:2,true,k);
    }
    pix(p,{198,454,246,42},"每组执行步数",24,cream,left,1);
    txt(p,{425,454,655,42},lab?"工坊只检查当前输入。选中步数可打开程序。":"点击步数装入对应的程序和样例。红叉表示这组没过。",18,sky,left);
    button(p,{1104,454,61,40},A::PrevPage,G::Prev,{},"上一页  ·  ←",0,argPage>0);
    txt(p,{1167,451,164,47},QString("%1 / %2").arg(argPage+1).arg(pages),20,white,center,true,2);
    button(p,{1333,454,61,40},A::NextPage,G::Next,{},"下一页  ·  →",0,argPage+1<pages);
    plate(p,{188,511,1224,223},6,C("#151b30"),C("#454159"),2);
    int start=argPage*8,end=std::min(start+8,n),most=1;
    for(auto& row:trials)if(!row.cases.empty())for(int i=start;i<end;i++)most=qMax(most,row.cases[i].steps);
    double dx=1094./(end-start);
    txt(p,{198,514,96,40},"程序",17,mute);
    for(int i=start;i<end;i++){
        double x=303.+(i-start)*dx;
        bool current=lab||i==batch;
        txt(p,{x,514,dx,40},lab?group:QString("样例 %1").arg(two(i+1)),17,current?gold:sky);
        if(current)p.fillRect(R(x+dx/2-13,551,26,3),gold);
    }
    for(int k=0;k<3;k++){
        const auto& r=trials[k];bool empty=r.cases.empty();double y=561.+k*55;
        txt(p,{196,y,101,48},letterOf(k),23,k==record().active?gold:sky,center,true,2);
        for(int i=start;i<end;i++){
            R cell(307.+(i-start)*dx,y,dx-8,46);
            int id=i*3+k;
            bool focus=hot(A::TrialCase,id);
            cut(p,cell,4,focus?C("#46506a"):C("#222840"));
            if(empty){txt(p,cell,"—",18,mute);continue;}
            const auto& run=r.cases[i];bool ok=run.issue.isEmpty();
            C tone=ok?teal:red;
            cut(p,{cell.x()+3,y+38,(cell.width()-6)*run.steps/most,4},1,tone);
            QString message=ok?QString("已通过，执行 %1 步。点击装入。").arg(run.steps):run.issue;
            if(lab||n==1){
                txt(p,{cell.x()+19,y+1,122,37},QString("%1 步").arg(run.steps),20,white,left);
                glyph(p,{cell.x()+158,y+20},18,ok?G::Tick:G::Close,tone);
                txt(p,{cell.x()+181,y+1,cell.width()-201,37},message,18,ok?teal:warm,left);
            }else{
                glyph(p,{cell.center().x()-30,y+20},16,ok?G::Tick:G::Close,tone,2.5);
                txt(p,cell.adjusted(17,0,0,-5),QString::number(run.steps),21,focus?gold:white,center,true,2);
            }
            add(A::TrialCase,cell,id,message);
        }
    }
    txt(p,{196,744,971,35},lab?"试跑不记录送达。回到工坊运行或快检，才能交付这件任务。":
        QString("星号标出达标的项目。行数 ≤ %1，首组%2 ≤ %3。只有正式运行或快检才会记录成绩。").arg(l.parLines).arg(workName()).arg(l.parWork),18,cream,left);
    txt(p,{196,781,961,34},"横条越长，执行步数越多。按 A、B、C 查看对应程序，按 F6 返回原现场。",17,sky,left);
    button(p,{1186,762,211,53},A::Close,G::Prev,"返回现场","返回  ·  F6 或 Esc",1);
}
} // namespace post
