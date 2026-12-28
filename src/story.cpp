#include "draw.h"

namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
using M=Overlay;
namespace {
using px::Sheet;
using px::Color;
void platformEnd(Sheet& s,int x,int h,bool dark){
    s.box(x-3,h-62,7,66,0x28162b);
    s.box(x-1,h-62,3,64,dark?0x643044:0x874439);
    s.box(x-4,h-6,9,9,0x191426);
    s.box(x-4,h-61,9,3,0x191426);
}
void barrier(Sheet& s){
    for(int i=0;i<16;i++){
        int x=i*21;
        s.box(x-2,80,5,25,0x21192f);
        s.box(x-1,80,2,23,0x653147);
        s.cut(x-3,79,7,4,1,0x231830);
        s.box(x-2,79,4,1,0xf6bc67);
    }
    for(int y:{83,98}){
        s.box(0,y,312,5,0x1c162e);
        s.hline(0,y,312,0xa65e48);s.hline(0,y+1,312,0x68323e);
    }
}
void stationGuest(Sheet& s,int x,int ground,int id,qint64 ms){
    constexpr Color coats[]={0,0x275268,0xd15b32,0x366662,0x80314d};
    auto coat=coats[id];auto shadow=px::blend(coat,px::line,.52);
    int bob=(ms/450)%2;
    s.oval(x,ground,23,3,0x301f33);
    int y=ground-1;
    for(int r:{-1,1}){
        int a=x+r*6;
        s.box(a-4,y-14,8,14,0x20172a);
        s.cut(a-4,y-4,11,6,1,0x21172d);
        s.box(a-2,y-3,8,2,0x9e5945);
    }
    y+=bob;
    s.poly({{x-12,y-28},{x+13,y-28},{x+17,y-9},{x-16,y-9}},px::line);
    s.poly({{x-11,y-28},{x+12,y-28},{x+14,y-11},{x-13,y-11}},coat);
    s.box(x-12,y-20,7,9,shadow);s.box(x+6,y-20,6,9,shadow);
    for(int i=13;i<22;i+=4)s.box(x+2,y-i,2,2,px::honey);
    s.oval(x+16,y-19,5,8,px::line);s.oval(x+16,y-19,3,6,coat);
    s.over(px::face(id,ms%5143>4920),x-28,y-74);
    if(id==3){
        for(int i=0;i<5;i++)s.stroke(x-8+i,y-24,x+8+i,y-6,0x522b39);
        s.cut(x+4,y-13,19,13,2,px::line);s.box(x+6,y-11,15,8,0xae6234);
    }else if(id==4){
        s.box(x+22,y-25,2,26,0x2c1b30);s.hline(x+18,y-25,8,px::line);
        s.cut(x+12,y-20,13,18,2,px::line);
        s.box(x+14,y-17,9,11,0xffb137);s.box(x+17,y-16,3,9,0xffefae);
        s.glow(x+19,y-11,20,20,0xff7f24,.52);
    }else{
        s.cut(x+5,y-20,15,12,2,px::line);
        px::package(s,x+6,y-19,13,10,true);
    }
    s.oval(x+12,y-12,4,4,px::line);
    s.oval(x+12,y-12,3,3,id==3?px::paper:0xba845b);
}
QImage platform(Art& art,int ch,qint64 ms,int ending,int uniform){
    Sheet s(312,176);
    art.route.load(ch-1);
    art.route.paint(s,0,0,312,106,ms/13+ch*8721);
    barrier(s);
    px::Dice d(193+ch);
    s.box(0,103,312,73,0x28162b);
    for(int y=104;y<177;y+=5){
        s.box(0,y,312,4,y==104?0xbd6542:0x714043);
        s.hline(0,y,312,0xcc7047);
        for(int x=d(35);x<312;x+=d(43,73)){
            s.vline(x,y,5,0x34182c);s.pt(x-2,y+2,0xd29959);
            s.hline(x+11,y+2,d(8,29),0x8f4c42);
        }
    }
    for(int x:{9,302}){
        platformEnd(s,x,104,true);px::beam(s,x,13,93);
        s.glow(x,19,33,47,0xde7335,.34);s.glow(x,105,49,10,0xff8c40,.37);
    }
    s.box(0,0,312,6,0x201429);
    s.box(0,5,312,2,0x713148);
    for(int x=0;x<312;x+=20){
        s.box(x,0,3,8,0x48243b);
        s.box(x+1,4,1,2,0xd6854c);
    }
    for(int side:{0,1}){
        int x=side?271:17;
        s.box(x,5,25,6,0x231629);
        for(int k=0;k<12;k++)s.box(side?280+k:28-k,7+k,4,3,0x29182d);
    }
    // A suspended enamel sign and a stack of mail are fixtures of the platform.
    for(int x:{43,92})s.vline(x,6,15,0x24162a);
    s.cut(26,17,84,26,2,0x24152d);s.cut(27,18,82,23,2,0xffba59);
    s.cut(28,19,80,21,1,0x185155);s.box(29,20,78,1,0x379483);
    for(int x:{30,104})s.box(x,29,2,2,px::honey);
    px::stationProps(s,ch,ms,ending);
    // The last postbox stays behind even after the night coach has gone.
    s.oval(269,109,23,3,0x281631);
    s.box(265,82,8,27,0x24182b);s.box(267,84,2,23,0xbe6543);
    s.cut(254,60,30,37,4,0x29172c);s.cut(256,62,26,33,3,0xc34638);
    s.cut(252,55,34,10,3,0x261629);s.cut(254,56,30,7,2,0xe56237);
    s.hline(257,57,24,0xffb552);s.box(259,68,20,5,0x34172b);s.hline(259,73,20,0xff9162);
    px::package(s,262,81,14,10,true);
    bool alone=ending==0||ending==1;
    if(!alone)stationGuest(s,108,111,stop(ch).speaker,ms);
    int x=alone?157:201;
    s.oval(x,112,28,4,0x29162a);
    auto pose=ending==3?px::Pose::Cheer:ending>=0?px::Pose::Read:px::Pose::Hold;
    s.over(px::panda(pose,int(ms/214),ms%3697>3507,uniform),x-25,49);
    for(int x:{29,252})s.glow(x,86,37,27,0xffaf49,.12);
    return s.image;
}
}
void Window::cutscene(QPainter&p){
    bool ending=overlay==M::Ending;
    int ch=ending?12:storyChapter;
    const auto& info=stop(ch);
    qint64 ms=motion();
    auto pic=platform(art,ch,ms,ending?storyIndex:-1,outfit);
    sprite(p,{0,0,1600,902.56},pic);
    glowText(p,{180,103,344,95},info.name,44,white,center,4);
    add(A::Forward,{0,0,1600,900});
    R plaque(587,70,346,59);
    plate(p,plaque,5,alpha(deep,222),brown,3);
    pix(p,pad(plaque,7),ending?"晨湾   ·   06:00":QString("第 %1 站   ·   %2").arg(two(ch),info.time),27,cream,center,2);
    button(p,{1403,53,142,54},A::Skip,G::Fast,ending?"片尾":"跳过","跳过这段对白  ·  Esc");
    R speech(92,612,1416,228);
    frame(p,speech,C("#1a1c34"),true);
    const QStringList epilogue{
        "给最后一个来收信的人。你好。我今天踮起脚，还是差这么一点点才够得着投信口。",
        "我跟岑伯说好了。哪天邮车不开了，就换我骑车去。你要是见到长大的我，记得把这封信给他。",
        "小栗，车钥匙还我吧。门边那辆自行车是豆丁送来的。对了，第一封信要送去哪里？",
        "先去桥底下的修车铺。老板在等他外孙画的恐龙。师傅，明天见！"
    };
    int person=ending?(storyIndex==2?1:0):storyIndex?0:info.speaker;
    QString who=ending&&storyIndex<2?"十年前的小栗":person?speaker(person):"邮差  小栗";
    QString words=ending?epilogue[storyIndex]:storyIndex?info.reply:info.arrival;
    auto portrait=ms%5129>4930?px::face(person,1,outfit):art.faces[person];
    plate(p,{133,645,163,163},7,C("#31354b"),C("#6d4946"),3);
    sprite(p,{133,645,163,163},portrait);
    pix(p,{328,645,650,46},who,28,gold,left,2);
    para(p,{327,700,1095,95},words,27,white,false,40,Qt::AlignLeft);
    for(int j=0;j<(ending?4:2);j++)cut(p,{332.+j*24,800,16,5},0,j<=storyIndex?teal:mute);
    txt(p,{1108,776,305,42},"空格或点击继续",18,sky,right);
    glyph(p,{1440,797+3*std::sin(ms*.007)},21,G::Down,gold);
}
void Window::letterScreen(QPainter& p){
    auto &info=stop(storyChapter);
    R r(386,117,828,562);
    note(p,r,art.paper);
    pix(p,{438,163,566,57},info.name+"的回信",36,brown,left,2);
    txt(p,{440,226,531,41},QString("第 %1 站    %2").arg(two(storyChapter),info.time),21,dim,left,true,2);
    sprite(p,{1019,164,126,144},art.stamps[storyChapter-1]);
    for(int i=0;i<4;i++)line(p,{444.,365.+48*i},{1158.,365.+48*i},C("#e6bb80"),2,true);
    para(p,{445,321,710,179},info.postscript,26,ink,false,48,Qt::AlignLeft);
    sprite(p,{445,549,80,80},art.keepsakes[storyChapter-1]);
    tag(p,{537,566,181,49},green,white,info.postmark,20);
    txt(p,{722,557,317,69},speaker(info.speaker),24,brown,right);
    sprite(p,{1054,535,90,90},art.faces[info.speaker]);
    button(p,{605,726,390,69},A::Forward,G::Mail,storyReplay?"收回信簿":storyChapter==12?"拆开十年前的信":"收好，继续出发","继续  ·  Enter",1);
}
void Window::collection(QPainter&p){
    p.fillRect(R(0,0,1600,900),deep);
    sprite(p,{0,0,1600,900},art.title.frame(motion(),false,outfit));
    p.fillRect(R(0,0,1600,900),C(15,12,34,174));
    button(p,{50,47,161,56},A::Close,G::Prev,"返回","返回  ·  Esc");
    glowText(p,{260,34,669,71},"回信簿",42,white,left,4);
    pix(p,{1048,38,497,66},QString("邮戳   %1 / 12      %2").arg(two(seals()),rank()),27,cream,right,2);
    frame(p,{51,146,749,671},C("#28213a"),true);
    for(int i=0;i<12;i++){
        int ch=i+1;
        bool won=clearedAt(ch)==countIn(ch);
        R r(88+(i%4)*172,184+(i/4)*197,159,186);
        if(ch==chapterView||hot(A::Postcard,ch))
            plate(p,r,6,ch==chapterView?brown:C("#4b3850"),ch==chapterView?gold:mute,3);
        else plate(p,r,6,deep,C("#513449"),2);
        double x=r.center().x();
        if(won)sprite(p,box(x,r.y()+77,105,120),art.stamps[i]);
        else{
            plate(p,box(x,r.y()+77,89,100),3,deck,C("#5a4865"),3);
            if(progress[firstOf(ch)].visited)glyph(p,{x,r.y()+76},37,G::Mail,teal);
            else glyph(p,{x,r.y()+76},29,G::Lock,mute);
        }
        txt(p,box(x,r.y()+158,139,38),two(ch)+"  "+stop(ch).name,19,won?white:sky);
        add(A::Postcard,r,ch,stop(ch).topic);
    }
    auto& info=stop(chapterView);
    bool arrived=progress[firstOf(chapterView)].visited;
    bool won=clearedAt(chapterView)==countIn(chapterView);
    R paper(827,146,718,671);note(p,paper,art.paper);
    pix(p,{868,189,449,51},info.name,36,ink,left,2);
    txt(p,{869,249,495,46},info.time+"    ·    "+info.topic,22,dim,left);
    if(won)sprite(p,{1394,186,98,112},art.stamps[chapterView-1]);
    else txt(p,{1325,192,158,69},QString("%1 / %2").arg(clearedAt(chapterView)).arg(countIn(chapterView)),31,dim,right,true,2);
    line(p,{873,321},{1494,321},C("#c7855a"),2,true);
    if(arrived){
        sprite(p,{867,338,103,103},art.faces[info.speaker]);
        txt(p,{983,357,509,62},speaker(info.speaker),24,brown,left);
        para(p,{873,449,614,135},won?info.postscript:info.arrival,23,ink,false,37,Qt::AlignLeft);
        tag(p,{872,596,239,45},green,white,won?info.postmark:"已到站，等候回信",19);
    }else{
        glyph(p,{1184,444},70,G::Mail,dim,4);
        txt(p,{869,507,621,68},"车还在路上。",25,ink);
    }
    button(p,{866,698,193,62},A::Revisit,G::Play,"到站对白",{},3,arrived,0);
    button(p,{1075,698,189,62},A::Revisit,G::Mail,"读回信",{},3,won,1);
    button(p,{1281,698,220,62},A::Revisit,G::Star,"最后一封信",{},1,seenEnding,2);
    txt(p,{88,831,1430,50},"用方向键或滚轮翻到相邻车站",20,sky);
}
void Window::credits(QPainter& p){
    if(seenEnding&&(storyReplay||creditParent==M::Title))
        sprite(p,{0,0,1600,902.56},px::dawnRide(art.route,reduceMotion?800:clock-popupAt,outfit));
    else sprite(p,{0,0,1600,900},art.title.frame(motion(),true,outfit));
    frame(p,{106,76,849,743},C("#1c1a30"),true);
    sprite(p,{202,123,654,180.66},art.title.emblem);
    pix(p,{133,322,791,53},"最后一班邮车",34,cream,center,5);
    txt(p,{133,378,791,47},"PINE POST   /   NIGHT MAIL",20,warm,center,true,2,3);
    line(p,{212,454},{846,454},brown,2,true);
    const QStringList leftCol{"美术与动画","音乐","字体","开发框架"};
    const QStringList rightCol{"原创像素绘制与角色动作","Sound 生成的四首原创配乐","缝合像素字体   ·   SIL OFL 1.1","C++17   /   Qt 6   /   Windows"};
    for(int i=0;i<4;i++){
        txt(p,{175,477.+46*i,185,44},leftCol[i],20,teal,right);
        txt(p,{391,477.+46*i,500,44},rightCol[i],21,white,left,false);
    }
    pix(p,{145,685,771,70},seenEnding?"谢谢你把这封信送到。":"谢谢你搭上这班车。",28,cream,center,2);
    txt(p,{151,745,760,38},"授权说明随游戏收录于 licenses 文件夹",17,sky);
    button(p,{1223,773,296,63},A::Close,G::Prev,storyReplay?"回到信簿":creditParent==M::Title?"回到标题":"返回设置","返回  ·  Esc",1);
}
} // namespace post
