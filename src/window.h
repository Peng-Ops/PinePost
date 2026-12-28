#pragma once
#include "journey.h"
#include "training.h"
#include "dispatch.h"
#include "yard.h"
#include "express.h"
#include "pixel.h"
#include <QElapsedTimer>
#include <QPainter>
#include <QTimer>
#include <QWidget>
#include <QPlainTextEdit>
#include <array>
#include <memory>
#include <vector>

namespace post {
namespace layout {
constexpr int W=1600,H=900;
constexpr int stageX=0,stageY=72,stageW=936,stageH=624;
constexpr int shelf=936,shelfW=222,page=1158,pageW=442;
constexpr int first=322,pitch=49,visible=11;
}
enum class Action {
    None,Book,Guide,Sound,Full,Sample,Undo,Redo,Reset,Back,Play,Step,Speed,
    Hint,Clear,Add,Row,Param,Delete,Drop,Node,Edge,Pair,Courier,
    Close,Choose,Next,Answer,Restore,Blank,Option,PrevPage,NextPage,
    Inspect,Continue,ScrollUp,ScrollDown,Retry,Lab,InputUse,SwitchTab,
    Start,Quit,Title,Options,Preference,Album,Arrival,Forward,Station,NextStop,Skip,
    Postcard,Letter,Credit,Reveal,Copy,Test,Tab,Breakpoint,ChooseSample,SampleList,
    InputReset,ExampleData,InputCopy,InputPaste,ManualPage,ToLab,BackMenu,BookReturn,
    Revisit,Volume,JumpTo,Badge,Fast,ChapterEnd,ClearBreak,Ticket,Outfit,Charm,Log,SeekStep,
    Proof,ProofLeaf,ProofSlot,ProofChange,ProofExtreme,
    Packet,PacketChange,PacketDigit,PacketRoll,PacketLoad,PacketRecall,
    Compare,TrialCase,TrialFocus,Profiles,SelectProfile,Clinic,Study,TraceDrill,CancelReview,Orders,SelectOrder,Leg,NextOrder,
    Yard,YardTab,YardMove,YardPick,YardEdge,YardDial,YardBack,YardStep,YardPlay,
    YardSeek,YardPage,YardReset,YardNew,YardSpeed
};
enum class Overlay {None,Book,Help,Hint,Done,Failed,Clear,Argument,Input,Title,Options,Album,
                    Story,Letter,Ending,Credits,Samples,Pause,Badges,Log,Proof,Packet,Compare,Profiles,Checking,Clinic,Orders,Yard,YardClear};
enum class Glyph {
    Sound,Mute,Full,Help,Note,Book,Down,Close,Up,Next,Prev,Bulb,Pen,
    Undo,Redo,Reset,Play,Pause,Step,Back,Speed,Bin,Plus,Flag,Tick,Star,
    In,Out,Push,Pop,Jump,Branch,Stack,Mail,Swap,Point,Link,Ring,Eye,Arrow,
    LeftTurn,RightTurn,Home,Menu,More,Lock,Leaf,Settings,Fast,Clock,Copy,Pin,Chart
};
enum class Effect {Tap,Paper,Post,Ink,Error,Win,Whistle,Page,Pop,Brake};
struct Hit {
    Action action=Action::None;
    int id=0;
    QRectF box;
    QString tip;
    bool operator==(const Hit& o)const{return action==o.action&&id==o.id;}
    explicit operator bool()const{return action!=Action::None;}
};
struct SaveEntry {
    std::array<Script,3> scripts;
    int active=0,medals=0,lines=0,time=0,cost=-1;
    bool visited=false,usingCustom=false;
    int chosenSample=0;
    int expressCode=0,delivered=0;
    QString data;
    SaveEntry()=default;
    explicit SaveEntry(Script s){scripts[0]=std::move(s);}
};
struct StationLog {
    Stamps stamps;
    std::array<SaveEntry,legCount> drafts;
};
using DispatchBook=std::array<StationLog,stationCount>;
struct SlotInfo {
    enum Status { Empty,Ready,Backup,Unreadable } status=Empty;
    int deliveries=0,stars=0,chapter=1,legs=0,experiments=0;
    QString date;
};
struct ProgramEdit {
    Script code;
    int top=0;
};
struct TrialRow {
    struct Run { int steps; QString issue; };
    std::vector<Run> cases;
    int count=0,work=0,total=0,firstError=-1,longest=0;
    int focus()const{return firstError>=0?firstError:longest;}
};
struct ReviewRun {
    enum Purpose {Compare,Grade,Diagnose} purpose=Compare;
    int checked=0,total=0,perTab=0;
    Overlay previous=Overlay::None;
    Numbers tabs;
    Verdict result;
    std::array<TrialRow,3> rows;
    std::array<int,drillCount> passed{},firstMiss{};
    std::array<QString,drillCount> reasons;
};
struct PaperSession {
    std::vector<ProgramEdit> undo,redo;
    int scroll=0,breakLine=-1,selectedRow=-1;
};
struct Art {
    px::TitleArt title;
    px::Coach coach;
    px::Horizon route;
    std::array<QImage,12> stamps,keepsakes;
    std::array<QImage,5> faces;
    QImage map;
    QImage paper;
    Art();
};
struct Soundscape;
struct Harness;
class Window: public QWidget {
public:
    explicit Window(const QString& savePath,QWidget* parent=nullptr);
    ~Window() override;
    QSize sizeHint()const override;
    void restoreDisplay();
protected:
    void paintEvent(QPaintEvent*)override;
    void mouseMoveEvent(QMouseEvent*)override;
    void mousePressEvent(QMouseEvent*)override;
    void mouseReleaseEvent(QMouseEvent*)override;
    void keyPressEvent(QKeyEvent*)override;
    void wheelEvent(QWheelEvent*)override;
    void leaveEvent(QEvent*)override;
    void focusOutEvent(QFocusEvent*)override;
    void resizeEvent(QResizeEvent*)override;
    bool eventFilter(QObject*,QEvent*)override;
private:
    friend struct Harness;
    friend struct Reel;
    Art art;
    QTimer ticker;
    QElapsedTimer timer;
    qint64 clock=0,lastTick=0,lastScroll=0,hoverAt=0,popupAt=0,lastDraw=0,enteredAt=0;
    QString firstFile,saveFile;
    QByteArray lastWritten,protectedState;
    QByteArray profileBytes()const;
    int slot=0;
    std::array<SlotInfo,3> previews;
    QString slotPath(int index)const;
    void selectProfile(int index);
    void openProfiles();
    void profiles(QPainter&);
    std::vector<SaveEntry> progress,bench;
    yard::Workbook experiments;
    struct YardDesk {
        int value=3,mark=-1,dest=-1,page=0,speed=1;
        bool playing=false,retype=true;
        qint64 movedAt=0,nextAt=0;
        Overlay back=Overlay::Title;
        yard::Board before;
        QString error;
    } yardView;
    void openYard();
    void yardTab(int);
    void restoreYardSelection();
    void yardDo(yard::Tool);
    void yardSeek(int,bool playback=false);
    void yardPick(int);
    void yardChange(int);
    void yardPlay();
    bool yardKey(int key,bool ctrl);
    void yardPanel(QPainter&);
    void yardCanvas(QPainter&);
    void yardSlots(QPainter&);
    void yardTree(QPainter&);
    void yardNetwork(QPainter&);
    void yardTelegraph(QPainter&);
    void yardArchive(QPainter&);
    double yardMix()const;
    DispatchBook dispatches;
    int orderView=1,relayStation=1,leg=0;
    std::optional<Level> assignment;
    QString receiptText;
    Overlay orderBack=Overlay::Title;
    bool onDuty()const{return assignment.has_value();}
    void openOrders(int station=0);
    void orders(QPainter&);
    void enterLeg(int station,int step);
    void seat(int m);
    void deliverLeg();
    void receipt(QPainter&);
    void relayNext();
    QString deskName()const;
    int stamped()const;
    int legTotal()const;
    int mission=0,batch=0,starNow=0,selected=-1,selectedRow=-1,scroll=0;
    bool sound=true,canSave=true,playing=false,resolved=false;
    int rate=1,targetRow=-1,argPage=0,dragSlot=-1;
    int duration=0;
    double elapsed=0;
    QString toast;
    qint64 toastEnd=0;
    QPointF mouse{-200,-200},origin;
    std::vector<Hit> hits;
    Hit down,hover;
    bool dragging=false;
    Overlay overlay=Overlay::None,originScreen=Overlay::None,mapParent=Overlay::Title,creditParent=Overlay::Title;
    State state;
    std::vector<State> history;
    std::vector<ProgramEdit> undo,redo;
    std::array<PaperSession,3> otherPapers;
    int dragScrollStart=0;
    Verdict verdict;
    QString failure;
    int wrongBatch=-1;
    bool newRank=false,firstClear=false;
    int bookTab=0;
    std::optional<Sample> custom;
    Express packetPreview;
    int packetDial=0;
    bool specialUnlock=false;
    int chapterView=1,titlePick=0,storyIndex=0,storyChapter=1,helpPage=0;
    bool lab=false,storyReplay=false,seenEnding=false,resumeAfterLetter=false;
    int lastCampaign=0,lastLab=0,refStage=0,stampsRead=0;
    int musicVolume=5,effectsVolume=7,ambientVolume=4;
    bool reduceMotion=false,traditionalFont=false,autoPause=true,fullScreenChoice=false;
    int breakLine=-1;
    bool stoppedOnLine=false;
    int savedHint=-1;
    int outfit=0,souvenir=-1;
    std::array<int,2> proofPath{};
    int proofSlot=0;
    std::array<TrialRow,3> trials;
    void comparePrograms();
    void trialPanel(QPainter&);
    void studyTrial(int tab,int sampleNumber);
    int drill=-1; // 0..5 grouped practice, 6 the entire set in the workshop
    ReviewRun review;
    bool oneInput()const{return lab&&drill<0;}
    bool grouped()const{return drill>=0&&drill<drillCount;}
    int trialCount()const;
    int trialIndex()const;
    int standardIndex(int)const;
    void beginReview(ReviewRun::Purpose);
    void updateReview();
    void cancelReview();
    void reviewMeter(QPainter&);
    void gradeResult(Verdict);
    void finishDelivery();
    void openClinic();
    void clinic(QPainter&);
    void study(int id);
    void traceDrill(int);
    void drillSummary(QPainter&);
    void nextDrill();
    QPlainTextEdit* editor=nullptr;
    QString editError;
    std::unique_ptr<Soundscape> audio;
    const Level& level() const{return onDuty()?*assignment:levels().at(mission);}
    const Sample& sample() const{return custom?*custom:level().samples.at(batch);}
    SaveEntry& record(){return onDuty()?dispatches[relayStation-1].drafts[leg]:(lab?bench:progress).at(mission);}
    const SaveEntry& record()const{return onDuty()?dispatches[relayStation-1].drafts[leg]:(lab?bench:progress).at(mission);}
    const Script& script()const{return record().scripts[record().active];}
    int orderId()const{return lab?record().expressCode:0;}
    Script sampleAnswer()const;
    int expedites(int ch=0)const;
    int expressStations()const;
    void showPacket();
    void previewPacket(int code);
    void turnDial(int number,bool relative=false);
    void signPacket();
    void packet(QPainter&);
    Script& script(){return record().scripts[record().active];}
    qint64 motion()const{return reduceMotion?920:clock;}
    QPointF local(const QPointF&)const;
    Hit hit(QPointF)const;
    bool hot(Action,int id=0)const;
    bool pressed(Action,int id=0)const;
    void add(Action,const QRectF&,int id=0,const QString& tip={});
    void activate(const Hit&);
    void notify(const QString&,int ms=2300);
    void changeLevel(int m);
    void loadMission(int m,bool free,bool cutscene=true);
    void openBook(bool free);
    void home();
    void nextStop();
    void storyAdvance(bool skip=false);
    void dismiss();
    void resetMachine();
    void apply(const Script& p,int row=-1);
    void undoEdit(bool forward);
    void switchPaper(int);
    bool lineParameter(const Hit&)const;
    int jumpTarget(QPointF)const;
    void seeRow(int row);
    int slotAt(double y)const;
    Card newCard(Op op)const;
    QString argument(Card c)const;
    void announceSample(const QString&);
    void addCard(Op op,int at);
    void remove(int row);
    void setOverlay(Overlay);
    void editArg(int);
    void chooseArg(int);
    void tick();
    void pulse(qint64 delta);
    void doStep();
    void goBack();
    void togglePlay();
    void evaluate();
    void fastForward();
    double mix()const;
    void load();
    void save();
    void fx(Effect)const;
    void syncAudio();
    int completed()const;
    int front()const;
    int stars()const;
    int seals()const;
    int clearedAt(int ch)const;
    QString rank()const;
    bool earned(int uniform)const;
    void wear(int uniform);
    void locker(QPainter&);
    void openLog();
    void seekHistory(int);
    void logbook(QPainter&);
    void resumeRoute();
    void openProof();
    void proofPanel(QPainter&);
    void changeProof(int delta);
    QString goalText()const;
    QString speech()const;
    QString workName()const;
    void render(QPainter&);
    void header(QPainter&);
    void scene(QPainter&);
    void mail(QPainter&);
    void deliveryTray(QPainter&,QRectF,const QString&,const Numbers&,bool);
    void chalk(QPainter&);
    void network(QPainter&);
    void rack(QPainter&);
    void linkBoard(QPainter&);
    void patternBoard(QPainter&);
    void indexBoard(QPainter&);
    void trieBoard(QPainter&);
    void practiceBoard(QPainter&);
    void report(QPainter&,const QString&,const QString&);
    void console(QPainter&);
    void toolbox(QPainter&);
    void task(QPainter&);
    void notebook(QPainter&);
    void card(QPainter&,QRectF,Card,bool source,bool bright=false,bool active=false);
    void button(QPainter&,QRectF,Action,Glyph,const QString&,const QString&,int style=0,bool enabled=true,int id=0);
    void popup(QPainter&);
    void book(QPainter&);
    void summary(QPainter&,bool);
    void args(QPainter&);
    void inputBox(QPainter&);
    void transient(QPainter&);
    void titleScreen(QPainter&);
    void cutscene(QPainter&);
    void letterScreen(QPainter&);
    void collection(QPainter&);
    void settings(QPainter&);
    void manual(QPainter&);
    void samples(QPainter&);
    void hints(QPainter&);
    void credits(QPainter&);
    void pauseMenu(QPainter&);
    void placeEditor();
    void showEditor();
    void validateEditor();
    void menuButton(QPainter&,QRectF,Action,const QString&,int,bool);
    void basePanel(QPainter&,QRectF,const QString&,const QString& tag={},bool back=true);
};
} // namespace post
