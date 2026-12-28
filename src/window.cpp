#include "draw.h"
#include "effects.h"
#include <QApplication>
#include <QScreen>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QClipboard>
#include <QRandomGenerator>
#include <QScrollBar>
#include <algorithm>
namespace post {
using namespace layout;
using namespace paint;
using A=Action;
using M=Overlay;
using O=Op;
using P=Puzzle;
namespace {
constexpr double speeds[]{.5,1,2,4,8};
}
Window::Window(const QString& path,QWidget* parent):QWidget(parent),firstFile(path),saveFile(path){
    setWindowTitle("松果邮局  ·  最后一班邮车");setWindowIcon(QIcon(QPixmap::fromImage(px::icon())));
    setMinimumSize(896,504);setAttribute(Qt::WA_OpaquePaintEvent);setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);
    selectProfile(-1);
    editor=new QPlainTextEdit(this);editor->hide();editor->installEventFilter(this);
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor->setStyleSheet("QPlainTextEdit {background:#11192b;color:#ffdeb0;border:3px solid #485673;padding:10px;selection-background-color:#ac562d;} QScrollBar:vertical{width:14px;background:#192237;} QScrollBar::handle:vertical{background:#da9255;min-height:28px;}");
    QObject::connect(editor,&QPlainTextEdit::textChanged,this,[this]{validateEditor();});
    if(!saveFile.isEmpty()&&QApplication::platformName()!="offscreen")audio=std::make_unique<Soundscape>();
    paint::systemType=traditionalFont;
    overlay=M::Title;syncAudio();timer.start();ticker.setTimerType(Qt::PreciseTimer);
    connect(&ticker,&QTimer::timeout,this,&Window::tick);ticker.start(16);
}
Window::~Window(){ticker.stop();save();}
QSize Window::sizeHint()const{
    auto a=QGuiApplication::primaryScreen()->availableGeometry().size();
    return QSize(W,H).scaled(qMax(896,int(a.width()*.94)),qMax(504,int(a.height()*.91)),Qt::KeepAspectRatio);
}
void Window::restoreDisplay(){if(fullScreenChoice)showFullScreen();else showNormal();}
void Window::syncAudio(){
    if(!audio)return;
    bool home=overlay==M::Title||overlay==M::Profiles||((overlay==M::Options||overlay==M::Credits||overlay==M::Help||overlay==M::Badges||overlay==M::Album)&&originScreen==M::Title);
    int ch=overlay==M::Orders?orderView:overlay==M::Story?storyChapter:onDuty()?relayStation:level().chapter;
    if(overlay==M::Yard||overlay==M::YardClear){
        // Match each experiment to its chapter, independent of the last save.
        constexpr std::array<int,yard::count> stops{3,3,2,4,8,7,10,11,12};
        ch=stops.at(int(experiments.kind));
    }
    bool epilogue=overlay==M::Credits&&seenEnding&&(storyReplay||creditParent==M::Title);
    int track=epilogue||overlay==M::Ending?3:home?0:ch<=3?1:ch<=8?2:3;
    audio->set(track,sound?musicVolume:0,sound?effectsVolume:0,sound?ambientVolume:0,!home&&!epilogue&&overlay!=M::Ending,!home&&!epilogue&&(ch==4||ch==8));
}
void Window::fx(Effect e)const{if(sound&&audio)audio->trigger(e);}
int Window::completed()const{return int(std::count_if(progress.begin(),progress.end(),[](auto&e){return e.medals&1;}));}
int Window::front()const{
    for(int i=0;i<int(progress.size());i++)if(!(progress[i].medals&1))return i;
    return int(progress.size())-1;
}
int Window::clearedAt(int ch)const{
    int n=0;for(int i=firstOf(ch),j=0;j<countIn(ch);++j,++i)n+=(progress[i].medals&1);
    return n;
}
int Window::stars()const{
    int n=0;for(auto &s:progress)for(int j:{1,2,4})n+=!!(s.medals&j);return n;
}
int Window::seals()const{
    int n=0;for(int ch=1;ch<=12;ch++)if(clearedAt(ch)==countIn(ch))++n;return n;
}
QString Window::rank()const{
    int n=seals();
    return n==12?"夜邮接班人":n>=10?"专线主管":n>=7?"领班邮差":n>=4?"巡回邮差":n>=1?"正式邮差":"见习邮差";
}
void Window::notify(const QString& text,int ms){toast=text;toastEnd=clock+ms;update();}
void Window::setOverlay(M m){
    overlay=m;popupAt=clock;if(m!=M::None)playing=false;
    if(editor&&m!=M::Input&&editor->isVisible()){editor->hide();setFocus();}
    if(m==M::Hint)refStage=0;
    if(m==M::Help)helpPage=0;
    down={};dragging=false;hover={};toastEnd=0;hits.clear();
    syncAudio();update();
}
void Window::changeLevel(int m){
    if(m<0||m>=int(progress.size()))return;
    drill=-1;review={};
    assignment.reset();
    seat(m);
}
void Window::seat(int m){
    mission=m;batch=0;custom.reset();selected=-1;scroll=0;selectedRow=-1;breakLine=-1;undo.clear();redo.clear();
    otherPapers={};
    chapterView=level().chapter;enteredAt=clock;
    if(onDuty()){
        if(!record().visited)record().scripts[0]=level().starter;
    }else if(lab){
        lastLab=mission;
        batch=record().chosenSample;
        if(record().expressCode){
            auto parcel=makeExpress(level(),record().expressCode);
            if(parcel.code)custom=std::move(parcel.input);
            else record().expressCode=0;
        }else if(record().usingCustom&&!record().data.isEmpty()){
            Sample s;if(decodeSample(level(),record().data,s).isEmpty())custom=s;
        }
    }else lastCampaign=mission;
    record().visited=true;resetMachine();setOverlay(M::None);
    if(!canSave)notify("保存不可用，原存档仍保留在本机。",4200);
    save();
}
void Window::loadMission(int m,bool free,bool cutscene){
    if(m<0||m>=int(progress.size())||(!free&&m>front()))return;
    int ch=levels()[m].chapter;
    bool fresh=!free&&cutscene&&!progress[m].visited&&firstOf(ch)==m;
    lab=free;changeLevel(m);
    if(fresh){storyChapter=ch;storyReplay=false;storyIndex=0;setOverlay(M::Story);fx(Effect::Whistle);}
}
void Window::openBook(bool free){
    if(overlay!=M::Book)mapParent=overlay==M::Title?M::Title:M::None;
    bookTab=free?1:0;
    chapterView=levels()[free?lastLab:lastCampaign].chapter;
    setOverlay(M::Book);
}
void Window::home(){
    if(onDuty()){
        assignment.reset();mission=lastCampaign;batch=0;custom.reset();selected=selectedRow=breakLine=-1;
        drill=-1;scroll=0;resetMachine();
    }
    titlePick=0;setOverlay(M::Title);save();
}
void Window::resumeRoute(){
    storyReplay=false;resumeAfterLetter=false;
    // A player may have closed the window on a station's last results slip.
    // Deliver any pending letters without moving their resume point backwards.
    for(int ch=1;ch<=12;++ch){
        if(!(stampsRead&(1<<(ch-1)))&&clearedAt(ch)==countIn(ch)){
            storyChapter=ch;resumeAfterLetter=true;
            lab=false;setOverlay(M::Letter);return;
        }
    }
    if(completed()==int(progress.size())&&!seenEnding){storyIndex=0;setOverlay(M::Ending);}
    else loadMission(progress[lastCampaign].medals&1?front():lastCampaign,false);
}
void Window::nextStop(){
    if(!lab&&mission==int(levels().size())-1&&completed()==int(levels().size())){
        storyIndex=0;storyReplay=false;setOverlay(M::Ending);return;
    }
    if(mission+1>=int(progress.size()))openBook(lab);
    else loadMission(mission+1,lab);
}
void Window::storyAdvance(bool skip){
    if(overlay==M::Story){
        if(!skip&&storyIndex==0){++storyIndex;popupAt=clock;fx(Effect::Page);update();return;}
        if(storyReplay)setOverlay(M::Album);
        else{setOverlay(M::None);enteredAt=clock;}
    }else if(overlay==M::Ending){
        if(!skip&&storyIndex<3){++storyIndex;popupAt=clock;fx(Effect::Page);update();return;}
        seenEnding=true;save();creditParent=M::Title;setOverlay(M::Credits);
    }else if(overlay==M::Letter){
        stampsRead|=1<<(storyChapter-1);save();
        if(storyReplay)setOverlay(M::Album);
        else if(resumeAfterLetter)resumeRoute();
        else nextStop();
    }
}
void Window::dismiss(){
    switch(overlay){
    case M::Title:return;
    case M::Profiles:setOverlay(M::Title);break;
    case M::Checking:cancelReview();break;
    case M::None:if(playing){playing=false;return;}setOverlay(M::Pause);break;
    case M::YardClear:setOverlay(M::Yard);break;
    case M::Yard:
        if(yardView.playing){yardView.playing=false;save();update();break;}
        save();setOverlay(yardView.back);break;
    case M::Orders:if(orderBack==M::Title)home();else setOverlay(orderBack);break;
    case M::Book:setOverlay(mapParent);break;
    case M::Letter:case M::Story:case M::Ending:storyAdvance(true);break;
    case M::Credits:
        if(storyReplay)setOverlay(M::Album);else setOverlay(creditParent);
        break;
    case M::Help:case M::Options:case M::Album:case M::Badges:setOverlay(originScreen);break;
    default:setOverlay(M::None);break;
    }
}
void Window::resetMachine() {
    playing=false;stoppedOnLine=false;resolved=false;duration=0;elapsed=0;
    state=start(level(),sample());
    history.clear();verdict={};wrongBatch=-1;failure.clear();
    toastEnd=0;
    update();
}
void Window::apply(const Script &p,int row) {
    if(p==script())return;
    if(undo.size()>=120)undo.erase(undo.begin());
    undo.push_back({script(),scroll}); redo.clear();breakLine=-1;script()=p;
    selectedRow=row;
    resetMachine();seeRow(row);save();fx(Effect::Paper);
}
void Window::undoEdit(bool forward) {
    auto &from=forward?redo:undo;
    if(from.empty())return;
    (forward?undo:redo).push_back({script(),scroll});
    scroll=from.back().top;
    breakLine=-1;script()=std::move(from.back().code);from.pop_back();selectedRow=-1;
    resetMachine();seeRow(-1);save();fx(Effect::Paper);
}
void Window::switchPaper(int tab){
    auto& rec=record();
    if(tab<0||tab>2||tab==rec.active)return;
    otherPapers[rec.active]={std::move(undo),std::move(redo),scroll,breakLine,selectedRow};
    rec.active=tab;
    auto& next=otherPapers[tab];
    undo=std::move(next.undo);redo=std::move(next.redo);
    scroll=next.scroll;breakLine=next.breakLine;selectedRow=next.selectedRow;selected=-1;
    resetMachine();seeRow(-1);
}
bool Window::lineParameter(const Hit& hit)const{
    return hit.action==A::Param&&hit.id>=0&&hit.id<int(script().size())&&def(script()[hit.id].op).arg==Arg::Line;
}
int Window::jumpTarget(QPointF pos)const{
    if(pos.x()<page+11||pos.x()>=page+pageW-11||pos.y()<first-3||pos.y()>=first+pitch*visible-3)return -1;
    int k=scroll+int((pos.y()-first+3)/pitch);
    return k>=int(script().size())?-1:k;
}
void Window::seeRow(int row) {
    int maxScroll=qMax(0,int(script().size())+1-visible);
    if(row>=0) {
        if(row<scroll)scroll=row;
        if(row>=scroll+visible-1)scroll=row-visible+2;
    }
    scroll=std::clamp(scroll,0,maxScroll);
}
int Window::slotAt(double y) const {
    return std::clamp(scroll+qRound((y-first)/pitch),0,int(script().size()));
}
Card Window::newCard(Op op) const {
    Card c{op};const auto type=def(op).arg;
    if(type==Arg::Line)c.arg=0;
    if(type==Arg::Node && !level().fixedCursor()) {
        c.arg=selected>=0?selected:(op==O::Pick?sample().tree.root:current);
    }
    if(type==Arg::Pair||type==Arg::Edge||type==Arg::Link||type==Arg::Run)c.arg=qMax(0,selected);
    if(type==Arg::Role)c.arg=Gap;
    return c;
}
QString Window::argument(Card c) const {
    switch (def(c.op).arg) {
    case Arg::Line: return c.arg<0 || c.arg>=int(script().size()) ? QString("?") : two(c.arg+1);
    case Arg::Node:return c.arg<0 ? QString("游标") : QString::number(c.arg);
    case Arg::Edge:return edgeName(sample().graph,c.arg);
    case Arg::Pair:return QString("%1–%2").arg(c.arg+1).arg(c.arg+2);
    case Arg::Link:return c.arg==0?"车头":QString::number(c.arg);
    case Arg::Run:return QString(level().puzzle==P::Topo?"站 %1":level().puzzle==P::Huffman?"树 %1":"段 %1").arg(c.arg+1);
    case Arg::Role:return roleName(c.arg);
    default:return {};
    }
}
void Window::announceSample(const QString& fallback){
    for(int row=0;row<int(script().size());++row){
        auto msg=argumentIssue(level(),sample(),int(script().size()),script()[row]);
        if(!msg.isEmpty()){
            seeRow(row);
            notify(QString("第 %1 行   ").arg(two(row+1))+msg+"点击红色参数重选。",3900);return;
        }
    }
    notify(fallback,2000);
}
void Window::addCard(Op op,int at) {
    if(int(script().size())>=maxLines){notify("一张程序单最多写 48 行。");return;}
    Script p=script();Card c=newCard(op);
    insertCard(p,at,c);
    apply(p,at);selectedRow=-1;
    auto kind=def(op).arg;
    if(kind==Arg::Role||((kind==Arg::Edge||kind==Arg::Pair||kind==Arg::Link||kind==Arg::Run||op==O::Pick)&&selected<0))
        editArg(at);
}
void Window::remove(int row) {
    Script p=script();removeCard(p,row);apply(p,qMin(row,int(p.size())-1));selectedRow=-1;
}
void Window::editArg(int row){
    if(row<0 || row>=int(script().size())) return;
    auto a=def(script()[row].op).arg;
    if(a==Arg::None || (a==Arg::Node && level().fixedCursor()))return;
    targetRow=row;argPage=0;
    if(a==Arg::Line)argPage=std::clamp(script()[row].arg,0,int(script().size())-1)/16;
    setOverlay(M::Argument);
}
void Window::chooseArg(int arg){
    if(targetRow>=0 && targetRow<int(script().size())){
        auto p=script();p[targetRow].arg=arg;apply(p,targetRow);selectedRow=-1;
    }
    setOverlay(M::None);
}
double Window::mix() const {return duration>0 ? clamp(elapsed/duration) : 1;}

