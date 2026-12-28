#include "atelier.h"
#include <QPainterPath>

namespace post::depot {
using K=yard::Kind;
namespace {
using namespace px;
constexpr Color mahogany=0x512b38,plank=0x78393a,copper=0xc0653b,rust=0x913e32,grey=0x3b4257,pine=0x173542;
void boards(Sheet& s,int y,Dice& d){
    for(int i=0;y<156;y+=9,++i){
        Color c=blend(mahogany,plank,d(58)/100.);
        s.box(0,y,294,9,c);s.hline(0,y,294,0x301d30);s.hline(0,y+1,294,blend(c,copper,.25));
        for(int x=(i*43)%81;x<294;x+=81){
            s.vline(x,y+1,8,0x342235);s.pt(x-2,y+4,0xb26a49);
            for(int j=0;j<5;j++)s.hline(x+d(61),y+d(2,8),d(3,18),blend(c,night,.21));
        }
    }
}
void pendant(Sheet& s,int x,int y){
    s.box(x-1,0,3,y,0x21172a);s.vline(x,0,y,0x9f5030);
    s.glow(x,y+3,39,44,0xff8534,.37);
    s.circle(x,y+3,4,honey);s.circle(x,y+3,3,paper);
    s.poly({{x-11,y+1},{x-4,y-5},{x+4,y-5},{x+11,y+1}},0x321d2a);
    s.poly({{x-9,y},{x-4,y-4},{x+4,y-4},{x+9,y}},0xbb5826);
    s.box(x-2,y-7,5,3,0x612a2e);s.hline(x-1,y-7,2,honey);
    s.hline(x-12,y+1,25,0xffae39);s.hline(x-8,y+2,17,gold);s.hline(x-6,y-2,5,honey);
    s.glow(x,y+6,18,18,0xffbb47,.34);
}
void shelfRoom(Sheet& s,Dice& d,bool library){
    // High shelves, boxes with tie string and five colours of book spines.
    s.box(0,0,294,156,0x2d1b30);
    for(int row=0;row<6;row++){
        int y=row*23;
        for(int i=0;i<5;i++){
            int x=i*60-2;
            s.box(x,y,58,22,0x2a192c);s.box(x,y+8,58,14,0x3e2231);
            if(library){
                constexpr Color hues[]={0x375964,0x7c3943,0x935431,0x4f4359,0x38625a};
                for(int j=x+3;j<x+53;){
                    int w=d(3,6),h=d(11,19);
                    Color c=hues[d(5)];
                    s.box(j,y+22-h,w,h,c);s.vline(j,y+22-h,h,blend(c,paper,.17));
                    s.hline(j,y+24-h,w,blend(c,gold,.51));s.hline(j,y+19,w,blend(c,honey,.55));
                    if(d.one(2))s.box(j+1,y+26-h,w-2,3,blend(c,paper,.4));
                    j+=w+1+d.one(5)*3;
                }
            }else{
                for(int j=x+3;j<x+45;){
                    int w=d(12,23),h=d(9,17);
                    if(!d.one(5))package(s,j,y+22-h,w,h,d.one(6));
                    j+=w+1;
                }
            }
            s.box(x-2,y,6,23,0x542632);s.vline(x-2,y,23,0xa75439);
            s.box(x,y+22,60,3,0x633034);s.hline(x,y+22,60,0xc36c3d);
        }
    }
    {QPainter p(&s.image);p.fillRect(s.image.rect(),QColor(11,12,36,library?121:84));}
    boards(s,133,d);
    if(library){
        for(int x:{0,269}){
            s.box(x,0,25,136,0x351f31);s.box(x+4,0,17,136,plank);
            for(int j:{4,8,16})s.vline(x+j,0,132,0xa24a33);
            for(int y:{0,119,129}){s.cut(x-3,y,31,8,2,mahogany);s.hline(x-2,y+1,29,copper);s.hline(x,y+3,25,honey);}
        }
        for(int side:{-1,1})for(int j=0;j<35;++j){
            int x=side>0?293-j:j;
            s.vline(x,0,std::max(1,58-j*2),side>0?0x212236:0x242335);
        }
    }else{
        s.box(83,0,128,132,0x25182d);
        for(int j=0;j<10;j++){
            s.box(84+j*13,0,12,133,0x283440);
            s.vline(84+j*13,0,133,0x39434d);
        }
        for(int i=0;i<2;i++){
            int x=11+i*211;
            package(s,x,120,31,18);package(s,x+31,116,25,22);
            package(s,x+21,102,23,16);
        }
    }
    pendant(s,45,18);pendant(s,249,18);
}
void skyWindow(Sheet& s,int region,int bottom,Dice& d){
    Horizon h;h.load(region);
    h.paint(s,0,bottom-96,294,96,8170);
    for(int y=0;y<bottom-96;y++)s.hline(0,y,294,blend(0x14162e,0x272c4b,double(y)/66));
    for(int j=0;j<65;++j)s.pt(d(294),d(40),blend(0x363a60,paper,d(35)*.01));
}
void platform(Sheet& s,Dice& d,bool railcar){
    skyWindow(s,railcar?4:2,96,d);
    s.box(0,83,294,56,0x202337);
    for(int x=-2;x<300;x+=12){
        s.box(x,72,2,16,0x18172e);s.hline(x,73,12,0x15172d);
        s.hline(x,79,12,0x13152a);s.hline(x,72,12,0xc27349);
    }
    if(railcar){
        for(int x:{34,253}){
            s.box(x,6,4,80,0x181526);s.vline(x+1,6,80,0x5a3842);
            for(int h:{15,26}){s.box(x-12,h,28,3,0x15192c);for(int i:{-9,-5,6,10})s.box(x+i,h-3,2,4,0x252637);}
        }
        for(int i:{13,24})for(int x=-1;x<295;x++){
            double t=(x-34)/219.;
            s.pt(x,i+qRound(t*(1-t)*56),0x16162b);
        }
        for(int y:{93,118}){
            for(int x=-4;x<295;x+=12)s.box(x,y+1,8,6,0x513544);
            s.box(0,y,294,3,0x130e22);s.hline(0,y,294,0xb88363);
        }
        boards(s,127,d);
    }else{
        boards(s,96,d);
        for(int x:{10,275}){
            s.box(x,0,9,101,line);s.box(x+1,0,6,100,0x304855);s.vline(x+2,0,100,0x52716f);
            s.cut(x-4,85,16,17,2,0x17172a);s.box(x-3,86,14,3,copper);
            for(int t:{-1,1})s.stroke(x+4,36,x+t*35,4,line,4);
        }
        for(int x=0;x<294;x+=10){
            s.box(x,0,10,9,0x2c293d);s.vline(x,0,8,0x644054);
            s.cut(x,6,10,7,2,x%20?0x7e343a:0xbb6644);
            s.hline(x+2,10,6,0xf09d53);
        }
        s.box(0,105,294,9,0x16172a);s.hline(0,105,294,0xf5a14d);
        for(int x=0;x<294;x+=11)s.stroke(x+3,107,x-1,111,0xb55638,2);
        pendant(s,42,28);pendant(s,252,28);
    }
}
void crane(Sheet& s,Dice& d){
    skyWindow(s,7,96,d);
    for(int y=96;y<156;y++){
        s.hline(0,y,294,blend(0x293449,night,(y-96)/63.));
        for(int j=0;j<18;j++)s.hline(d(294),y,d(2,7),d.one(9)?0xae6354:0x3f475c);
    }
    {QPainter p(&s.image);p.fillRect(s.image.rect(),QColor(10,14,39,86));}
    for(int x:{4,271}){
        for(int y=1;y<130;y+=18){
            s.stroke(x,y,x+15,y+18,0x291f32,3);
            s.stroke(x+15,y,x,y+18,0x291f32,3);
            s.stroke(x,y,x+15,y+18,0x9b5432);
        }
        for(int j:{x,x+15}){s.box(j,0,4,151,line);s.vline(j+1,0,142,0xc66e37);}
        s.box(x-3,127,25,27,line);
    }
    for(int x=0;x<294;x+=22){
        s.stroke(x,-1,x+10,10,mahogany,3);s.stroke(x+10,10,x+22,0,mahogany,3);
        s.stroke(x+10,10,x+22,0,0xc58036);
    }
    s.box(0,10,294,6,0x292030);s.hline(0,10,294,0xfeb646);
    for(int x=0;x<294;x+=11)s.stroke(x,11,x-3,14,0x9d612e,2);
    s.cut(126,0,42,18,3,line);s.cut(128,1,38,15,2,copper);
    for(int x:{137,157}){
        s.circle(x,8,6,line);s.circle(x,8,4,grey);s.circle(x,8,2,honey);
        s.vline(x,15,10,line);
    }
    s.box(134,23,27,3,night);
    for(int x:{13,279}){s.glow(x,17,20,20,0xff6219,.4);s.circle(x,17,2,honey);s.pt(x,17,paper);}
}
void counters(Sheet& s,Dice& d,bool keys){
    boards(s,0,d);
    if(keys){
        // Twin reels, hand-cranked rollers, pilot lamps and a dark enamel case.
        for(int x:{27,266}){
            for(int j=0;j<3;j++)s.path({{x+j,8},{x+j,3},{147,3},{147,17}},j==1?copper:line);
            for(int r:{22,20,17,16,13,6,5,2})
                s.circle(x,27,r,r%2?0xb0693e:r==20?0x463346:0x1c1a31);
            for(int i=0;i<6;i++)s.circle(x+qRound(12*std::cos(1.0472*i)),27+qRound(12*std::sin(1.0472*i)),3,0x422d37);
        }
        s.cut(6,35,282,113,5,0x1c1528);s.cut(8,36,278,109,4,0x315159);
        s.cut(10,38,274,105,4,0x193846);s.hline(15,38,264,0x668179);
        for(int y:{50,82,114}){
            s.cut(15,y,264,22,3,0x10172a);s.hline(18,y+21,258,0x48716c);
            for(int x:{9,277}){
                s.cut(x,y-3,8,27,2,line);s.box(x+1,y-2,6,25,0x935034);
                s.box(x+2,y-1,3,23,0xffc962);s.vline(x+4,y,21,0xffdf94);
            }
        }
        for(int x=26;x<275;x+=9){s.box(x,147,6,5,line);s.hline(x+1,148,4,0xc97c4b);}
    }else{
        s.box(10,35,274,85,0x231724);s.box(13,38,268,79,0x834331);
        s.box(16,40,262,74,0x161b2e);
        for(int i:{0,1}){
            int x=i?212:10;
            s.cut(x,9,72,22,2,line);s.cut(x+2,10,68,19,2,0x2a3444);
            for(int j=0;j<7;j++){
                int cx=x+9*j+8;
                s.circle(cx,19,4,night);s.circle(cx,19,3,j%3?0x733133:0x226259);
                s.pt(cx-1,18,j%3?0xff9161:0xb0e9ac);
            }
        }
        for(int y:{38,116})s.hline(13,y,268,0xce6c38);
        for(int x:{7,283}){s.box(x,32,4,95,line);s.vline(x+1,32,95,0xef9a51);}
    }
}
void mountainMap(Sheet& s,Dice& d){
    // North ridge, waterfall, bridge over the estuary and little contour lines.
    s.box(0,0,294,156,0x193946);
    for(int j=0;j<75;j++){
        int x=d(294),y=d(151),r=d(8,34);
        s.oval(x,y,r,r/2,d.one(2)?0x1e454b:0x1c4048);
    }
    for(int i=0;i<66;i++){
        int y=d(156),x=d(294);
        s.hline(x,y,d(3,14),0x2b4d4d);
        if(d.one(2))s.hline(x+5,y+2,d(2,6),0x32514e);
    }
    for(int y=0;y<156;y++){
        int x=134+qRound(17*std::sin(.082*y))+y/3;
        int w=8+y/15;
        s.hline(x-2,y,w+4,0x386464);s.hline(x,y,w,0x173150);
        if(d.one(3))s.hline(x+d(5),y,d(3,7),0x39718a);
    }
    for(int i=0;i<37;i++){
        int x=d(294),y=i<16?d(16,33):d(156),h=d(9,26),w=h+d(7);
        if(i>=16&&x>45&&x<250&&y<133)continue;
        s.poly({{x-w,y},{x,y-h},{x+w,y}},0x182c42);
        s.poly({{x-w,y},{x,y-h},{x-4,y-7},{x+1,y}},0x364858);
        s.poly({{x-w/2,y-h/2},{x,y-h},{x+w/3,y-h*2/3},{x+2,y-h+4},{x-3,y-h+7},{x-4,y-h+5}},0x658585);
    }
    for(int i=0;i<115;i++){
        int x=d(294),y=d(156);
        if(x>60&&x<233&&y>20&&y<138&&!d.one(5))continue;
        spruce(s,x,y,d(6,14),0x142d39,0x3d7462,d);
    }
    for(int i=0;i<19;i++){
        int x=d(294),y=d(156);s.box(x,y,2,2,0xd58e52);s.glow(x,y,7,6,0xffb558,.23);
    }
    s.path({{260,9},{260,24},{257,19},{260,9},{263,19},{260,17}},0xdaae67);
}
void grove(Sheet& s,Dice& d){
    for(int y=0;y<156;y++)s.hline(0,y,294,blend(0x18142e,y<105?0x563350:0x24213b,y/148.));
    for(int j=0;j<152;j++)s.pt(d(294),d(124),blend(0x553a62,paper,d(70)*.01));
    s.glow(229,25,60,44,0xffab63,.29);s.circle(229,25,14,0xf4bd7c);s.circle(228,24,13,0xffdd99);
    for(int j=0;j<11;j++)s.hline(d(196,243),d(29,43),d(8,34),0x95606a);
    for(int i=0;i<120;i++)spruce(s,d(294),d(132,174),d(29,84),0x21203b,0x422c4d,d);
    s.box(0,138,294,18,night);
    for(int i=0;i<2;i++){
        Sheet tree(294,156);
        tree.poly({{0,0},{8,0},{16,28},{22,53},{42,90},{32,126},{61,144},{0,155}},0x131127);
        tree.path({{8,15},{20,50},{33,77},{51,61},{62,40},{97,23},{106,12}},0x171329,6);
        tree.path({{31,90},{19,60},{24,49},{65,24},{80,25}},0x171329,4);
        tree.path({{26,117},{41,84},{64,82},{77,71}},0x171329,3);
        tree.path({{29,120},{39,90},{34,79},{44,70},{52,64},{64,44},{98,26}},0x8b3c46);
        tree.path({{49,65},{63,43},{80,34}},0xf78c4a);
        tree.path({{0,27},{12,50},{7,72},{15,103},{5,137}},0x351b34,3);
        for(int j=0;j<236;j++){
            int x=d(134),y=d(42)-16;
            if(x>79&&y>12)continue;
            auto c=d.one(3)?0x4d213b:0x281832;
            tree.oval(x,y,d(3,13),d(3,9),c);
        }
        for(int j=0;j<245;j++){
            int x=d(126),y=d(53)-x/6;
            if(y<0||!tree.rgb(x,y-2))continue;
            tree.box(x,y,d(1,4),d(1,2),d.one(4)?0xbf4741:0x862d3e);
            if(d.one(7))tree.pt(x,y+2,0xff9866);
        }
        s.over(tree.image,0,0,i);
    }
    for(int x:{19,274}){
        s.vline(x,13,28,0xda8c40);s.glow(x,43,16,25,0xff6929,.4);
        s.cut(x-4,38,9,12,3,0xae3330);s.cut(x-2,38,5,12,1,0xff6432);
        s.hline(x-3,38,7,honey);s.hline(x-3,49,7,honey);s.vline(x,50,6,honey);
    }
    for(int j=0;j<174;j++){
        int x=d(294),y=d(130,158);
        s.stroke(x,y,x+d(-3,3),y-4,d.one(4)?0x894247:0x282139);
        if(d.one(5))s.hline(x,y-6,2,d.one(2)?gold:0xd34b4b);
    }
}
QImage compose(K k){
    Sheet s(294,156);Dice d(471947+17*int(k));
    switch(k){
    case K::Stack:case K::Archive:shelfRoom(s,d,k==K::Archive);break;
    case K::Queue:case K::Chain:platform(s,d,k==K::Chain);break;
    case K::Telegraph:case K::Hash:counters(s,d,k==K::Telegraph);break;
    case K::Heap:crane(s,d);break;
    case K::Rail:mountainMap(s,d);break;
    case K::Tree:grove(s,d);break;
    default:break;
    }
    return s.image;
}
} // namespace
using namespace paint;
void scene(QPainter& p,R r,K k,qint64 ms){
    static std::array<QImage,yard::count> rooms;
    auto& bg=rooms.at(int(k));if(bg.isNull())bg=compose(k);
    sprite(p,r,bg);
    p.save();p.setClipRect(r,Qt::IntersectClip);
    p.translate(r.topLeft());p.scale(r.width()/294,r.height()/156);
    if(k==K::Tree||k==K::Archive||k==K::Stack){
        for(int j=0;j<22;j++){
            int x=px::mod(j*97+qRound(3*std::sin(.001*ms+j)),294);
            int y=px::mod(j*23-int(ms/(120+j*4)),156);
            auto a=int(133+105*std::sin(ms*.002+j));
            p.fillRect(R(x,y,1+(j%5==0),1),alpha(j%3==0?orange:cream,a));
        }
    }else if(k==K::Heap||k==K::Rail){
        for(int x:{13,279})p.fillRect(R(x-1,15,2,2),alpha(white,ms%1860>1280?229:20));
    }
    p.restore();
}
} // namespace post::depot
