#include "pixel.h"

namespace post::px {
QImage titleLake();
QImage titleBridge();
namespace {
QImage train(){
    Sheet s(400,42);
    constexpr Color outline=0x111329,wall=0x802637,light=0xffb553,trim=0xdf7746;
    auto wheel=[&](int x,int r){
        int y=41-r;s.circle(x,y,r,outline);s.circle(x,y,r-1,0x76445a);s.circle(x,y,r-2,outline);
        if(r>=4)s.circle(x,y,1,trim);
    };
    for(int a=0;a<5;a++){
        int x=255-a*69;
        s.box(x,32,76,3,outline);s.cut(x,16,66,20,2,outline);
        s.box(x+2,18,62,16,wall);s.box(x+3,18,60,9,0x48243b);
        s.hline(x+1,19,63,trim);s.hline(x+1,28,63,honey);s.hline(x+1,31,63,0xbb3e36);
        s.cut(x,13,66,6,3,outline);s.hline(x+2,15,62,0x4c425b);s.hline(x+4,13,58,0x997389);
        s.cut(x+10,11,46,4,2,0x322641);s.hline(x+12,11,42,0x72546b);
        for(int u=x+4;u<x+60;u+=7){
            s.box(u,20,5,7,outline);s.box(u,21,5,5,0xff9346);
            s.box(u+1,21,3,5,0xffdf86);s.hline(u,21,5,0xffb14f);
            s.vline(u+3,22,3,0xffefb6);s.hline(u,24,5,0xffc963);
            if((a+u)%4==2){s.box(u+1,24,2,2,0x703144);s.pt(u+2,23,0x703144);}
        }
        for(int dx:{8,17,48,57})wheel(x+dx,4);
        s.hline(x+3,34,61,0xbd5a37);
        s.box(x+29,29,7,3,wall);s.hline(x+30,30,5,honey);
    }
    int x=323;
    // The No. 12 locomotive. Brass bands, green boiler and red buffer beam.
    s.box(x,31,72,6,outline);s.box(x+1,30,70,3,0xc74232);s.hline(x+1,29,70,light);
    s.cut(x+1,10,24,22,2,outline);s.box(x+3,12,19,17,0x16616a);s.box(x+5,14,14,10,outline);
    s.box(x+6,15,12,8,0xe77230);s.box(x+7,15,10,7,light);
    s.box(x+8,16,8,5,0xffdf94);s.vline(x+12,14,9,outline);
    s.box(x+14,19,3,4,0x412038);s.hline(x+13,18,4,0x412038);
    s.cut(x-2,7,29,6,2,outline);s.hline(x,7,25,0xb2878b);s.hline(x-1,9,27,0x444261);
    s.hline(x+3,25,19,honey);s.hline(x+7,27,11,0xed9d43);
    for(int a:{29,41}){
        s.cut(x+a,10,9,13,3,outline);s.cut(x+a+1,11,7,9,2,0x99644e);
        s.hline(x+a+2,12,5,0xfebd68);s.box(x+a+1,14,7,4,0x32273b);
    }
    s.box(x+54,8,7,14,outline);s.vline(x+59,10,8,0xd47542);
    s.cut(x+52,5,11,6,1,outline);s.hline(x+52,6,11,honey);s.hline(x+53,9,9,trim);
    s.cut(x+22,15,43,15,4,outline);s.box(x+24,17,38,11,0x12384c);
    s.box(x+24,18,37,4,0x286276);s.hline(x+24,18,37,0x76bcab);s.hline(x+24,26,40,0x86443a);
    for(int a:{25,36,47,59}){
        s.box(x+a,16,2,13,0x9c512e);s.vline(x+a,16,9,0xf4a34e);s.box(x+a,17,2,2,gold);
    }
    s.box(x+62,16,4,13,outline);s.box(x+63,17,2,10,0x6f4554);
    s.cut(x+62,11,7,7,2,outline);s.box(x+65,12,3,5,honey);s.vline(x+67,12,5,paper);
    s.poly({{x+66,33},{x+70,33},{x+76,41},{x+65,39}},outline);
    s.stroke(x+68,34,x+73,39,0xbe4932,2);s.hline(x+67,40,9,0xff8151);
    for(int dx:{9,23,37,51})wheel(x+dx,7);
    wheel(x+63,4);s.hline(x+8,34,43,0xe69864);s.hline(x+9,35,43,0x843541);
    return s.image;
}
void greenery(Sheet& s,int x,int y,int h,Dice& d,bool warm){
    Color low=warm?0x814035:0x103b45,high=warm?0xe99445:0x27877b;
    for(int k=0;k<8;k++){
        int xx=x+d(-h/2,h/2),yy=y-d(h/3,h);
        Color c=d.one(4)?high:low;
        s.stroke(x,y,xx,yy,c);s.stroke(x,y,xx+1,yy+2,c);
        if(k==0||d.one(7)){
            Color a=d.one(2)?0xe55946:0xfdb858;
            s.hline(xx-1,yy,3,a);s.vline(xx,yy-1,3,a);s.pt(xx,yy,0xffdf88);
        }
    }
}
QImage bank(){
    Sheet s(480,270);Dice r(58234);
    for(int k=0;k<14;k++){
        int x=r(0,142);spruce(s,x,260,r(149,199),0x101931,0x172949,r);
    }
    for(int i=0;i<7;i++){
        int x=r(135,191);spruce(s,x,268,r(71,155),0x101932,0x1f3451,r);
    }
    // Silhouette behind the menu. No rectangular menu panel.
    s.poly({{0,72},{62,101},{112,124},{138,137},{173,168},{215,264},{304,269},{0,269}},0x101831);
    for(int x=4;x<209;x+=7)spruce(s,x,270,std::max(32,222-int(x*.78)+r(-17,36)),0x101831,0x172644,r);
    for(int x=0;x<194;x+=11)spruce(s,x,266,std::max(26,158-int(x*.59)+r(-22,36)),0x0d152f,0x12203a,r);
    for(int x=-7;x<47;x+=9)spruce(s,x,252,r(197,294),0x0b1127,0x1a2946,r);
    for(int x=46;x<209;x+=12)spruce(s,x,287,r(57,95),0x0b1329,0x142645,r);
    for(int x=173;x<304;x+=5)spruce(s,x,293,42+int(33*std::abs(std::cos(x*.034)))+r(-12,15),0x0e1932,0x28345a,r);
    for(int x=292;x<395;x+=4)spruce(s,x,264,r(38,68),0x13243c,0x274a54,r);
    for(int x=408;x<487;x+=9)spruce(s,x,245,r(115,244),0x10223b,0x274459,r,-1);
    for(int x=452;x<526;x+=18)spruce(s,x,231,r(155,275),0x0d152b,0x1b333e,r,-1);
    // Sagging telegraph wires.
    for(int k=0;k<2;k++)for(int x=330;x<487;x++){
        double f=(x-330)/155.;
        int y=int(116+k*2-69*f+(28-k*7)*std::sin(f*3.14159));
        if(x>=409)s.pt(x,y,0x18203b);
    }
    s.box(409,100,4,103,0x16172a);s.box(401,104,19,2,0x17182d);
    for(int x:{402,417})s.box(x,101,2,5,0x121328);
    s.vline(409,105,96,0x523147);
    // A wooden barrier at the end of the platform.
    for(int x=321;x<500;x+=49){
        s.cut(x,203,8,49,2,0x16132b);s.box(x+1,205,4,35,0x6c373f);
        s.hline(x+2,204,5,0xc36d49);s.vline(x+1,205,43,0x994b40);
        s.pt(x+3,208,0xe08d52);
    }
    for(int y:{211,226}){
        s.box(317,y,165,7,0x151327);s.hline(319,y,156,0xb56645);
        s.box(319,y+1,160,3,0x583041);s.hline(322,y+1,16,0xe19159);
        for(int i=323;i<480;i+=49)s.box(i,y+2,2,2,0x18162c);
    }
    s.poly({{275,269},{298,253},{319,246},{346,239},{369,239},{421,237},{480,228},{480,270}},0x161633);
    for(int i=0;i<190;i++){
        int x=r(287,486),y=std::min(269,239+std::max(0,(345-x)/3)+r(-1,21));
        s.hline(x,y,r(2,16),y<253?(r.one(2)?0x753d43:0x462740):0x2a1f39);
    }
    for(int x=0;x<480;x+=3){
        int y=264+std::max(0,18-std::abs(257-x)/2)+r(-1,5);
        s.oval(x,y,r(5,12),r(3,9),0x0b1027);
        if(r.one(2)&&x<180)greenery(s,x,y,r(4,14),r,false);
    }
    for(int x=0;x<148;x+=3)greenery(s,x,273,r(6,21),r,false);
    for(int x=293;x<355;x+=3)greenery(s,x,240+(355-x)/3+r(1,8),r(4,14),r,x>333);
    for(int x=417;x<485;x+=3)greenery(s,x,236+r(1,9),r(8,20),r,x<445);
    return s.image;
}
}
void beam(Sheet& s,int x,int y,int h,bool lit){
    // Cast-iron platform light and the brass cap.
    s.box(x-4,y+2,9,h-1,0x111326);s.box(x-2,y+3,4,h-2,0x41263a);
    s.vline(x-3,y+6,h-4,0x9c543c);s.vline(x,y+7,h-9,0x663344);
    s.cut(x-8,y+h-24,17,24,3,0x131328);
    s.cut(x-6,y+h-23,12,22,2,0x452438);
    for(int i:{21,27,47,h-22,h-5}){
        s.cut(x-6,y+i,13,4,1,0x131327);s.hline(x-5,y+i,10,0xaf5a3a);s.hline(x-4,y+i+2,4,0x693344);
    }
    s.cut(x-5,y-30,11,8,3,0x15132a);s.box(x-1,y-35,3,9,0x15142b);s.pt(x-1,y-34,0xf2a360);
    s.poly({{x-17,y-16},{x-5,y-26},{x+4,y-26},{x+17,y-16}},0x18162a);
    s.path({{x-15,y-16},{x-5,y-25},{x+3,y-25}},0x98503e);
    s.poly({{x-10,y-17},{x-4,y-24},{x-2,y-24},{x-4,y-17}},0x563349);
    s.cut(x-17,y-18,35,5,1,0x161327);s.hline(x-15,y-17,31,0x975139);
    s.poly({{x-14,y-13},{x+14,y-13},{x+10,y+13},{x-10,y+13}},0x181429);
    if(lit){
        s.glow(x,y,62,60,0xff6a1f,.28);
        s.glow(x,y,34,34,0xff9128,.5);
        s.poly({{x-12,y-13},{x+12,y-13},{x+8,y+10},{x-8,y+10}},0xffa640);
        s.poly({{x-8,y-12},{x+9,y-12},{x+5,y+9},{x-6,y+9}},0xffdd6b);
        s.oval(x,y,6,9,0xffef98);s.oval(x,y+1,4,7,0xfffdd1);
        s.stroke(x-7,y-13,x-5,y+11,0x9c4824);s.stroke(x+7,y-13,x+5,y+11,0xb35328);
        s.hline(x-10,y-11,21,0xffed8b);
    }
    s.cut(x-13,y+10,27,5,2,0x211429);s.hline(x-11,y+10,23,0xff9844);
    s.hline(x-10,y+13,21,0x743138);
    s.poly({{x-10,y+14},{x+10,y+14},{x+5,y+20},{x-5,y+20}},0x26192d);s.stroke(x-8,y+15,x-4,y+19,0x813c36);
}
QImage titleLogo(){
    // Drawn at 21 pixels per ideograph, including serifs. The copperplate
    // outline and bottom extrusion are separate from the 1-bit letterforms.
    Sheet mask(108,30);
    auto H=[&](int x,int y,int w){mask.box(x+3,y+2,w,2,1);};
    auto V=[&](int x,int y,int h){mask.box(x+3,y+2,2,h,1);};
    auto L=[&](int x,int y,int a,int b,int w=2){mask.stroke(x+3,y+2,a+3,b+2,1,w);};
    // 松
    V(4,0,21);H(0,5,10);L(4,7,0,14);L(5,8,8,12);
    L(13,1,10,9,2);L(17,1,20,9);V(13,1,3);V(17,1,3);
    L(15,9,10,18);L(10,18,18,17);L(17,14,20,19);H(11,18,5);
    // 果
    int a=26;
    H(a+2,0,17);H(a+2,4,17);H(a+2,8,17);
    V(a+2,0,9);V(a+17,0,9);V(a+9,1,20);V(a+10,2,19);
    H(a,12,21);L(a+8,13,a+1,19);L(a+11,13,a+19,19);H(a,19,3);H(a+18,19,3);
    // 邮
    a=52;V(a,5,16);V(a+9,5,15);V(a+4,0,19);
    H(a,5,11);H(a,11,11);H(a,17,11);
    V(a+13,1,20);H(a+13,1,8);L(a+19,2,a+16,8);
    L(a+16,8,a+19,12);V(a+19,12,4);L(a+19,15,a+17,17);H(a+16,17,3);
    // 局
    a=78;H(a+2,0,18);V(a+2,1,12);V(a+18,0,6);H(a+2,5,18);
    L(a+2,11,a,19);H(a+3,9,18);V(a+19,10,9);L(a+19,17,a+17,19);H(a+15,19,4);
    V(a+6,13,7);V(a+14,13,6);H(a+6,13,9);H(a+6,17,9);
    Sheet s(mask.w,mask.h);
    auto stampLayer=[&](int dy,int w,Color c,bool face=false){
        for(int y=0;y<mask.h;y++)for(int x=0;x<mask.w;x++)if(mask.rgb(x,y))
            s.box(x-w,y+dy-w,w*2+1,w*2+1,face?(y<15?0xfff6d3:y<20?0xffe8ac:0xffd989):c);
    };
    stampLayer(3,2,0x0b1028);stampLayer(0,2,0x0b1028);
    stampLayer(3,1,0x79404a);stampLayer(2,1,0xc36337);
    stampLayer(0,1,0x532638);stampLayer(1,0,0xe7893b);stampLayer(0,0,0,true);
    return s.image.copy(0,0,105,29);
}
TitleArt::TitleArt():lake(titleLake()),bridge(titleBridge()),bank(px::bank()),locomotive(train()),emblem(titleLogo()){}
QImage TitleArt::frame(qint64 ms,bool end,int uniform)const{
    Sheet s(lake);
    for(int k=0;k<24;k++){
        int x=mod(53*k+7,438)+15,y=mod(k*17+11,74)+2;
        if(std::abs(x-318)<25&&std::abs(y-49)<24)continue;
        double f=std::sin((ms+k*1904)*.0023);
        if(f>.65)star(s,x,y,0xffeac1,f>.98?2:1);
        else s.tint(x,y,0xb6d9ff,.34+.32*f);
    }
    int meteor=(ms+7800)%13600;
    if(meteor<900){
        int x=321-meteor/7,y=9+meteor/18;
        for(int j=0;j<21;j++)s.tint(x+j,y-j*7/18,0xffedc2,(1.-j/21.)*std::min(1.,(900-meteor)/240.));
        star(s,x,y,0xfff5bd);
    }
    for(int i=0;i<45;i++){
        int y=161+(i*47)%79,x=288+(i*33+y)%50;
        double t=std::sin(ms*.002+i*1.78);
        if(t>.1)for(int k=0;k<2+i%5;k++)s.tint(x+k,y,0xffe1a3,.72*t);
    }
    s.over(bridge,0,0);
    double t=(ms%45100)/45100.;
    int engine=290+int(t*890);
    if(engine>905)engine-=890;
    int rail=182;
    // Locomotive smoke, visible through gaps between the forest and lamp.
    Dice rnd(17);
    for(int k=49;k>=0;k--){
        double age=std::fmod(ms/145.+k,50.)/50.;
        int x=engine-18-int(age*141),y=rail-39-int(std::sqrt(age)*24+std::sin(12*age+ms*.0008)*3.3);
        int r=2+int(age*9)+rnd(3);
        int a=x+rnd(-4,4),b=y+rnd(-3,3);
        if(a>=s.w+r||a<-r)continue;
        for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)
            if(i*i+2*j*j<=r*r)s.tint(a+i,b+j,j<-r/3?0xe3b9c7:0xa89abb,.33*(1.-age));
    }
    for(int k=0;k<62;k++){
        int w=2+k/6;
        for(int j=-w;j<=w;j++)s.tint(engine-7+k,rail-28+j,0xffc872,.52*(1.-k/62.)*(1.-.36*std::abs(j)/w));
    }
    s.over(locomotive,engine-399,rail-42);
    s.glow(engine-10,rail-28,16,14,0xffa544,.52);
    s.box(engine-11,rail-29,3,3,0xffffc6);
    double theta=ms*.0048;
    int ex=engine-67+qRound(std::cos(theta)*3),ey=rail-8+qRound(std::sin(theta)*3);
    s.hline(ex,ey,43,0xf6bf7e);
    for(int x=ex;x<=ex+43;x+=14)s.box(x,ey-1,2,2,0xc45737);
    s.over(bank,0,0);
    beam(s,443,74,164);
    s.glow(443,74,42,48,0xffab31,.24+.03*std::sin(ms/92.));
    package(s,439,223,33,21);package(s,431,211,24,15);package(s,453,231,22,15);
    s.glow(418,229,65,22,0xd26432,.32);
    s.oval(392,246,57,6,0x24192b);
    bool blink=ms%4803>4640;
    auto hero=panda(end?Pose::Cheer:Pose::Hold,int(ms/221),blink,uniform);
    s.over(hero,332,120,false,2);
    for(int x=425;x<480;x+=3)greenery(s,x,258+rnd(0,11),rnd(6,17),rnd,x>437);
    for(int k=0;k<28;k++){
        int x=257+(k*97)%230+int(5*std::sin(ms*.0013+k*.992));
        int y=156+(k*67)%110+int(std::cos(ms*.0016+k*.328)*4);
        if((x>340&&x<450&&y<245)||x<265||x>478)continue;
        double amount=(1+std::cos(ms*.0022+k))*.5;
        if(amount>.35){s.glow(x,y,6,6,0xffab32,.39*amount);s.tint(x,y,0xffec80,amount);}
    }
    return s.image;
}
} // namespace post::px