QPointF Window::local(const QPointF &pos) const{
    qreal k=qMin(width()/double(W),height()/double(H));
    return (pos-V(width()*.5,height()*.5))/k+V(W*.5,H*.5);
}
Hit Window::hit(QPointF pos) const{
    for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->box.contains(pos))return *it;
    return {};
}
bool Window::hot(Action a,int i) const{return hover.action==a && hover.id==i && !dragging;}
bool Window::pressed(Action a,int i) const{return hot(a,i) && down.action==a && down.id==i;}
void Window::add(Action a,const QRectF &r,int id,const QString &tip) {
    if(a==A::None)return;
    hits.push_back({a,id,r,tip});
}
void Window::tick(){
    clock=timer.elapsed();
    qint64 delta=std::clamp<qint64>(clock-lastTick,0,120);
    lastTick=clock;
    pulse(delta);
}
void Window::pulse(qint64 delta){
    if(overlay==M::Checking){updateReview();return;}
    if(overlay==M::Yard&&yardView.playing&&clock>=yardView.nextAt)
        yardSeek(experiments.current().pos+1,true);
    if(dragging && clock-lastScroll>175 && mouse.x()>=page) {
        int n=scroll;
        if(mouse.y()<first+25)--n;
        if(mouse.y()>first+pitch*visible-30)++n;
        scroll=std::clamp(n,0,qMax(0,int(script().size())+1-visible));
        dragSlot=slotAt(mouse.y());
        lastScroll=clock;
    }
    if(overlay==M::None && !dragging){
        elapsed+=delta*speeds[rate];
        if(elapsed>=duration && !resolved && state.ended)evaluate();
        else if(playing && (duration==0 || elapsed>=duration)){
            if(breakLine==state.pc&&!stoppedOnLine){
                playing=false;stoppedOnLine=true;seeRow(breakLine);fx(Effect::Brake);
                notify("断点   已停在第 "+two(breakLine+1)+" 行前");
            }else doStep();
        }
    }
    bool inMotion=playing || dragging || (overlay==M::Yard&&(yardView.playing||clock-yardView.movedAt<420)) || (overlay==M::None && duration>0 && elapsed<=duration+150) ||
        (overlay==M::Done && clock-popupAt<660);
    // Keep the changing scene responsive without redrawing a stationary desk at 30 fps.
    int deadline=inMotion?0:!isActiveWindow()?240:reduceMotion?160:32;
    if(!isMinimized() && isVisible() && clock-lastDraw>=deadline){lastDraw=clock;update();}
}
void Window::doStep(){
    if(script().empty()){notify("点一下指令，或拖到右边开始写程序。");playing=false;return;}
    if(state.ended){if(!resolved){evaluate();return;}resetMachine();}
    stoppedOnLine=false;
    if(state.steps==0)selected=-1;
    recordStep(level(),sample(),script(),state,history);
    elapsed=0;duration=510;
    if(state.last>=0){
        const auto op=script()[state.last].op;
        if(def(op).arg==Arg::Line)duration=365;
        if(op==O::In || op==O::Out || op==O::ReadA || op==O::ReadB || op==O::ReadC)duration=735;
        if(op==O::RotateL || op==O::RotateR || op==O::TurnParent || op==O::TurnSibling)duration=1000;
        if(op==O::Out || op==O::Add || op==O::AddPicked)fx(Effect::Post);
        else if(op==O::In || op==O::ReadA || op==O::ReadB || op==O::ReadC || op==O::Pop)fx(Effect::Paper);
        else if(op==O::Red||op==O::Black||op==O::PaintDark||op==O::PaintLight||op==O::Yes||op==O::No)fx(Effect::Ink);
        else if(def(op).arg!=Arg::Line)fx(Effect::Tap);
    }
    if(state.ended) {playing=false;duration=qMax(695,duration);}
    selectedRow=-1;seeRow(state.last);update();
}
void Window::goBack(){
    playing=false;
    if(history.empty())return;
    rewindTo(state.steps-1,state,history);resolved=false;duration=0;elapsed=0;
    stoppedOnLine=false;verdict={};wrongBatch=-1;failure.clear();seeRow(state.last);fx(Effect::Tap);update();
}
void Window::togglePlay(){
    if(script().empty()){notify("从中间的指令盒取一张卡开始吧。");return;}
    if(playing){playing=false;update();return;}
    if(state.ended){if(!resolved){evaluate();return;}resetMachine();}
    playing=true;selectedRow=-1;
    if(duration==0||elapsed>=duration||stoppedOnLine){
        if(breakLine==state.pc&&!stoppedOnLine){playing=false;stoppedOnLine=true;seeRow(breakLine);notify("已到断点，再运行即可越过。");}
        else doStep();
    }
}

