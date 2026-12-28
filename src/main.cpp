#include "window.h"
#include "effects.h"
#include <QApplication>
#include <QStandardPaths>
#include <QScreen>
#include <QFontDatabase>
#include <QFile>
#include <QMessageBox>
#include <QLockFile>
#include <QDir>
#include <QKeyEvent>
#include <QMouseEvent>

namespace post {
// Drive a hidden QWidget through the installed platform plugin. This test
// deliberately uses the same events and hit regions as a player, without
// linking the Qt Test module or touching the player's real save file.
struct Harness {
    static int interactive(Window& w,QImage& frame){
        w.ticker.stop();
        auto redraw=[&]{w.QWidget::render(&frame);};
        auto key=[&](Qt::Key k,Qt::KeyboardModifiers mod=Qt::NoModifier){
            QKeyEvent press(QEvent::KeyPress,k,mod),release(QEvent::KeyRelease,k,mod);
            QApplication::sendEvent(&w,&press);QApplication::sendEvent(&w,&release);redraw();
        };
        auto click=[&](Action a,int id=0){
            auto found=std::find_if(w.hits.begin(),w.hits.end(),[&](auto& h){return h.action==a&&h.id==id;});
            if(found==w.hits.end())return false;
            auto pt=found->box.center()*(w.width()/double(layout::W));
            if(!(w.hit(w.local(pt))==*found))return false;
            QMouseEvent press(QEvent::MouseButtonPress,pt,pt,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QMouseEvent release(QEvent::MouseButtonRelease,pt,pt,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(&w,&press);redraw();
            QApplication::sendEvent(&w,&release);redraw();
            return true;
        };
        key(Qt::Key_Return);key(Qt::Key_Space);key(Qt::Key_Space);
        if(w.overlay!=Overlay::None||!click(Action::Add,int(Op::Jump))||w.script()!=w.level().example)return 8;
        key(Qt::Key_F6);
        if(w.overlay!=Overlay::Compare||w.trials[0].count!=int(w.level().samples.size())||w.completed())return 15;
        key(Qt::Key_F6);
        key(Qt::Key_Return,Qt::ControlModifier);
        if(w.overlay!=Overlay::Done||w.completed()!=1||w.starNow!=7||!click(Action::Continue))return 9;
        key(Qt::Key_T);
        if(w.overlay!=Overlay::Log||!click(Action::SeekStep,17)||w.state.steps!=17)return 10;
        key(Qt::Key_B);
        if(!click(Action::SwitchTab,1)||!click(Action::Station,12))return 11;
        key(Qt::Key_6);
        if(!w.lab||w.level().puzzle!=Puzzle::Erase||!click(Action::Node,5)||!click(Action::Add,int(Op::Erase)))return 12;
        key(Qt::Key_Right);key(Qt::Key_V);
        if(w.overlay!=Overlay::Proof||w.state.tree.nodes.count(5))return 13;
        key(Qt::Key_V);key(Qt::Key_G);
        for(auto k:{Qt::Key_1,Qt::Key_0,Qt::Key_2,Qt::Key_4,Qt::Key_Return})key(k);
        if(w.overlay!=Overlay::None||w.orderId()!=1024||!w.custom||w.completed()!=1)return 14;
        return 0;
    }
};
}

int main(int argc,char**argv){
    QApplication app(argc,argv);
    app.setApplicationName("PinePost");
    app.setOrganizationName("PinePost");
    app.setApplicationDisplayName("松果邮局 · 最后一班邮车");
    app.setApplicationVersion("0.9.0");
    // Exercise the deployed resources and real engine without changing saved progress.
    if(app.arguments().contains("--smoke-test")){
        if(QApplication::platformName()=="offscreen"&&!app.arguments().contains("--bundled-only")){
            for(auto file:{"msyh.ttc","msyhbd.ttc","consola.ttf","consolab.ttf"})
                QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR")+"/Fonts/"+QString(file));
        }
        post::Window probe("");
        probe.resize(1280,720);
        QImage frame(probe.size(),QImage::Format_ARGB32_Premultiplied);
        frame.fill(0);
        probe.QWidget::render(&frame);
        if(frame.pixelColor(80,80).alpha()!=255||frame.pixelColor(70,50)==frame.pixelColor(400,300))return 2;
        QFont font("Fusion Pixel 12px Prop zh-Hans");
        if(!QFile::exists(":/rail/fusion.ttf")||!QFontDatabase::families().contains(font.family())||
           !QFontMetrics(font).inFont(QChar(u'邮')))return 3;
        if(post::levels().size()!=size_t(post::Puzzle::PuzzleCount))return 4;
        for(const auto &l:post::levels())if(!post::verify(l,l.example).passed)return 5;
        post::Soundscape mixer(false);
        if(!mixer.tracksReady())return 6;
        std::array<short,9600> output{};
        mixer.set(0,4,5,0,false,false);mixer.trigger(post::Effect::Post);
        mixer.render(output.data(),4800);
        if(std::all_of(output.cbegin(),output.cend(),[](short n){return n==0;}))return 7;
        return post::Harness::interactive(probe,frame);
    }
    const QString folder=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QString save=folder+"/night-route.json";
    QLockFile lock(save+".lock");
    lock.setStaleLockTime(0);
    if(QDir().mkpath(folder)&&!lock.tryLock(50)&&lock.error()==QLockFile::LockFailedError){
        QMessageBox::information(nullptr,app.applicationDisplayName(),"邮车已在运行。请切换到已打开的游戏窗口。");
        return 0;
    }
    post::Window game(save);
    game.resize(game.sizeHint());
    game.move(app.primaryScreen()->availableGeometry().center()-game.rect().center());
    game.restoreDisplay();
    return app.exec();
}
