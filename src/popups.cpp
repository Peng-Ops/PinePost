#include "draw.h"
#include "lessons.h"
#include <algorithm>

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using M=Overlay;
using P=Puzzle;

void Window::basePanel(QPainter& p,R r,const QString& title,const QString& subtitle,bool back){
    frame(p,r,deck,true);
    p.fillRect(R(r.x()+14,r.y()+14,r.width()-28,76),C("#38283e"));
    line(p,{r.x()+14,r.y()+90},{r.right()-14,r.y()+90},C("#7e4840"),3);
    rivet(p,V(r.x()+27,r.y()+49),4);
    pix(p,R(r.x()+50,r.y()+18,r.width()*.55,63),title,32,white,left,2);
    if(!subtitle.isEmpty())txt(p,R(r.center().x(),r.y()+19,r.width()*.5-(back?111:46),63),subtitle,18,warm,right);
    if(back)button(p,{r.right()-77,r.y()+27,47,44},A::Close,G::Close,{},"关闭  ·  Esc");
}
void Window::popup(QPainter&p){
    switch(overlay){
    case M::Checking:reviewMeter(p);break;
    case M::Clinic:clinic(p);break;
    case M::Profiles:profiles(p);break;
    case M::Input:inputBox(p);break;
    case M::Argument:args(p);break;
    case M::Options:settings(p);break;
    case M::Help:manual(p);break;
    case M::Hint:hints(p);break;
    case M::Samples:samples(p);break;
    case M::Log:logbook(p);break;
    case M::Proof:proofPanel(p);break;
    case M::Packet:packet(p);break;
    case M::Compare:trialPanel(p);break;
    case M::Letter:letterScreen(p);break;
    case M::Pause:pauseMenu(p);break;
    case M::Done:case M::Failed:summary(p,overlay==M::Done);break;
    case M::Clear:{
        basePanel(p,{451,277,698,346},"整理程序单",QString("当前程序  %1").arg(QChar('A'+record().active)));
        para(p,{505,396,594,95},"只修改当前这张程序单。你可以用 Ctrl + Z 撤销，也可以先复制到空白程序，保留这一版。",22,white,false,35,left);
        button(p,{502,515,154,59},A::Close,G::Prev,"取消",{});
        button(p,{669,515,225,59},A::Restore,G::Reset,"恢复起稿","换回本关最初的指令",3);
        button(p,{907,515,188,59},A::Blank,G::Bin,"清空","移除本张程序单的所有指令",2);
        break;
    }
    default:break;
    }
}
void Window::summary(QPainter& p,bool ok){
    const auto &l=level();
    if(ok&&onDuty()){receipt(p);return;}
    if(ok&&drill>=0){drillSummary(p);return;}
    if(!ok){
        bool other=wrongBatch>=0;
        QString which=orderId()?expressName(orderId()):custom?"自拟数据":QString("样例  %1 / %2").arg(two((other?wrongBatch:batch)+1)).arg(two(int(l.samples.size())));
        basePanel(p,{386,177,828,548},other?"换一袋信又出错了":"退回检查",which);
        note(p,{435,299,730,201},art.paper);
        QString lineNumber=state.last>=0?QString("第 %1 行    %2").arg(two(state.last+1),def(script()[state.last].op).name):"还没开始";
        QString why=other?QString("当前样例已通过。验收在第 %1 组停下。").arg(wrongBatch+1):lineNumber;
        txt(p,{464,326,670,40},why,22,brown,left);
        line(p,{465,381},{1132,381},C("#cb9556"),2,true);
        para(p,{464,393,664,78},failure,23,ink,true,31,left);
        if(l.puzzle==P::Balance&&!custom&&!onDuty()){
            int i=other?wrongBatch:batch;
            const auto& lesson=training().groups.at(training().labels.at(i));
            txt(p,{440,511,470,58},"初始情形   ·   "+lesson.title,22,cream,left);
            button(p,{914,512,248,53},A::Clinic,G::Chart,"分组诊断",lesson.hint,3);
        }else txt(p,{440,512,722,69},other?"装入这组数据，程序和参数都会保留。":"保留现场后，用左方向键回退，再逐行检查。",20,sky,left);
        button(p,{437,607,183,63},A::Continue,G::Eye,"看现场","保留最后一帧  ·  Esc");
        button(p,{634,607,169,63},A::Hint,G::Bulb,"提示","看看本站的提示",3);
        button(p,{818,607,344,63},other?A::Inspect:A::Retry,G::Reset,other?QString("装入样例 %1").arg(wrongBatch+1):"重置再试","回到初始状态  ·  Enter",1);
        return;
    }
    const auto& info=stop(l.chapter);
    R paper(386,122,828,626);
    note(p,paper,art.paper);
    tag(p,{417,161,159,43},green,white,orderId()?expressName(orderId()):lab?"工坊测试":QString("%1  ·  %2").arg(info.name,where(mission)),18);
    pix(p,{415,212,594,57},orderId()?"加急件送达":lab?"自测通过":firstClear?"投递完成":"再次投递",40,ink,left,3);
    txt(p,{419,278,590,43},orderId()?QString("已送达 %1 / 12 站     挑战过关 %2 / %3").arg(expressStations()).arg(expedites()).arg(levels().size()):lab?"仅检验当前一组数据，不计入主线。":QString("%1 组样例全部通过     最长执行 %2 步").arg(verdict.checked).arg(verdict.maxSteps),21,green,left);
    double t=reduceMotion?1:ease((clock-popupAt)/360.);
    double sz=132+(1-t)*51;
    sprite(p,box(1094,241,sz*.875,sz),art.stamps[l.chapter-1]);
    line(p,{420,341},{1176,341},C("#c4834c"),2,true);
    int cost=lab?workScore(l,state):workScore(l,simulate(l,l.samples.front(),script()));
    QStringList names=lab?QStringList{"运行步数","程序行数",workName()}:QStringList{"全部通过","程序行数",workName()};
    QStringList scores=lab?QStringList{QString::number(state.steps),QString::number(script().size()),QString::number(cost)}:
          QStringList{QString("%1 / %1").arg(verdict.checked),QString("%1  ≤  %2").arg(script().size()).arg(l.parLines),QString("%1  ≤  %2").arg(cost).arg(l.parWork)};
    for(int i=0;i<3;i++){
        double x=543.+256*i;
        bool won=(starNow>>i)&1;
        if(!lab){
            auto u=reduceMotion?1:ease((clock-popupAt-150*i)/230.);
            if(won)star(p,{x,396},(1+.3*std::sin(3.14159*u))*28*u,true);
            else star(p,{x,396},26,false);
            if(!won)scores[i].replace("≤",">");
        }else glyph(p,{x,396},36,i==0?G::Clock:i==1?G::Note:G::Tick,green,3);
        txt(p,box(x,458,232,41),names[i],21,dim);
        txt(p,box(x,497,233,40),scores[i],25,won||lab?green:brown);
        if(i<2)line(p,{x+128,382},{x+128,512},C("#d4a16d"),2,true);
    }
    txt(p,{422,532,750,37},specialUnlock?"获得限定制服「梅子汽水」！按 I 打开行李箱。":lab?"工坊程序和主线彼此独立。":newRank?"晋升为「"+rank()+"」！":"效率挑战以第 1 组为准，各颗星可以分次取得。",19,brown);
    plate(p,{421,588,756,118},4,C("#efce94"));
    sprite(p,{438,600,91,91},art.faces[0]);
    para(p,{549,600,602,90},insight(l.puzzle),20,ink,false,28,left);
    bool last=mission==firstOf(l.chapter)+countIn(l.chapter)-1;
    bool letter=!lab&&last&&!(stampsRead&(1<<(l.chapter-1)));
    QString next=letter?"拆开回信":mission+1==int(levels().size())?(lab?"回到工坊":"查看结局"):"下一项委托";
    button(p,{415,763,210,65},A::Continue,G::Eye,"看现场","留在这里，检查运行结果");
    if(orderId())button(p,{638,763,213,65},A::Packet,G::Mail,"再接一件","打开加急件窗口",3);
    else button(p,{638,763,213,65},A::Retry,G::Reset,lab?"再试一次":"继续优化","保留指令并重置运行",3);
    button(p,{866,763,314,65},A::Next,letter?G::Mail:G::Next,next,"继续  ·  Enter",1);
}

