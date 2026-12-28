#include "pixel.h"

namespace post::px {
namespace {
constexpr Color plank=0x9b4b38,plankHi=0xe18c49,plankShade=0x623343,trim=0xffca73,
                bottle=0x144753,tile=0x24665f,steel=0x56778a,ice=0xafe1ea,redbox=0xbe3531;
void rim(Sheet& s,int x,int y,int r,int n,Color color){
    for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j){
        int d=i*i+j*j;
        if(d>=((r-n)*(r-n)+(r-n))&&d<=r*r+r)s.pt(x+i,y+j,color);
    }
}
void platformTable(Sheet& s,int x,int width,int y=90){
    s.oval(x+width/2,108,width/2+5,2,0x311f33);
    for(int left:{x+4,x+width-8}){
        s.box(left,y,6,109-y,line);s.box(left+1,y,3,107-y,plank);s.vline(left+1,y,107-y,plankHi);
    }
    s.box(x+5,y+10,width-9,4,line);s.hline(x+6,y+11,width-11,plank);
    s.cut(x,y,width,8,2,line);s.box(x+2,y+1,width-4,5,plankShade);
    s.box(x+1,y+1,width-2,3,plank);s.hline(x+2,y+1,width-4,trim);
    s.hline(x+7,y+2,width/3,plankHi);s.hline(x+width-11,y+2,6,plankHi);
}
void parcelBox(Sheet& s,int x,int y,int w,int h,Color sides){
    s.cut(x,y,w,h,1,line);
    s.box(x+2,y+1,w-4,h-3,sides);
    s.box(x+2,y+h-5,w-4,3,blend(sides,line,.4));
    for(int side:{x+3,x+w-7}){
        s.box(side,y+2,4,h-4,blend(sides,line,.33));s.vline(side+1,y+2,h-5,plankHi);
        s.pt(side+2,y+h-3,line);
    }
    s.hline(x+2,y+1,w-4,trim);
    s.box(x-1,y+3,w+2,4,line);s.box(x,y+4,w,2,plank);
    s.hline(x+2,y+4,w-4,plankHi);s.hline(x+w/2-3,y+6,7,line);
}
void signal(Sheet& s,int x,int y,qint64 ms,bool green=false){
    s.cut(x-5,y-16,11,17,2,line);
    s.box(x-3,y-14,7,12,plank);s.hline(x-4,y-14,9,trim);
    s.box(x-3,y-12,7,8,green?mint:amber);
    s.box(x-2,y-11,5,6,green?sprig:honey);
    s.box(x-1,y-10,3,5,paper);
    s.box(x-6,y-3,13,4,line);s.hline(x-5,y-2,11,plankHi);
    s.glow(x,y-9,18,21,green?0x42ffbf:0xff7a21,.41+.09*std::sin(.005*ms));
}
void kettle(Sheet& s,int x,int y,qint64 ms){
    s.path({{x-6,y-12},{x-6,y-17},{x-3,y-20},{x+3,y-20},{x+6,y-17},{x+6,y-10}},line,2);
    s.hline(x-3,y-20,6,trim);
    s.poly({{x-6,y-8},{x-14,y-13},{x-10,y-4},{x,y-2}},line);
    s.path({{x-12,y-11},{x-9,y-6},{x-5,y-6}},plankHi,2);
    s.oval(x,y-7,10,8,line);s.oval(x,y-7,8,6,plank);s.oval(x-1,y-9,7,4,plankHi);
    s.box(x-6,y-10,3,4,trim);s.hline(x-4,y-11,2,paper);
    s.box(x-6,y-15,13,4,line);s.hline(x-5,y-14,11,honey);s.box(x-1,y-17,3,2,line);
    for(int j=0;j<2;++j)for(int i=0;i<17;i++){
        int delta=mod(j*10+int(ms/98)+i,23);
        int q=x-13+qRound(std::sin(delta*.47+ms*.003+j*2)*(1+i/12.));
        for(int k=-1;k<2;++k)s.tint(q+k,y-14-delta,0xffedd3,.36*(1-delta/24.)*(k?.5:1));
    }
}
void paperBoat(Sheet& s,int x,int y){
    s.poly({{x-11,y-8},{x-5,y-7},{x+2,y-15},{x+6,y-7},{x+12,y-9},{x+7,y},{x-6,y}},line);
    s.poly({{x-5,y-6},{x+2,y-13},{x+2,y-4}},paper);
    s.poly({{x+3,y-11},{x+5,y-6},{x+3,y-4}},plankHi);
    s.poly({{x-9,y-6},{x-1,y-4},{x+9,y-7},{x+6,y-2},{x-5,y-2}},trim);
    s.stroke(x-1,y-4,x+8,y-7,paper);
    s.stroke(x-8,y-6,x-1,y-4,amber);
}
}
// Side view. Wheel and crank angles are independent of the rider's frame.
void bicycle(Sheet& s,int x,int y,double angle,bool mail){
    s.oval(x,y,32,2,0x2a1928);
    auto bar=[&](int u,int v,int a,int b,Color color){
        s.stroke(x+u-1,y+v-1,x+a-1,y+b-1,line,4);
        s.stroke(x+u,y+v,x+a,y+b,color,2);
    };
    for(int offset:{-18,18}){
        int mx=x+offset,my=y-12;
        for(int k=0;k<5;++k){
            double theta=angle+.62831853*k;
            int a=qRound(std::cos(theta)*10),b=qRound(std::sin(theta)*10);
            s.stroke(mx-a,my-b,mx+a,my+b,0x655565);
        }
        rim(s,mx,my,12,3,line);rim(s,mx,my,10,1,0xb8b7a2);
        s.circle(mx,my,3,line);s.circle(mx,my,1,trim);
    }
    bar(-18,-12,-11,-34,0x3fb193);bar(1,-12,-12,-23,mint);
    bar(1,-12,18,-12,bottle);bar(1,-12,7,-30,mint);
    bar(6,-27,18,-12,0x258174);bar(-11,-26,7,-26,mint);
    s.hline(x-11,y-26,17,sprig);
    s.cut(x+1,y-33,13,5,2,line);s.hline(x+3,y-32,10,plankHi);
    s.path({{x-13,y-31},{x-13,y-36},{x-10,y-38},{x-6,y-38}},line,3);
    s.hline(x-11,y-37,6,trim);
    s.circle(x-10,y-38,3,line);s.circle(x-10,y-38,2,honey);s.pt(x-11,y-39,paper);
    s.circle(x+2,y-12,5,line);s.circle(x+2,y-12,3,steel);
    for(int k:{-1,1}){
        int px=x+2+k*qRound(5*std::cos(angle*.5)),py=y-12+k*qRound(5*std::sin(angle*.5));
        s.stroke(x+2,y-12,px,py,line,2);
        s.box(px-2,py,6,2,line);s.hline(px-1,py,4,honey);
    }
    s.poly({{x-30,y-34},{x-14,y-34},{x-16,y-24},{x-28,y-24}},line);
    if(mail)package(s,x-29,y-39,14,9,true);
    s.box(x-27,y-33,11,8,plank);s.hline(x-30,y-34,16,trim);
    for(int i=0;i<4;++i)if(i!=2)s.vline(x-27+i*3,y-32,7,plankHi);
    s.hline(x-28,y-29,12,plankShade);s.hline(x-26,y-27,10,honey);
}
void stationProps(Sheet& s,int ch,qint64 ms,int ending){
    Dice d(9203+ch);
    switch(ch){
    case 1:
        for(int k=0;k<3;k++)package(s,23+17*k,91+d(3),24,17);
        package(s,31,79,26,14);
        s.stroke(65,42,65,61,line,2);
        s.vline(65,43,18,plankHi);
        s.over(souvenir(1),49,56);
        s.box(65,59,2,5,plankShade);s.pt(65,63,trim);
        break;
    case 2:case 12:
        bicycle(s,49,109,ch==2?.32:1.8,ch==2||ending==3);
        if(ch==12){
            for(int k=0;k<5;k++)s.vline(14+k*2,99+d(4),10,0x437857);
            for(int k=0;k<5;k++)s.circle(14+k*2,99+d(3),1,k%2==0?honey:paper);
        }
        break;
    case 3:
        platformTable(s,18,57);
        paperBoat(s,31,89);
        paperBoat(s,55,89);
        package(s,34,100,28,12,true);
        break;
    case 4:{
        s.oval(44,108,32,2,charcoal);
        for(int x:{24,65}){
            s.box(x-4,63,10,46,line);s.box(x-2,65,6,41,plank);
            s.vline(x-2,67,37,plankHi);s.box(x-6,62,14,6,line);s.hline(x-4,63,10,trim);
            for(int i=0;i<3;i++)s.hline(x-5,78+i*2,12,trim);
        }
        s.path({{25,77},{39,82},{50,82},{66,77}},line,3);
        s.path({{25,77},{39,82},{50,82},{66,77}},trim);
        for(int n=0;n<4;n++)rim(s,44,90,14-n,1,n==0||n==3?line:redbox);
        rim(s,44,90,10,2,amber);rim(s,44,90,8,1,line);
        for(int k:{-1,1})for(int j=0;j<2;j++){
            int x=44+(j?11*k:0),y=90+(j?0:11*k);
            s.box(x-3,y-3,6,6,line);s.box(x-2,y-2,5,5,paper);
        }
        signal(s,24,62,ms,true);signal(s,65,62,ms+367);
        break;
    }
    case 5:
        for(int x:{28,52}){
            parcelBox(s,x-9,92,20,17,0xa45b33);
            int h=x==28?39:27;
            spruce(s,x,93,h,0x183742,0x45a182,d);
            for(int k=0;k<4;k++)s.box(x+d(-5,4),88-d(h/2),2,2,k%2?honey:0xeb7f41);
        }
        signal(s,69,108,ms);break;
    case 6:
        parcelBox(s,22,89,39,20,0x834339);
        s.poly({{17,67},{66,67},{62,75},{53,78},{51,84},{60,88},{26,88},{32,84},{31,78},{24,76}},line);
        s.poly({{20,69},{63,69},{59,74},{51,76},{48,85},{31,86},{35,84},{33,76},{24,73}},0x4e5169);
        s.hline(20,69,43,ice);s.box(29,70,32,3,steel);
        s.stroke(59,61,72,87,line,4);s.stroke(60,61,73,87,plankHi,2);
        s.cut(48,54,21,10,2,line);s.box(50,56,17,5,steel);s.hline(50,56,17,ice);
        s.over(souvenir(6),54,88);
        for(int j=0;j<10;j++){
            int x=17+d(54)+qRound(4*std::sin(j+ms*.002)),y=48+d(48)+qRound(5*std::sin(3*j+ms*.002));
            double v=.5+.5*std::sin(ms*.004+j*15);
            s.glow(x,y,9,9,0xc3ff6a,.48*v);
            if(v>.5)s.pt(x,y,0xffffab);
        }
        break;
case 7:
        for(int j=0;j<3;j++){
            int x=j<2?20+j*28:32,y=j<2?86:63;
            parcelBox(s,x,y,27,23,0x2d8175);
            s.box(x+8,y+7,12,13,bottle);s.box(x+9,y+7,10,12,0xf6c668);
            s.box(x+12,y+9,4,8,tile);s.box(x+10,y+11,8,4,tile);
        }
        signal(s,68,86,ms,true);
        break;
    case 8:{
        int offset=qRound(1.4*std::sin(ms*.003));
        for(int x:{32,55}){
            s.box(x-1,42,4,19,line);s.vline(x,43,18,steel);
            s.stroke(x,60,43+offset,68,line,2);
        }
        s.cut(32+offset,57,24,10,2,line);s.box(34+offset,59,20,6,honey);
        for(int k=0;k<3;k++)s.stroke(36+offset+k*6,59,34+offset+k*6,63,line,2);
        s.path({{43+offset,66},{43+offset,69},{48+offset,73},{48+offset,76},{46+offset,79},{41+offset,79},{38+offset,77},{38+offset,73}},line,4);
        s.path({{44+offset,66},{44+offset,69},{49+offset,73},{49+offset,76},{46+offset,80},{42+offset,80},{39+offset,77},{39+offset,74}},0x96afbc,2);
        parcelBox(s,20,85,53,24,0x9f5741);
        for(int x:{31,58}){s.box(x-1,85,6,24,line);s.box(x,85,3,22,steel);s.vline(x,85,20,ice);}
        package(s,39,94,15,10,true);break;
    }
    case 9:
        platformTable(s,18,57,91);
        s.box(21,97,52,3,0xa63532);s.hline(21,98,52,trim);
        kettle(s,38,91,ms);s.over(souvenir(9),51,70);
        for(int i=0;i<35;i++){
            int x=d(13,74),y=108+d(3);
            s.oval(x,y,3,2,0x94b0cb);s.hline(x-1,y-2,4,0xe3f1ef);
        }
        break;
    case 10:
        s.oval(46,108,34,3,0x311b2f);
        s.cut(16,63,62,46,2,line);s.box(18,65,58,41,bottle);
        for(int i=0;i<7;i++){
            int x=i<3?19+i*19:19+(i-3)%2*19,y=i<3?66:79+(i-3)/2*13;
            s.box(x,y,18,12,line);s.box(x+1,y+1,16,10,0x326a61);s.hline(x+1,y+1,16,mint);
            s.box(x+3,y+4,12,3,line);s.hline(x+5,y+4,9,trim);s.box(x+7,y+8,4,2,honey);
        }
        s.box(57,79,18,25,line);s.box(58,80,16,23,0xb14331);s.box(60,82,12,3,line);
        package(s,59,89,14,10,true);s.over(souvenir(10),31,44);
        break;
    case 11:{
        s.oval(46,108,34,3,0x321931);
        s.cut(20,66,52,42,2,line);s.box(22,68,48,38,plank);s.hline(22,68,48,trim);
        constexpr Color spines[]{0xa14637,0x16786d,0x815080,0xa97c46,0x2d4f79};
        for(int y:{85,103}){
            s.box(24,y-15,44,16,line);
            for(int x=25;x<62;){
                int w=d(3,6),h=d(9,14);
                s.box(x,y-h,w,h,spines[d(5)]);s.hline(x,y-h+2,w,trim);s.hline(x,y-3,w,honey);
                s.vline(x,y-h+3,h-6,plankHi);x+=w+1;
            }
            s.hline(23,y+1,46,plankHi);
        }
        for(int k=0;k<3;k++){
            int x=24+d(4);s.box(x,61-k*5,24,5,line);s.box(x+2,62-k*5,21,3,spines[k]);
            s.hline(x+4,63-k*5,18,paper);
        }
        signal(s,60,66,ms);break;
    }
    }
}
} // namespace post::px
namespace post::px {
void pedalMail(Sheet&,int,int,double,qint64,int);
QImage dawnRide(Horizon& vista,qint64 ms,int uniform){
    vista.load(11);
    Sheet sky(312,106),frame(312,176);
    vista.paint(sky,0,0,312,106,ms/2);
    frame.over(sky.image,0,0,true);
    double distance=ms*.046;
    int drift=qRound(4*std::sin(ms*.00083));
    int fence=mod(int(distance*.72),37);
    // Morning light across the old coastal road.
    frame.box(0,104,312,72,0x935854);
    for(int i=0;i<6;i++){
        constexpr Color bands[]{0x365562,0x518573,0x95b065,0xbeab59,0x735452,0xd7915d};
        frame.box(0,104+i*3,312,3,bands[i]);
    }
    for(int x=fence-37;x<335;x+=37){
        frame.box(x,97,5,21,line);frame.box(x+1,97,3,19,plank);frame.hline(x+1,97,3,trim);
        frame.vline(x+4,98,17,plankShade);
    }
    for(int y:{101,110}){
        frame.box(0,y,312,4,0x513040);frame.hline(0,y,312,trim);frame.hline(0,y+1,312,0xab5845);
    }
    Dice plants(49351);
    for(int i=0;i<180;i++){
        int x=mod(plants(312)+int(distance*.87),312),y=plants(114,122);
        frame.oval(x,y,plants(1,6),plants(1,3),plants.one(3)?0x9caa56:plants.one(2)?0x608457:0x416356);
        if(plants.one(3))frame.hline(x,y-3,2,plants.one(2)?gold:0xffad5d);
    }
    for(int i=0;i<7;i++){
        constexpr Color row[]{0xfdb772,0xe89962,0xd98662,0xd68459,0xd58258,0xa65846,0x7e4747};
        frame.box(0,123+i*5,312,5,row[i]);
    }
    for(int k=0;k<200;k++){
        int x=mod(plants(312)+int(distance),312),y=plants(124,155);
        frame.hline(x,y,plants(1,6),plants.one(3)?plankHi:plants.one(2)?0xb36847:trim);
    }
    int boxX=mod(int(distance*.8)+108,534)-37;
    frame.box(boxX-3,88,7,33,line);frame.box(boxX-1,93,3,27,plank);
    frame.cut(boxX-12,78,26,27,3,line);frame.cut(boxX-10,80,22,23,2,redbox);
    frame.hline(boxX-9,81,20,trim);frame.box(boxX-6,86,14,4,line);
    package(frame,boxX-5,93,12,8,true);
    frame.glow(204,50,93,91,0xffbb6b,.22);
    pedalMail(frame,245+drift,143,-(distance-drift)/12.,ms,uniform);
    frame.box(0,156,312,20,0x283747);
    for(int i=0;i<155;i++){
        int x=mod(plants(312)+int(distance*1.31),312);
        int y=plants(149,169);
        frame.oval(x,y+6,plants(3,10),plants(3,7),plants.one(2)?0x275555:0x436354);
        frame.stroke(x-2,y+7,x,y,0x94a653);frame.hline(x-2,y+3,2,0xc5b953);
        if(plants.one(2)){
            frame.circle(x,y,1,plants.one(3)?0xffca4b:plants.one(2)?0xfe8845:paper);
            frame.pt(x,y,honey);
        }
    }
    for(int j=0;j<6;j++){
        int u=mod(int(ms/96)+j*48,362)-25;
        int v=12+mod(j*37,48),w=ms/198%2?1:-1;
        frame.path({{u-3,v-w},{u,v},{u+3,v-w}},0x83595d);
    }
    return frame.image;
}
} // namespace post::px
