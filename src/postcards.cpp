#include "pixel.h"
namespace post::px {
QImage face(int person,int blink,int uniform){
    Sheet s(56,56);
    if(person==0){s.over(panda(Pose::Idle,1,blink,uniform),4,4);return s.image;}
    constexpr Color ink=0x25172a,cream=0xffe4b8,shadow=0xc69a7f,
        warm=0x98443a,hair=0x773b3c;
    bool owl=person==1,otter=person==2,hare=person==3;
    Color coat=owl?0x255268:otter?0xd66132:hare?0x327567:0x713148;
    Color base=owl?0x767287:otter?0xc66b42:hare?0xffdfaf:0xb05739;
    Color light=owl?0xc1bec0:otter?0xe18f50:hare?0xfff0d1:0xdf7847;
    s.oval(28,56,20,15,ink);s.oval(28,56,18,14,coat);
    s.poly({{14,45},{26,47},{23,55},{18,52}},blend(coat,cream,.28));
    s.poly({{41,45},{30,47},{33,55},{39,52}},blend(coat,cream,.28));
    s.box(27,48,3,8,ink);
    for(int y:{50,54})s.hline(27,y,2,honey);
    if(owl){
        s.poly({{9,29},{6,11},{17,15},{30,10},{39,15},{50,10},{46,28}},ink);
        s.poly({{10,28},{8,14},{17,17},{38,17},{48,13},{44,29}},base);
        s.oval(28,30,21,18,ink);s.oval(28,30,20,17,base);
        s.oval(28,34,16,13,light);s.oval(28,37,12,10,cream);
        for(int x:{19,37}){
            s.circle(x,30,10,cream);s.circle(x,31,8,shadow);s.circle(x,30,8,0xfff2d0);
            s.oval(x,31,4,5,0xd17832);s.oval(x,31,3,5,ink);
            s.box(x-1,28,2,2,0xffffcd);
            s.hline(x-6,37,12,0x77343c);
        }
        s.poly({{24,33},{32,33},{28,40}},ink);s.poly({{25,33},{31,33},{28,38}},honey);
        s.path({{11,21},{19,23},{25,26}},0xfaf1d8,2);
        s.path({{30,26},{36,23},{43,21}},0xfaf1d8,2);
        s.hline(24,43,8,shadow);s.hline(26,44,4,shadow);
        for(int x:{19,37}){
            for(int i=0;i<56;i++){
                double a=6.283185*i/56;s.pt(x+qRound(8*std::cos(a)),32+qRound(7*std::sin(a)),0x75343d);
            }
            s.hline(x-5,26,5,0xffb947);
        }
        s.hline(26,30,5,0x85343a);
    }else{
        for(int x:{14,42}){
            if(hare){
                s.oval(x+1,14,6,14,ink);s.oval(x+1,14,5,13,base);s.oval(x+1,15,3,10,0xe58c79);
            }else if(otter){
                s.circle(x,22,7,ink);s.circle(x,22,6,base);s.circle(x,22,4,hair);
            }else{
                int d=x==14?1:-1;
                s.poly({{x-6*d,28},{x-5*d,8},{x+9*d,19}},ink);
                s.poly({{x-5*d,25},{x-4*d,11},{x+7*d,19}},light);
                s.poly({{x-3*d,24},{x-2*d,15},{x+4*d,19}},hair);
            }
        }
        s.oval(28,31,19,17,ink);s.oval(28,31,18,16,base);
        s.oval(28,29,17,13,light);
        s.oval(28,37,15,10,shadow);s.oval(28,36,14,10,cream);
        if(!otter&&!hare){
            for(int x:{23,28,33})s.stroke(x,17,x+(28-x)/3,22,hair,2);
            for(int x:{10,42})for(int y:{30,34})s.hline(x,y,5,hair);
        }
        for(int x:{19,37}){
            if(!blink){s.oval(x,31,2,4,ink);s.pt(x-1,29,cream);}
            else{s.hline(x-2,31,5,ink);s.pt(x+2,30,ink);}
            s.hline(x-3,36,5,0xf78364);
            s.hline(x-2,24,4,otter?cream:warm);
        }
        s.oval(28,35,4,2,ink);s.hline(26,34,3,hare?0xf58577:0x9d6762);
        s.vline(28,37,3,ink);s.path({{24,39},{26,40},{28,39},{30,40},{32,39}},hair);
        for(int i:{-1,1})for(int j=0;j<2;++j)s.stroke(28+i*11,38+j,28+i*19,37+j*4,hair);
        if(otter){
            s.path({{7,31},{7,21},{12,13},{18,11},{38,11},{46,17},{48,32}},ink,2);
            s.hline(16,12,22,0x4c7884);
            for(int x:{5,44}){s.cut(x,25,8,13,2,ink);s.box(x+1,27,6,9,0x33576e);s.vline(x+3,27,7,0x81cabb);}
            s.path({{45,35},{44,41},{37,44}},ink);s.oval(36,44,3,1,ink);
        }else if(hare){
            s.cut(16,17,26,7,3,ink);s.cut(17,17,24,6,3,0x1c7c64);s.hline(19,17,19,0x60c883);
            s.cut(17,46,23,5,2,0x9d2930);s.hline(19,47,18,0xff6d32);
        }else{
            s.cut(18,44,21,6,2,0xdc9c3c);s.hline(22,47,14,0xfbd267);
            for(int x:{20,34})s.oval(x,31,6,5,ink);
            for(int x:{20,34}){s.oval(x,31,5,4,cream);s.oval(x,31,2,3,ink);s.pt(x,30,paper);}
            s.hline(26,30,3,ink);
        }
    }
    if(owl){
        s.cut(11,6,34,12,5,ink);s.cut(12,7,32,10,4,0x1c4a62);
        s.hline(16,8,22,0x3c8393);s.cut(13,14,30,6,2,ink);
        s.hline(14,15,28,honey);s.hline(17,18,22,0x2e6177);
        s.circle(28,12,4,ink);s.circle(28,12,3,honey);s.hline(26,11,5,cream);
        s.box(27,12,3,2,0xc66537);
    }
    return s.image;
}
QImage stamp(int station){
    Sheet s(44,50);Dice d(871+station);
    constexpr Color dark=0x261c38;
    constexpr Color tints[]{0xe6583d,0x34947a,0x5083bf,0xd16b37,0x35865c,0x33818b,0x555a9f,0xa8484f,0x4a81ac,0xc46865,0xd8753d,0xcf4537};
    Color tone=tints[station-1];
    for(int i=1;i<41;i+=6){s.box(i,0,4,50,paper);s.box(0,i,44,4,paper);}
    s.box(0,43,44,4,paper);s.box(2,2,40,46,paper);s.box(3,3,38,44,tone);
    s.box(4,4,36,42,paper);s.box(5,5,34,40,tone);
    for(int j=0;j<28;j++)s.hline(6,j+6,32,blend(blend(tone,dark,.44),honey,j/34.));
    s.circle(29,14,5,paper);s.hline(23,15,8,gold);
    for(int k=0;k<8;k++)s.pt(d(6,35),d(6,19),paper);
    s.poly({{6,29},{16,17},{27,28},{36,20},{37,36},{6,36}},blend(tone,dark,.55));
    s.poly({{11,23},{16,17},{21,23},{17,21},{15,23},{14,21}},paper);
    if(station==4||station==7||station==12){
        s.box(6,29,32,7,0x23546b);
        for(int k=0;k<10;k++)s.hline(d(6,33),d(30,35),d(1,4),honey);
        s.box(13,17,7,14,paper);s.box(13,22,7,4,0xdf4a37);s.box(12,14,9,5,dark);
        s.box(13,15,7,3,gold);s.poly({{11,13},{16,9},{21,13}},tone);
    }else if(station==2||station==3||station==8||station==10||station==11){
        s.box(11,24,21,12,0x7f363f);s.poly({{8,24},{16,15},{28,15},{34,24}},dark);
        s.poly({{10,24},{16,17},{22,24}},tone);
        s.box(27,12,3,8,dark);
        for(int x:{13,18,25,29})s.box(x,26,2,4,gold);
        s.hline(8,24,25,station==10?paper:honey);
        s.box(15,31,5,5,dark);
    }else{
        for(int x:{10,20,28,34})spruce(s,x,36,d(9,23),dark,tone,d);
        if(station==6)for(int k=0;k<16;k++)s.pt(d(7,36),d(18,34),honey);
    }
    s.hline(6,36,32,paper);s.hline(11,40,8,paper);s.hline(25,40,8,paper);
    s.poly({{20,40},{22,38},{24,40},{22,42}},paper);
    return s.image;
}
} // namespace post::px
namespace post::px {
QPoint stationPoint(int chapter){
    const QPoint pts[]={{39,44},{114,31},{193,45},{265,33},{272,98},{198,112},
                        {124,98},{42,108},{40,167},{111,178},{189,166},{264,182}};
    return pts[std::clamp(chapter,1,12)-1];
}
QImage railMap(){
    Sheet s(320,220);Dice d(7392);
    for(int y=0;y<s.h;y++){
        s.hline(0,y,s.w,blend(0x254c6c,0x163251,y/220.));
        for(int i=0;i<5;i++){int x=d(310);s.hline(x,y,d(2,11),d.one(2)?0x2f5b74:0x193d59);}
    }
    for(int x=0;x<s.w;x++){
        int north=int(-6+12*std::sin(x*.05)+std::cos(x*.27)*3+std::max(0,x-199)*.37)+d(-1,1);
        int south=int(244+std::sin(x*.096)*6+std::sin(x*.024)*8-std::max(0,x-115)*.27)+d(-2,2);
        for(int y=north;y<=south;y++){
            double f=std::sin(x*.048+y*.019)+.55*std::sin(y*.097-x*.083)+.34*std::sin(x*.21+y*.14);
            Color c=f>1.1?0x2f685e:f>.07?0x255d56:f>-.8?0x255151:0x20484c;
            if(std::min(y-north,south-y)<3)c=0x418074;
            if(d.one(5))c=blend(c,0x123642,.21);
            s.pt(x,y,c);
        }
    }
    for(int y=0;y<s.h;y++){
        int x=int(145+12*std::sin(y*.07)+11*std::cos(y*.026));
        for(int i=-1;i<=1;i++){
            int k=i==1?27:0;
            s.hline(x-6+i,y,13+k/9,0x42817c);s.hline(x-4+i,y,9,0x214867);
            if(d.one(3))s.hline(x+d(-2,1),y,3,0x417b8c);
        }
    }
    for(auto q:{QPoint(23,13),QPoint(182,27),QPoint(89,135),QPoint(201,91),QPoint(273,148),QPoint(32,212)}){
        int x=q.x(),y=q.y();
        for(int i=0;i<5;i++){
            int a=x+d(-22,22),b=y+d(-10,11),h=d(11,23);
            s.poly({{a-h,b},{a,b-h},{a+h,b}},0x163040);
            s.poly({{a-h+3,b-1},{a,b-h+2},{a+h-2,b-1}},0x395a6a);
            s.poly({{a+2,b-h+6},{a+3,b-4},{a+h-3,b-1}},0x243c55);
            s.poly({{a-h/2,b-h/2},{a,b-h},{a+h/2,b-h/2},{a+1,b-h/2-3},{a-2,b-h/2}},0xa7d1c7);
            s.path({{a-h/2,b-h/2},{a,b-h},{a+1,b-h+2}},0xe0edce);
        }
    }
    for(int i=0;i<75;i++){
        int x=d(0,308),y=d(4,216);
        if((x>212&&(y<21||y>189))||std::abs(x-145)<15)continue;
        for(int j=0;j<6;j++)spruce(s,x+d(-9,8),y+d(-3,5),d(6,14),0x133b41,0x518459,d,-1);
    }
    for(int i=1;i<=12;i++){
        auto pt=stationPoint(i);int x=pt.x(),y=pt.y();
        int dir=(i==1||i==5||i==9||i==4)?1:-1;
        for(int j=0;j<4;j++){
            int a=x+dir*(12+d(11)),b=y+d(-9,1);
            s.box(a,b,7,6,0x33263b);s.box(a+1,b,5,5,0xa25a47);
            s.poly({{a-1,b},{a+3,b-4},{a+7,b}},0x54243e);s.stroke(a-1,b,a+3,b-4,0xef8a58);
            s.box(a+2,b+1,2,2,honey);
        }
        if(i==12)break;
        auto b=stationPoint(i+1);
        double len=std::hypot(b.x()-x,b.y()-y);
        double nx=(b.y()-y)/len,ny=(x-b.x())/len;
        for(int j=0;j<=int(len);j++){
            double f=j/len,offset=std::sin(f*3.14159)*(i%2?-7:9);
            int xx=qRound(x+(b.x()-x)*f+nx*offset),yy=qRound(y+(b.y()-y)*f+ny*offset);
            s.circle(xx,yy,3,0x172134);
            if(j%4==0)s.stroke(xx-3*nx,yy-3*ny,xx+3*nx,yy+3*ny,0x855547);
        }
        for(int j=0;j<=int(len);j++){
            double f=j/len,offset=std::sin(f*3.14159)*(i%2?-7:9);
            for(int u:{-1,1})s.pt(qRound(x+(b.x()-x)*f+nx*(offset+u)),qRound(y+(b.y()-y)*f+ny*(offset+u)),0xb89c76);
        }
    }
    for(int i=0;i<14;i++)for(int y=0;y<220;y++){
        s.tint(i,y,0x131b33,.025*(14-i));s.tint(319-i,y,0x131b33,.025*(14-i));
    }
    return s.image;
}
} // namespace post::px