void Window::args(QPainter& p){
    if(targetRow<0||targetRow>=int(script().size()))return;
    auto card=script()[targetRow];auto kind=def(card.op).arg;
    std::vector<std::pair<int,QString>> items;
    auto addOpt=[&](int id,QString name={}){items.emplace_back(id,name.isEmpty()?argument({card.op,id}):name);};
    QString head;
    switch(kind){
    case Arg::Line:
        head="选择跳转行";
        for(int i=0;i<int(script().size());i++)addOpt(i,two(i+1)+"   "+def(script()[i].op).name);
        break;
    case Arg::Node:
        head="选择节点";addOpt(current);
        for(auto& entry:sample().tree.nodes)addOpt(entry.first);
        break;
    case Arg::Edge:
        head="选择线路";
        for(int i=0;i<int(sample().graph.size());i++)addOpt(i,edgeName(sample().graph,i)+"   ·   "+QString::number(sample().graph[i].w));
        break;
    case Arg::Pair:case Arg::Run:case Arg::Link:
        head=kind==Arg::Pair?"选择相邻位置":kind==Arg::Run?(level().puzzle==P::Topo?"选择发车站":level().puzzle==P::Huffman?"选择子树":"选择归并段"):"选择前驱车厢";
        for(int i=0;i<practice::optionCount(level(),sample())+(kind==Arg::Link)-(kind==Arg::Pair);i++)addOpt(i);
        break;
    case Arg::Role:
        head="选择相对位置";
        for(int i=Gap;i<=Distant;i++)addOpt(i);
        break;
    default:return;
    }
    int n=int(items.size()),per=16,cols=kind==Arg::Line?2:n<=6?3:4,rows=(std::min(n,per)+cols-1)/cols;
    int rowH=cols==2?58:78;
    double w=cols==2?846.:780.,h=219.+rows*rowH;
    double x=800-w/2,y=450-h/2;
    basePanel(p,R(x,y,w,h),head,QString("第 %1 行   %2").arg(two(targetRow+1),def(card.op).name));
    double dx=(w-86)/cols;
    for(int j=0;j<per&&j+per*argPage<n;j++){
        auto& [id,name]=items[j+per*argPage];
        R r(x+49+j%cols*dx,y+117+j/cols*rowH,dx-12,rowH-12);
        button(p,r,A::Option,G::More,name,"将参数改为 "+name,id==card.arg?1:0,true,id);
    }
    R footer(x+54,y+h-88,w-108,60);
    if(n>per){
        button(p,{footer.x(),footer.y(),140,49},A::PrevPage,G::Prev,"上一页",{},0,argPage>0);
        button(p,{footer.right()-140,footer.y(),140,49},A::NextPage,G::Next,"下一页",{},0,argPage+1<(n+per-1)/per);
        txt(p,footer,QString("第 %1 / %2 页").arg(argPage+1).arg((n+per-1)/per),20,cream);
    }else{
        QString note=kind==Arg::Role?"以补位点 X 为准，近侄与 X 在同侧。":kind==Arg::Line?"插入或移动指令时，跳转会跟随目标行。":"黄色是当前参数，点选即可替换。";
        txt(p,footer,note,20,sky);
    }
}
void Window::hints(QPainter& p){
    const auto &l=level();
    basePanel(p,{352,122,896,650},"小栗的随车笔记",deskName());
    note(p,{397,240,806,181},art.paper);
    sprite(p,{428,278,113,113},art.faces[stop(l.chapter).speaker]);
    txt(p,{562,269,598,39},custom?"工坊提示":speaker(stop(l.chapter).speaker),21,brown,left);
    para(p,{563,313,604,87},custom?workshopBrief(l,sample()):l.story,22,ink,false,29,left);
    p.fillRect(R(407,457,5,149),teal);
    pix(p,{430,453,740,37},refStage==0?"解题提示":refStage==1?"再想一步":"查看参考程序",24,cream,left);
    QString body=refStage==0?(custom?workshopHint(l,sample()):l.hint):refStage==1?insight(l.puzzle):
        QString("将把一份 %1 行的解法放入当前程序 %2。可以单步观察，也能用 Ctrl + Z 撤销载入。").arg(sampleAnswer().size()).arg(QChar('A'+record().active));
    if(refStage==1&&sample().budget)
        body="车从 A 到 C 可以经 B 走三公里。再找一段直达 E 的路。剩下的材料只需把 D 接到这棵树上。";
    if(refStage==2&&custom)body+=orderId()?"这份解法对应当前加急件。":"这份解法只针对标准样例。";
    para(p,{430,503,737,110},body,22,white,false,34,Qt::AlignLeft);
    for(int i=0;i<3;i++)cut(p,box(436.+27*i,630,18,5),1,i<=refStage?teal:mute);
    button(p,{402,665,192,60},A::Close,G::Prev,"回去试试","关闭  ·  Esc",1);
    if(refStage>0)button(p,{604,665,182,60},A::Reveal,G::Book,"上一页","查看前一页",0,true,refStage-1);
    if(refStage<2)button(p,{907,665,287,60},A::Reveal,refStage==0?G::Bulb:G::Note,refStage==0?"再给点提示":"参考程序…","继续查看提示",3,true,refStage+1);
    else button(p,{882,665,310,60},A::Answer,G::Copy,"载入参考程序","可用撤销恢复原程序",3);
}
void Window::inputBox(QPainter& p){
    basePanel(p,{464,123,672,680},"自拟数据","自由工坊");
    para(p,{522,234,556,86},sampleGuide(level()),20,cream,false,28,left);
    if(editError.isEmpty()){
        glyph(p,{539,649},22,G::Tick,teal);
        txt(p,{560,628,516,44},"格式正确，按 Ctrl + Enter 应用",19,teal,left);
    }else para(p,{523,619,554,68},editError,19,C("#ff9a78"),true,26,left);
    button(p,{522,699,219,58},A::InputReset,G::Reset,"恢复样例","把编辑框替换为当前标准样例");
    button(p,{754,699,118,58},A::Close,G::Prev,"取消","放弃修改  ·  Esc");
    button(p,{885,699,192,58},A::InputUse,G::Tick,"应用","使用当前数据",1,editError.isEmpty());
}
void Window::samples(QPainter& p){
    int n=int(level().samples.size());int pages=(n+19)/20;
    int h=380+std::min(4,(n+4)/5)*77;
    double y=450-h*.5;
    basePanel(p,{379,y,842,double(h)},"选择样例",QString("共 %1 组").arg(n));
    txt(p,{431,y+112,740,51},drill>=0?"练习模式会检查当前范围内的全部样例。":lab?"切换数据会重置现场。工坊只检查你选的这一组。":"演示使用选定的数据。运行成功后，主线还会检查所有样例。",20,sky,left);
    int first=argPage*20;
    for(int k=0;k<20&&first+k<n;k++){
        int i=first+k;
        auto& t=level().samples[i];
        QString name=two(i+1);
        QString tip=sampleText(level(),t).replace('\n',"   /   ");
        if(tip.size()>53)tip=tip.left(50)+"…";
        if(level().puzzle==P::Balance)tip=QString("共 %1 个节点，删除 %2").arg(t.tree.nodes.size()).arg(t.goal);
        button(p,{436.+k%5*148,y+184+k/5*77,133,63},A::ChooseSample,G::More,name,tip,!custom&&i==batch?1:0,true,i);
    }
    if(pages>1){
        button(p,{436,y+h-174,168,53},A::PrevPage,G::Prev,"上一页",{},0,argPage>0);
        button(p,{1006,y+h-174,160,53},A::NextPage,G::Next,"下一页",{},0,argPage+1<pages);
        txt(p,{619,y+h-174,366,53},QString("第 %1 / %2 页").arg(argPage+1).arg(pages),21,cream);
    }else{
        auto index=batch;
        if(hover.action==A::ChooseSample&&hover.id>=0&&hover.id<n)index=hover.id;
        auto data=sampleText(level(),level().samples[index]).replace('\n',"   /   ");
        if(level().tree())data=QString("根 %1   ·   共 %2 个节点").arg(level().samples[index].tree.root).arg(level().samples[index].tree.nodes.size());
        if(data.size()>52)data=data.left(49)+"…";
        plate(p,{437,y+h-179,729,60},4,deep);
        txt(p,{457,y+h-177,689,54},QString("样例 %1     ").arg(two(index+1))+data,21,cream,left);
    }
    if(lab){
        button(p,{437,y+h-93,165,54},A::Lab,G::Pen,"改数据","打开编辑器",3);
        button(p,{616,y+h-93,158,54},A::Packet,G::Mail,"加急件","按编号抽题  ·  G",3);
        if(!record().data.isEmpty()&&!record().usingCustom)button(p,{788,y+h-93,202,54},A::ExampleData,G::Clock,"上次自拟",{},3);
    }
    button(p,{1001,y+h-93,166,54},A::Close,G::Prev,"返回","关闭  ·  Esc");
}
void Window::pauseMenu(QPainter& p){
    basePanel(p,{524,119,552,668},"停靠一下",onDuty()?"站长急令":where(mission));
    txt(p,{551,229,498,51},level().title,24,cream);
    constexpr A actions[]{A::Close,A::Book,A::Options,A::Guide,A::Title,A::Quit};
    constexpr G icons[]{G::Play,G::Pin,G::Settings,G::Help,G::Home,G::Close};
    QStringList captions{"继续值班",onDuty()?"急令簿":"线路图","游戏设置","操作手册","回到标题","保存并退出"};
    for(int j=0;j<6;j++)button(p,{607,298.+j*71,386,57},actions[j],icons[j],captions[j],{},j?0:1);
    txt(p,{550,722,500,38},canSave?"程序与进度自动保存到这台电脑":"本地保存不可用",18,canSave?sky:orange);
}
void Window::settings(QPainter& p){
    basePanel(p,{371,75,858,750},"游戏设置","本地保存");
    constexpr int y=193;
    pix(p,{423,y,223,46},"声音",24,cream,left);
    button(p,{981,y,188,46},A::Sound,sound?G::Sound:G::Mute,sound?"声音开启":"静音",{},sound?3:0);
    const QStringList items{"背景音乐","操作音效","车厢环境","减少动态","界面字体","离开窗口","显示模式"};
    for(int i=0;i<3;i++){
        double cy=287.+55*i;
        int amount=i==0?musicVolume:i==1?effectsVolume:ambientVolume;
        txt(p,box(483,cy,118,40),items[i],21,white,left);
        for(int k=0;k<=10;k++){
            R r(609+k*44,cy-18,38,36);
            bool lit=amount>=k&&sound;int id=i*11+k;
            C color=hot(A::Volume,id)?white:lit?teal:C("#4b506d");
            if(k==0)glyph(p,r.center(),24,G::Mute,amount==0||hot(A::Volume,id)?gold:mute);
            else bevel(p,r,color,lit?white:mute,deep,3,pressed(A::Volume,id));
            add(A::Volume,r.adjusted(-3,-3,3,3),id,QString("%1  %2%").arg(items[i]).arg(k*10));
        }
        txt(p,box(1130,cy,92,44),QString::number(amount*10)+"%",22,sound?cream:mute,right,true,2);
    }
    line(p,{426,451},{1173,451},C("#615063"),3,true);
    QStringList options{reduceMotion?"开启":"关闭",traditionalFont?"常规字体":"像素字体",autoPause?"自动暂停":"继续执行",isFullScreen()?"全屏":"窗口"};
    QStringList info{"静止背景和角色，保留每步结果","小窗口下可切换到常规字体","切换到其他窗口时的行为","F11 随时切换"};
    for(int i=0;i<4;i++){
        double yy=479+i*61;
        txt(p,{425,yy,152,48},items[3+i],21,white,left);
        txt(p,{562,yy,372,48},info[i],17,sky,left,false);
        button(p,{950,yy,220,49},i==3?A::Full:A::Preference,G::Swap,options[i],info[i],3,true,i==3?0:i);
    }
    button(p,{425,741,224,48},A::Credit,G::Book,"制作与鸣谢","查看素材与许可");
    button(p,{988,741,180,48},A::Close,G::Tick,"完成","关闭  ·  Esc",1);
}
void Window::manual(QPainter& p){
    basePanel(p,{278,74,1044,753},"随车手册","F1");
    QStringList pages{"编写程序","调试指令","验收与晋升","自由工坊","夜班特训"};
    for(int i=0;i<pages.size();i++)button(p,{330.+191*i,194,179,54},A::ManualPage,G::More,pages[i],{},helpPage==i?1:0,true,i);
    using Row=std::pair<QString,QString>;
    const std::vector<Row> guide[]={
        {{"点击或拖动","点中间的指令卡，会追加到程序末尾。也可以拖到右边任意两行之间。数字键 1 至 9 可直接加卡。"},
         {"选择参数","点卡片右端改参数。跳转行号可以直接拖到目标行，按住 Ctrl 点击可定位。也可以先点场景中的节点，再加卡。"},
         {"修改顺序","拖动已有指令，跳转会跟随目标。将卡拖回指令匣，或右键单击移除。滚轮可翻看长程序。"},
         {"用键盘改卡","上下键选行，Enter 改参数，Ctrl 加上下键移动，Delete 删除。Ctrl + Z 撤销，Ctrl + Y 重做。"},
         {"试跑对比","Tab 切换程序单，Ctrl + D 复制到空白单。按 F6 对比三张单，点步数可调试该组数据。试跑不发星星。"}},
        {{"运行与暂停","空格或 F5 开始与暂停。速度按钮可在半速至八倍速之间切换。Esc 可暂停或离开菜单。"},
         {"单步与回退","方向键 → 执行一行，← 回退一步。R 将现场复原，程序保留。调整指令后会从头开始。"},
         {"断点","点行号或选中一行后按 F9，在该行执行前停下。再次运行可越过断点。编辑程序会清除断点。"},
         {"快速验收","Ctrl + Enter 直接计算到末尾，跳过断点。样例不符时可载入出错的那一组，逐行重放。"},
         {"行车记录","T 查看记录，点击回到指定步骤。红黑树关按 V 对照两条路径，H 或点小栗看提示。"}},
        {{"一颗星","主线的每组样例都要通过。两个程序即使写法不同，只要最终结果符合要求，就都能通关。"},
         {"另外两颗星","行数和效率分开算，允许多次尝试分别取得。效率用标准样例的第 1 组衡量，结算单会注明指标。"},
         {"结束条件","执行完末行或遇到停止条件即交卷。读空信箱会停机。指令上限为 48 行，每组最多执行 512 步。"},
         {"邮戳与职级","在本站完成全部委托，取得邮戳并拆开回信。收齐 12 枚邮戳，才能打开那封十年前的信。"},
         {"保存与返回","进度与程序会自动保存在本机。按 B 打开线路图，点已到达的站可以重玩。在主界面可重看回信。"}},
        {{"自由选题","从标题或线路图切到自由工坊，直接试玩任何一关。工坊和主线记录互相独立。"},
         {"带去试验","点主线的「试验」进入工坊。本关第一次进工坊时会带入主线程序，之后会沿用你在工坊的草稿。"},
         {"自拟输入","按 E 编辑数据。格式按题目变化，窗口上方有说明。Ctrl + Enter 应用。空数组或空串用英文句点表示。"},
         {"对照样例","点击样例编号可以换回标准数据，再次打开样例列表能找回上次保存的自拟数据。程序不会清空。"},
         {"加急件","G 抽一件新任务，输入四位编号可复现。工坊只检查当前输入，不记主线星星。十二站各送达一件可领限定制服。"}},
        {{"站长急令","标题按 J 选站。每单三段，上一段的结果会带到下一段。首次通过的交接单会保留，重做不改变后续任务。"},
         {"自由沙盒","标题按 S。点结构页签，按数字键或拨盘选数。电报用 A 到 Z，铁路可点站名或按 A 到 E。点操作立即生效。"},
         {"回放现场","每种结构各有一本记录。方向键左右撤销或重做，空格回放。回退后添加新操作会替换后面的记录。"},
         {"黑印修复班","12-08 按 F7 诊断。1 到 6 选组，Ctrl 加组号复盘组内首个错例。分组练习和工坊不发主线星星。"},
         {"值班档案","标题按 P，再按 1 到 3 切换档案。主线、工坊、急令和沙盒均按档案分别自动保存。"}}
    };
    for(int i=0;i<5;i++){
        auto& [name,body]=guide[helpPage][i];
        double y=272+i*95;
        if(i%2==0)cut(p,{327,y,946,89},5,deep);
        pix(p,{348,y+3,184,82},name,24,cream,left);
        para(p,{544,y+10,702,73},body,20,white,false,29,left);
    }
    txt(p,{333,746,935,48},"F11  全屏     ·     Esc  返回     ·     设置里可切换字体与减少动态",18,sky);
}
} // namespace post
