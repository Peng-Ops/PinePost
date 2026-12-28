#include "draw.h"
#include <QRandomGenerator>
namespace post {
using namespace paint;
using A=Action;
using M=Overlay;
using G=Glyph;
int Window::expedites(int ch)const{
    int n=0;
    for(int i=0;i<int(bench.size());++i)
        if(bench[i].delivered&&(!ch||levels()[i].chapter==ch))++n;
    return n;
}
int Window::expressStations()const{
    int n=0;for(int ch=1;ch<=12;++ch)n+=expedites(ch)>0;return n;
}
Script Window::sampleAnswer()const{
    if(orderId())return makeExpress(level(),orderId()).solution;
    return level().example;
}
void Window::previewPacket(int code){packetPreview=makeExpress(level(),code);}
void Window::showPacket(){
    previewPacket(QRandomGenerator::global()->bounded(1,10000));packetDial=0;
    setOverlay(M::Packet);fx(Effect::Page);
}
void Window::turnDial(int number,bool relative){
    int factor=std::array{1000,100,10,1}[packetDial];
    int oldDigit=packetPreview.code/factor%10;
    int digit=relative?(oldDigit+10+number)%10:number;
    previewPacket(packetPreview.code+(digit-oldDigit)*factor);
}
void Window::signPacket(){
    if(!lab||!packetPreview.code)return;
    drill=-1;record().expressCode=packetPreview.code;
    record().usingCustom=false;custom=packetPreview.input;selected=selectedRow=-1;
    resetMachine();setOverlay(M::None);save();
    announceSample(expressName(orderId())+" 已装车。程序和上次自拟数据均保留。");
    fx(Effect::Ink);
}
void Window::packet(QPainter& p){
    const auto& t=packetPreview.input;
    int code=packetPreview.code;
    basePanel(p,{185,65,1230,770},"加急件",jobTitle(mission)+"    ·    自由工坊");
    note(p,{230,192,598,425},art.paper);
    tag(p,{264,227,169,40},C("#a13f3c"),white,"夜邮  ·  特快",20);
    txt(p,{260,283,481,47},"填写四位运单号",26,ink,left);
    sprite(p,{698,219,92,104},art.stamps[level().chapter-1]);
    auto digits=QString("%1").arg(code,4,10,QChar('0'));
    for(int i=0;i<4;++i){
        double x=334+129*i;
        button(p,box(x,359,92,40),A::PacketChange,G::Up,{},"加一",3,true,i*2);
        R reel=box(x,439,103,99);
        bool active=packetDial==i;
        plate(p,reel,6,deep,active?C("#ce5332"):C("#a1654c"),4);
        cut(p,pad(reel,7),4,hot(A::PacketDigit,i)?C("#41445a"):C("#2c3048"));
        line(p,{x-43,439},{x+43,439},dark,3);
        txt(p,reel,QString(digits.at(i)),67,active?gold:white,center,true,2);
        if(active)for(int sign:{-1,1})p.fillRect(box(x+45*sign,439,6,12),gold);
        add(A::PacketDigit,reel,i,"点击选中数位，再键入数字。");
        button(p,box(x,517,92,40),A::PacketChange,G::Down,{},"减一",3,true,i*2+1);
    }
    txt(p,{265,554,531,43},"输入 0001 至 9999。关卡相同，编号相同，数据就相同。",18,brown);
    frame(p,{846,192,523,425},deep);
    pix(p,{882,216,206,43},"本袋预览",26,cream,left,2);
    txt(p,{1071,214,251,43},code?expressName(code):"请换一个编号",19,gold,right);
    line(p,{879,266},{1331,266},C("#594258"),2,true);
    if(code){
        auto data=sampleText(level(),t).split('\n');
        int n=int(data.size());
        int spacing=std::clamp(235/n,24,39);
        int h=n*spacing;
        for(int k=0;k<n;k++){
            double y=398-.5*h+k*spacing;
            if(k%2==0)cut(p,{881,y,451,double(spacing)},3,C("#222941"));
            txt(p,{891,y,38,double(spacing)},two(k+1),16,mute,center,true,2);
            txt(p,{958,y,363,double(spacing)},data[k],n>6?20:23,white,left,true,2,1);
        }
        txt(p,{876,536,460,53},targetOf(level(),t),19,teal);
    }else txt(p,{877,314,457,187},"0000 没有对应的快件。",22,sky);
    int stamps=expressStations();
    cut(p,{231,634,1137,67},5,C("#171a30"));
    sprite(p,{245,637,63,63},px::icon(7));
    txt(p,{323,642,500,52},stamps==12?"十二站均已送达，已解锁「梅子汽水」。":"每站送达一件，领取限定制服「梅子汽水」。",20,white,left);
    for(int ch=1;ch<=12;ch++){
        R tile(848+(ch-1)*42,648,36,39);
        bool done=expedites(ch)>0;
        cut(p,tile,3,done?green:deck);
        if(done)glyph(p,tile.center(),22,G::Tick,teal);
        else txt(p,tile,two(ch),17,level().chapter==ch?gold:sky,center,true,2);
    }
    button(p,{234,732,179,57},A::Close,G::Prev,"返回","不改变当前输入  ·  Esc");
    int prior=record().delivered;
    button(p,{431,732,273,57},A::PacketRecall,G::Clock,prior?"上次 "+expressName(prior):"暂无送达记录","填入上次成功的编号",0,prior>0);
    button(p,{829,732,222,57},A::PacketRoll,G::Reset,"换一件","随机生成一件  ·  G",3);
    button(p,{1071,732,294,57},A::PacketLoad,G::Mail,"接下这件","载入本组。保留当前程序。  ·  Enter",1,code!=0);
}
} // namespace post
