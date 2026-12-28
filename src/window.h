#pragma once
#include "journey.h"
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
    Compare,TrialCase,TrialFocus
};
enum class Overlay {None,Book,Help,Hint,Done,Failed,Clear,Argument,Input,Title,Options,Album,
                    Story,Letter,Ending,Credits,Samples,Pause,Badges,Log,Proof,Packet,Compare};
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
    QString saveFile;
    std::vector<SaveEntry> progress,bench;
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
    int trialCount()const{return lab?1:int(level().samples.size());}
    QPlainTextEdit* editor=nullptr;
    QString editError;
    std::unique_ptr<Soundscape> audio;
    const Level& level() const{return levels().at(mission);}
    const Sample& sample() const{return custom?*custom:level().samples.at(batch);}
    SaveEntry& record(){return (lab?bench:progress).at(mission);}
    const SaveEntry& record()const{return (lab?bench:progress).at(mission);}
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