void Window::fastForward(){
    if(script().empty()){notify("请先放入指令。");return;}
    if(state.ended&&resolved)resetMachine();
    playing=false;
    while(!state.ended)recordStep(level(),sample(),script(),state,history);
    elapsed=duration=0;seeRow(state.last);evaluate();update();
}
void Window::evaluate(){
    playing=false;resolved=true;
    QString err=judge(level(),sample(),state);
    if(!err.isEmpty()){
        failure=err;fx(Effect::Error);setOverlay(M::Failed);return;
    }
    if(oneInput()){verdict.passed=true;verdict.checked=1;finishDelivery();}
    else beginReview(ReviewRun::Grade);
}
void Window::finishDelivery(){
    if(onDuty()){deliverLeg();return;}
    if(drill>=0){fx(Effect::Win);setOverlay(M::Done);return;}
    newRank=firstClear=specialUnlock=false;starNow=0;
    if(orderId()){
        int earlier=expressStations();
        record().delivered=orderId();
        specialUnlock=earlier<12&&expressStations()==12;
        save();
    }
    if(!lab){
        auto& rec=record();auto formerRank=rank();
        const auto firstRun=simulate(level(),level().samples.front(),script());
        int n=int(script().size()),cost=workScore(level(),firstRun);
        starNow=1|(n<=level().parLines?2:0)|(cost<=level().parWork?4:0);
        firstClear=!(rec.medals&1);rec.medals|=starNow;
        if(!rec.lines||rec.lines>n)rec.lines=n;
        if(!rec.time||rec.time>firstRun.steps)rec.time=firstRun.steps;
        if(rec.cost<0||cost<rec.cost)rec.cost=cost;
        newRank=formerRank!=rank();
        if(firstClear&&seals()==1&&clearedAt(level().chapter)==countIn(level().chapter)&&souvenir<0)souvenir=level().chapter-1;
        save();
    }
    fx(Effect::Win);setOverlay(M::Done);
}
QString Window::workName()const{return post::metric(level());}
QString Window::goalText()const{return targetOf(level(),sample());}
QString Window::speech()const{
    if(!failure.isEmpty())return failure;
    if(resolved&&verdict.passed&&onDuty())return "本段交接成功。";
    if(resolved&&verdict.passed&&drill>=0)return "练习范围内全部通过。";
    if(resolved&&verdict.passed)return lab?"这组数据通过了。":"全部验收通过。";
    if(stoppedOnLine)return "停在第 "+two(breakLine+1)+" 行之前";
    if(state.steps&&!state.message.isEmpty())return state.message;
    if(level().puzzle==P::Delivery){
        if(script().empty())return "先拿一张「收信」，再放「寄出」。";
        if(script()==level().starter)return prompt(level().puzzle);
        if(script().size()==1)return "把「寄出」接在收信后面。";
        return "拉下运行开关试试看。";
    }
    return prompt(level().puzzle);
}
void Window::showEditor(){
    if(!lab)return;
    setOverlay(M::Input);editor->setPlainText(sampleText(level(),sample()));
    placeEditor();editor->show();editor->setFocus();validateEditor();
}
void Window::validateEditor(){
    if(overlay!=M::Input)return;
    Sample test;editError=decodeSample(level(),editor->toPlainText(),test);update();
}
void Window::placeEditor(){
    if(!editor)return;
    double k=qMin(width()/double(W),height()/double(H));
    auto pos=V(width()/2.,height()/2.)+V(523-800,330-450)*k;
    editor->setGeometry(qRound(pos.x()),qRound(pos.y()),qRound(554*k),qRound(282*k));
    editor->setFont(paint::font(qMax(14,qRound(23*k)),true,2));
}
void Window::resizeEvent(QResizeEvent* e){placeEditor();QWidget::resizeEvent(e);}
bool Window::eventFilter(QObject* obj,QEvent* e){
    if(obj==editor&&e->type()==QEvent::KeyPress){
        auto key=static_cast<QKeyEvent*>(e);
        if(key->key()==Qt::Key_Escape){dismiss();return true;}
        if((key->key()==Qt::Key_Enter||key->key()==Qt::Key_Return)&&key->modifiers()&Qt::ControlModifier){
            activate({A::InputUse,0,{},{}});return true;
        }
    }
    return QWidget::eventFilter(obj,e);
}
void Window::activate(const Hit& h){
    const int id=h.id;
    switch(h.action){
    case A::Profiles:openProfiles();return;
    case A::SelectProfile:selectProfile(id);return;
    case A::Title:home();break;
    case A::Quit:save();close();return;
    case A::Start:resumeRoute();break;
    case A::Yard:openYard();return;
    case A::YardTab:yardTab(id);return;
    case A::YardMove:yardDo(yard::Tool(id));return;
    case A::YardPick:yardPick(id);return;
    case A::YardDial:yardChange(id);return;
    case A::YardEdge:{
        auto e=experiments.current().board.graph.at(id);
        yardView.mark=e.a;yardView.dest=e.b;yardView.value=e.w;yardView.retype=true;
        yardView.playing=false;yardView.error.clear();break;
    }
    case A::YardPlay:yardPlay();return;
    case A::YardSpeed:yardView.speed=yardView.speed%3+1;break;
    case A::YardSeek:yardSeek(id);return;
    case A::YardBack:yardSeek(experiments.current().pos-1);return;
    case A::YardStep:yardSeek(experiments.current().pos+1);return;
    case A::YardPage:yardView.page=std::clamp(yardView.page+id,0,std::max(0,(int(experiments.current().moves.size())-1)/10));break;
    case A::YardReset:yardView.playing=false;setOverlay(M::YardClear);break;
    case A::YardNew:
        if(overlay!=M::YardClear)return;
        experiments.current()={};experiments.current().board=yard::blank(experiments.kind);
        setOverlay(M::Yard);yardTab(int(experiments.kind));return;
    case A::Orders:openOrders(overlay==M::Book?chapterView:onDuty()?relayStation:0);return;
    case A::SelectOrder:orderView=id;syncAudio();fx(Effect::Page);update();return;
    case A::Leg:enterLeg(orderView,id);return;
    case A::NextOrder:orderView=orderView%stationCount+1;syncAudio();save();update();return;
    case A::Clinic:openClinic();return;
    case A::Study:study(id);return;
    case A::TraceDrill:traceDrill(id);return;
    case A::CancelReview:cancelReview();return;
    case A::Compare:comparePrograms();return;
    case A::TrialCase:studyTrial(id%3,id/3);return;
    case A::TrialFocus:studyTrial(id,trials.at(id).focus());return;
    case A::Log:openLog();break;
    case A::SeekStep:seekHistory(id);return;
    case A::Packet:if(lab)showPacket();break;
    case A::PacketDigit:packetDial=id;break;
    case A::PacketChange:packetDial=id/2;turnDial(id%2?-1:1,true);break;
    case A::PacketRecall:previewPacket(record().delivered);packetDial=0;break;
    case A::PacketRoll:{
        int next=QRandomGenerator::global()->bounded(1,10000);
        if(next==packetPreview.code)next=next%9999+1;
        previewPacket(next);packetDial=0;break;
    }
    case A::PacketLoad:signPacket();return;
    case A::Proof:case A::ProofExtreme:openProof();break;
    case A::ProofSlot:proofSlot=id;break;
    case A::ProofChange:proofSlot=id/2;changeProof(id%2?1:-1);break;
    case A::ProofLeaf:
        proofPath[proofSlot]=id;proofSlot=1-proofSlot;break;
    case A::Book:
        if(onDuty())openOrders(relayStation);
        else openBook(overlay==M::Title?false:lab);
        break;
    case A::ToLab:
        if(overlay==M::Title||overlay==M::Pause)openBook(true);
        else{
            auto p=script();int m=mission;bool fresh=!bench.at(m).visited;loadMission(m,true,false);
            if(fresh&&script()==level().starter&&p!=script()&&!p.empty())apply(p);
            showEditor();
        }
        break;
    case A::Badge:originScreen=overlay;setOverlay(M::Badges);break;
    case A::Options:originScreen=overlay;setOverlay(M::Options);break;
    case A::Guide:originScreen=overlay;setOverlay(M::Help);break;
    case A::Album:originScreen=overlay;chapterView=std::clamp(seals(),1,12);setOverlay(M::Album);break;
    case A::Credit:storyReplay=false;creditParent=overlay;setOverlay(M::Credits);break;
    case A::Revisit:
        storyChapter=chapterView;storyReplay=true;storyIndex=0;
        setOverlay(id==0?M::Story:id==1?M::Letter:M::Ending);break;
    case A::Postcard:chapterView=id;break;
    case A::Outfit:
        if(earned(id)){wear(id);save();fx(Effect::Paper);update();return;}
        notify("领到对应职级后即可换装。");break;
    case A::Charm:
        if(id>=0&&id<12&&clearedAt(id+1)==countIn(id+1)){
            souvenir=souvenir==id?-1:id;save();fx(Effect::Ink);update();return;
        }
        notify("在这一站完成全部委托，就可以收到纪念物。");break;
    case A::Forward:case A::Skip:storyAdvance(h.action==A::Skip);break;
    case A::Station:chapterView=id;fx(Effect::Page);update();return;
    case A::NextStop:chapterView=std::clamp(chapterView+id,1,12);break;
    case A::ManualPage:helpPage=id;break;
    case A::Preference:
        if(id==0)reduceMotion=!reduceMotion;
        if(id==1){traditionalFont=!traditionalFont;systemType=traditionalFont;}
        if(id==2)autoPause=!autoPause;
        save();break;
    case A::Volume:{
        int* amount=id/11==0?&musicVolume:id/11==1?&effectsVolume:&ambientVolume;
        *amount=id%11;if(*amount>0)sound=true;
        syncAudio();save();break;
    }
    case A::Sound:sound=!sound;syncAudio();save();break;
    case A::Full:
        if(isFullScreen()){showNormal();fullScreenChoice=false;}
        else{showFullScreen();fullScreenChoice=true;}
        save();break;
    case A::SampleList:
        if(grouped()){openClinic();return;}
        argPage=batch/20;setOverlay(M::Samples);break;
    case A::Sample:case A::ChooseSample:
        if(h.action==A::ChooseSample)batch=std::clamp(id,0,int(level().samples.size())-1);
        else if(grouped())batch=standardIndex((trialIndex()+1)%trialCount());
        else batch=custom?0:(batch+1)%int(level().samples.size());
        custom.reset();if(lab){record().usingCustom=false;record().expressCode=0;record().chosenSample=batch;save();}
        selected=selectedRow=-1;resetMachine();setOverlay(M::None);announceSample("已装入样例 "+QString::number(batch+1)+"，程序不变。");break;
    case A::Undo:undoEdit(false);return;
    case A::Redo:undoEdit(true);return;
    case A::Reset:resetMachine();selected=-1;scroll=0;break;
    case A::Back:goBack();return;
    case A::Play:togglePlay();return;
    case A::Step:playing=false;doStep();return;
    case A::Fast:fastForward();return;
    case A::Speed:rate=(rate+1)%5;save();break;
    case A::Hint:case A::Courier:setOverlay(M::Hint);break;
    case A::Reveal:refStage=id;break;
    case A::Clear:setOverlay(M::Clear);break;
    case A::Tab:
        switchPaper(id);save();break;
    case A::Copy:{
        auto p=script();int dst=(record().active+1)%3;
        if(!record().scripts[dst].empty()&&record().scripts[(dst+1)%3].empty())dst=(dst+1)%3;
        if(p.empty()){notify("当前程序还是空白的。");break;}
        if(!record().scripts[dst].empty()){notify("另两份程序已有内容。请先清空一个位置。");break;}
        switchPaper(dst);apply(p);scroll=0;notify("已复制到程序 "+QString(QChar('A'+dst)));
        break;
    }
    case A::Breakpoint:
        breakLine=breakLine==id?-1:id;stoppedOnLine=false;
        notify(breakLine<0?"断点已移除":"将在第 "+two(id+1)+" 行之前暂停。",1350);break;
    case A::Add:addCard(Op(id),int(script().size()));return;
    case A::Row:playing=false;selectedRow=selectedRow==id?-1:id;break;
    case A::Param:editArg(id);break;
    case A::Delete:remove(id);return;
    case A::Drop:notify("点击中间的指令，或把它拖到这里。");break;
    case A::Node:case A::Pair:case A::Edge:{
        selected=selected==id?-1:id;
        Arg type=h.action==A::Node?Arg::Node:h.action==A::Pair?Arg::Pair:Arg::Edge;
        if(level().puzzle==P::Splice)type=Arg::Link;
        if(level().puzzle==P::Runs||level().puzzle==P::Topo||level().puzzle==P::Huffman)type=Arg::Run;
        if(selected>=0&&selectedRow>=0&&selectedRow<int(script().size())&&def(script()[selectedRow].op).arg==type
           &&!level().fixedCursor()&&!playing&&!state.steps){
            auto p=script();p[selectedRow].arg=selected;apply(p,selectedRow);selectedRow=-1;
        }
        break;
    }
    case A::Close:
        if(overlay==M::Yard)yardView.playing=false;
        dismiss();break;
    case A::Choose:loadMission(id,bookTab==1);break;
    case A::Next:
        if(onDuty()){relayNext();return;}
        if(drill>=0){nextDrill();return;}
        if(!lab&&mission==firstOf(level().chapter)+countIn(level().chapter)-1&&!(stampsRead&(1<<(level().chapter-1)))){
            storyChapter=level().chapter;storyReplay=false;setOverlay(M::Letter);
        }else nextStop();
        break;
    case A::Answer:
        setOverlay(M::None);apply(sampleAnswer());resetMachine();scroll=0;selected=-1;
        notify(lab&&custom&&!orderId()?"已载入标准样例的解法。自拟数据可能需要调整。":"参考程序已放入，可以单步查看，也可以撤销。");
        break;
    case A::Restore:setOverlay(M::None);apply(level().starter);resetMachine();selected=-1;scroll=0;break;
    case A::Blank:setOverlay(M::None);apply({});selected=-1;scroll=0;break;
    case A::Option:chooseArg(id);break;
    case A::PrevPage:argPage=std::max(0,argPage-1);break;
    case A::NextPage:
        if(overlay==M::Compare)argPage=std::min(argPage+1,(trialCount()-1)/8);
        else ++argPage;
        break;
    case A::Inspect:
        if(wrongBatch>=0){batch=wrongBatch;custom.reset();}
        selected=-1;resetMachine();setOverlay(M::None);break;
    case A::Continue:setOverlay(M::None);break;
    case A::ScrollUp:scroll=qMax(0,scroll-3);break;
    case A::ScrollDown:scroll=qMin(scroll+3,qMax(0,int(script().size())+1-visible));break;
    case A::Retry:setOverlay(M::None);resetMachine();break;
    case A::SwitchTab:bookTab=id;break;
    case A::Lab:showEditor();break;
    case A::InputReset:editor->setPlainText(sampleText(level(),level().samples.at(batch)));editor->setFocus();break;
    case A::ExampleData:{
        Sample test;if(!lab||!decodeSample(level(),record().data,test).isEmpty())break;
        drill=-1;record().usingCustom=true;record().expressCode=0;custom=std::move(test);selected=selectedRow=-1;
        resetMachine();setOverlay(M::None);save();announceSample("上次自拟的数据已恢复。");break;
    }
    case A::InputUse:{
        Sample exam;editError=decodeSample(level(),editor->toPlainText(),exam);if(!editError.isEmpty())break;
        drill=-1;custom=std::move(exam);record().usingCustom=true;record().expressCode=0;record().data=sampleText(level(),sample());selected=-1;selectedRow=-1;
        resetMachine();setOverlay(M::None);save();announceSample("自拟数据已保存，只验收这一组。");break;
    }
    case A::BackMenu:setOverlay(M::Pause);break;
    default:break;
    }
    fx(Effect::Tap);update();
}
void Window::mouseMoveEvent(QMouseEvent *e){
    mouse=local(e->position());
    Hit now=hit(mouse);
    if(!(now==hover)){hover=now;hoverAt=clock;
        if(overlay==M::Title&&now&&now.action!=A::Profiles&&now.action!=A::Badge&&now.id>=0&&now.id<8)titlePick=now.id;
    }
    if((down.action==A::Row || down.action==A::Add || lineParameter(down)) && (mouse-origin).manhattanLength()>6){
        if(!dragging){playing=false;dragging=true;lastScroll=clock;dragScrollStart=scroll;}
        dragSlot=slotAt(mouse.y());
    }
    setCursor(dragging ? (lineParameter(down)?Qt::CrossCursor:Qt::ClosedHandCursor) : now ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}
void Window::mousePressEvent(QMouseEvent *e){
    mouse=local(e->position());hoverAt=clock;
    const auto h=hit(mouse);
    if(e->button()==Qt::RightButton&&dragging){
        dragging=false;down={};scroll=dragScrollStart;setCursor(Qt::ArrowCursor);update();return;
    }
    if(e->button()==Qt::RightButton && overlay==M::None) {
        if(h.action==A::Row || h.action==A::Param)remove(h.id);
        else{selectedRow=-1;selected=-1;}
        return;
    }
    if(e->button()!=Qt::LeftButton)return;
    down=hover=h;origin=mouse;
    if(!h && overlay==M::None)selectedRow=-1;
    if(h.action==A::Row || h.action==A::Add || h.action==A::Param)playing=false;
    update();
}
void Window::mouseReleaseEvent(QMouseEvent *e){
    if(e->button()!=Qt::LeftButton)return;
    mouse=local(e->position());Hit before=down;down={};
    if(dragging){
        dragging=false;setCursor(Qt::ArrowCursor);
        bool inList=mouse.x()>=page-8 && mouse.x()<=page+pageW+10 && mouse.y()>first-54 && mouse.y()<H;
        int at=slotAt(mouse.y());
        if(lineParameter(before)){
            int target=jumpTarget(mouse);
            if(target<0)scroll=dragScrollStart;
            else{
                Script next=script();next[before.id].arg=target;
                apply(next,target);selectedRow=-1;seeRow(target);
                notify(QString("第 %1 行   →   第 %2 行").arg(two(before.id+1),two(target+1)),1100);
            }
        }else if(inList && before.action==A::Add)addCard(Op(before.id),at);
        else if(inList && before.action==A::Row){
            int to=at-(at>before.id?1:0);
            Script p=script();moveCard(p,before.id,to);apply(p,to);selectedRow=-1;
        } else if(before.action==A::Row && mouse.x()>=shelf-4 && mouse.x()<=shelf+shelfW+4 && mouse.y()>90)remove(before.id);
        hover={};dragSlot=-1;
    }else if(before && before==hit(mouse)){
        if(lineParameter(before)&&(e->modifiers()&Qt::ControlModifier)&&script()[before.id].arg>=0&&script()[before.id].arg<int(script().size())){
            selectedRow=script()[before.id].arg;seeRow(selectedRow);fx(Effect::Page);
        }else activate(before);
    }
    hoverAt=clock;update();
}

void Window::wheelEvent(QWheelEvent* e){
    int delta=e->angleDelta().y();if(!delta)delta=e->pixelDelta().y();
    if(!delta)return;
    if(overlay==M::Yard){
        yardView.page=std::clamp(yardView.page+(delta<0?1:-1),0,std::max(0,(int(experiments.current().moves.size())-1)/10));
    }
    else if(overlay==M::Book||overlay==M::Album)chapterView=std::clamp(chapterView+(delta<0?1:-1),1,12);
    else if(overlay==M::Compare)argPage=std::clamp(argPage+(delta<0?1:-1),0,(trialCount()-1)/8);
    else if(overlay==M::Log)argPage=std::clamp(argPage+(delta<0?1:-1),0,std::max(0,(state.steps-1)/8));
    else if(overlay==M::Samples)argPage=std::clamp(argPage+(delta<0?1:-1),0,(int(level().samples.size())-1)/20);
    else if(overlay==M::None&&local(e->position()).x()>=page)scroll=std::clamp(scroll+(delta>0?-2:2),0,qMax(0,int(script().size())+1-visible));
    hover={};update();
}
void Window::leaveEvent(QEvent*){
    hover={};if(!dragging)mouse=V(-200,-200);update();
}
void Window::focusOutEvent(QFocusEvent*e){
    if(dragging)scroll=dragScrollStart;
    down={};dragging=false;if(autoPause){playing=false;yardView.playing=false;}hover={};setCursor(Qt::ArrowCursor);QWidget::focusOutEvent(e);
}
void Window::keyPressEvent(QKeyEvent *e){
    int k=e->key();bool ctrl=e->modifiers()&Qt::ControlModifier,enter=k==Qt::Key_Return||k==Qt::Key_Enter;
    auto key=[&](A action,int id=0){activate({action,id,{},{}});};
    if(k==Qt::Key_F11){key(A::Full);return;}
    if(overlay==M::Yard&&yardKey(k,ctrl))return;
    if(!onDuty()&&k==Qt::Key_F7&&!dragging&&!e->isAutoRepeat()&&level().puzzle==P::Balance){
        if(overlay==M::Clinic)key(A::Close);
        else if(overlay==M::None||overlay==M::Failed)key(A::Clinic);
        return;
    }
    if(overlay==M::Clinic&&k>=Qt::Key_1&&k<=Qt::Key_6){key(ctrl?A::TraceDrill:A::Study,k-Qt::Key_1);return;}
    if(k==Qt::Key_F6&&!dragging&&!e->isAutoRepeat()){
        if(overlay==M::Compare)key(A::Close);
        else if(overlay==M::None)key(A::Compare);
        return;
    }
    if(overlay==M::Compare){
        if(k==Qt::Key_Left||k==Qt::Key_Right||k==Qt::Key_Home||k==Qt::Key_End){
            int last=(trialCount()-1)/8;
            argPage=k==Qt::Key_Home?0:k==Qt::Key_End?last:std::clamp(argPage+(k==Qt::Key_Left?-1:1),0,last);
            hover={};update();return;
        }
        if(k>=Qt::Key_A&&k<=Qt::Key_C&&!ctrl){key(A::TrialFocus,k-Qt::Key_A);return;}
    }
    if(overlay==M::Packet){
        if(enter){if(packetPreview.code)key(A::PacketLoad);return;}
        if(k==Qt::Key_Left||k==Qt::Key_Right||k==Qt::Key_Tab){
            key(A::PacketDigit,(packetDial+(k==Qt::Key_Left?3:1))%4);return;
        }
        if(k==Qt::Key_Up||k==Qt::Key_Down){key(A::PacketChange,2*packetDial+int(k==Qt::Key_Down));return;}
        if(k==Qt::Key_Backspace){packetDial=(packetDial+3)%4;turnDial(0);update();return;}
        if(k>=Qt::Key_0&&k<=Qt::Key_9){
            turnDial(k-Qt::Key_0);packetDial=(packetDial+1)%4;fx(Effect::Tap);update();return;
        }
        if(k==Qt::Key_G&&!ctrl){key(A::PacketRoll);return;}
    }
    if(k==Qt::Key_V&&!ctrl&&!dragging&&!e->isAutoRepeat()&&level().rb()){
        if(overlay==M::Proof)key(A::Close);
        else if(overlay==M::None)key(A::Proof);
        return;
    }
    if(overlay==M::Proof){
        if(k==Qt::Key_Tab){key(A::ProofSlot,1-proofSlot);return;}
        if(k==Qt::Key_Left||k==Qt::Key_Right){
            key(A::ProofChange,proofSlot*2+int(k==Qt::Key_Right));return;
        }
    }
    if(k==Qt::Key_T&&!ctrl&&!dragging&&!e->isAutoRepeat()){
        if(overlay==M::Log)key(A::Close);
        else if(overlay==M::None)key(A::Log);
        return;
    }
    if(overlay==M::Log&&(k==Qt::Key_Left||k==Qt::Key_Right)){
        argPage=std::clamp(argPage+(k==Qt::Key_Left?-1:1),0,std::max(0,(state.steps-1)/8));
        hover={};update();return;
    }
    if(k==Qt::Key_I&&!ctrl&&!dragging){
        if(overlay==M::Badges)key(A::Close);
        else if(overlay==M::Title||overlay==M::None)key(A::Badge);
        return;
    }
    if(k==Qt::Key_Escape){
        if(dragging){dragging=false;down={};scroll=dragScrollStart;setCursor(Qt::ArrowCursor);}
        else if(overlay==M::None&&!playing&&(selected>=0||selectedRow>=0))selectedRow=selected=-1;
        else dismiss();
        update();return;
    }
    if(overlay==M::Orders){
        if(k==Qt::Key_Left||k==Qt::Key_Right)key(A::SelectOrder,(orderView+(k==Qt::Key_Left?10:12))%12+1);
        if(k>=Qt::Key_1&&k<=Qt::Key_3)key(A::Leg,k-Qt::Key_1);
        if(enter||k==Qt::Key_Space)key(A::Leg,std::min(2,deliveredLegs(dispatches[orderView-1].stamps)));
        return;
    }
    if(overlay==M::Profiles){
        if(k>=Qt::Key_1&&k<=Qt::Key_3)key(A::SelectProfile,k-Qt::Key_1);
        return;
    }
    if(overlay==M::Title){
        if(k==Qt::Key_P){key(A::Profiles);return;}
        if(k==Qt::Key_J){key(A::Orders);return;}
        if(k==Qt::Key_S){key(A::Yard);return;}
        if(k==Qt::Key_Up||k==Qt::Key_Down){
            constexpr std::array<int,8> order{0,1,6,2,7,3,4,5};
            int at=int(std::find(order.begin(),order.end(),titlePick)-order.begin());
            titlePick=order[(at+(k==Qt::Key_Up?7:1))%8];hover={};fx(Effect::Tap);
        }
        if(enter||k==Qt::Key_Space){
            constexpr A items[]{A::Start,A::Book,A::ToLab,A::Album,A::Options,A::Quit,A::Orders,A::Yard};key(items[titlePick],titlePick);
        }
        update();return;
    }
    if(overlay==M::Story||overlay==M::Letter||overlay==M::Ending){
        if(enter||k==Qt::Key_Space||k==Qt::Key_Right)key(A::Forward);
        return;
    }
    if(overlay==M::Book||overlay==M::Album){
        if(k==Qt::Key_Left||k==Qt::Key_Right)key(A::NextStop,k==Qt::Key_Left?-1:1);
        if(overlay==M::Book&&k==Qt::Key_Tab)key(A::SwitchTab,1-bookTab);
        if(overlay==M::Book&&k>=Qt::Key_1&&k<Qt::Key_1+countIn(chapterView))key(A::Choose,firstOf(chapterView)+k-Qt::Key_1);
        if(overlay==M::Book&&enter)key(A::Choose,std::clamp(front(),firstOf(chapterView),firstOf(chapterView)+countIn(chapterView)-1));
        return;
    }
    if(overlay==M::Done&&enter){key(A::Next);return;}
    if(overlay==M::Failed&&enter){key(wrongBatch>=0?A::Inspect:A::Retry);return;}
    if(overlay==M::Argument&&k>=Qt::Key_1&&k<=Qt::Key_9){
        int index=k-Qt::Key_1;for(auto& h:hits)if(h.action==A::Option&&index--==0){key(A::Option,h.id);return;}
    }
    if(overlay!=M::None||dragging)return;
    if(e->isAutoRepeat()&&k!=Qt::Key_Left&&k!=Qt::Key_Right&&k!=Qt::Key_Up&&k!=Qt::Key_Down)return;
    if(ctrl&&k==Qt::Key_Z)undoEdit(e->modifiers()&Qt::ShiftModifier);
    else if(ctrl&&k==Qt::Key_Y)undoEdit(true);
    else if(ctrl&&enter)key(A::Fast);
    else if(ctrl&&k==Qt::Key_D)key(A::Copy);
    else if(k==Qt::Key_Space||k==Qt::Key_F5)togglePlay();
    else if(k==Qt::Key_Right){playing=false;doStep();}
    else if(k==Qt::Key_Left)goBack();
    else if((k==Qt::Key_Home||k==Qt::Key_End||k==Qt::Key_PageUp||k==Qt::Key_PageDown)&&!script().empty()){
        int last=int(script().size())-1,row=selectedRow>=0?selectedRow:scroll;
        row=k==Qt::Key_Home?0:k==Qt::Key_End?last:row+(k==Qt::Key_PageUp?-1:1)*(visible-1);
        selectedRow=std::clamp(row,0,last);seeRow(selectedRow);playing=false;
    }
    else if((k==Qt::Key_Up||k==Qt::Key_Down)&&!script().empty()){
        int row=selectedRow<0?0:std::clamp(selectedRow+(k==Qt::Key_Up?-1:1),0,int(script().size())-1);
        if(ctrl&&selectedRow>=0){Script p=script();moveCard(p,selectedRow,row);apply(p,row);}
        selectedRow=row;seeRow(row);playing=false;
    }
    else if(enter&&selectedRow>=0)editArg(selectedRow);
    else if(k==Qt::Key_F9&&selectedRow>=0)key(A::Breakpoint,selectedRow);
    else if(k==Qt::Key_R)key(A::Reset);
    else if(k==Qt::Key_H)key(A::Hint);
    else if(k==Qt::Key_B)key(A::Book);
    else if(k==Qt::Key_E&&lab)key(A::Lab);
    else if(k==Qt::Key_G&&lab)key(A::Packet);
    else if(k==Qt::Key_Tab)key(A::Tab,(record().active+1)%3);
    else if(k==Qt::Key_F1)key(A::Guide);
    else if(k==Qt::Key_Delete&&selectedRow>=0)remove(selectedRow);
    else if(k>=Qt::Key_1&&k<=Qt::Key_9&&k-Qt::Key_1<int(level().palette.size()))addCard(level().palette[k-Qt::Key_1],int(script().size()));
    else QWidget::keyPressEvent(e);
    update();
}
} // namespace post
