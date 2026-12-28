#include "pixel.h"

namespace post::px {
namespace {
constexpr Color outline=0x241729, fur=0xe75c2c, rust=0xb63524, cocoa=0x7f292b,
 shadow=0x522336, orange=0xff8736, sun=0xffaf4c, milk=0xffefc6, cream=0xffcd88,
 buff=0xdb9064, paw=0x412133, hat=0x175266, lapel=0x247782, 
 edge=0x62c6b0, band=0x132838, navy=0x153b51;
struct Dyes {Color hat,lapel,edge,navy,band,scarf,fold,fringe;};
const Dyes& dyes(int uniform){
    static constexpr Dyes colors[]={
        {hat,lapel,edge,navy,band,0xe54926,0xef5626,0xff9c37},
        {0x2f3b73,0x3968a6,0x85c5f4,0x1e224d,0x151838,0xf7a831,0xdb7633,0xffdb6b},
        {0x943345,0xc54c54,0xff9780,0x53263f,0x30193c,0x287969,0x3ead89,0x83ecc0},
        {0x264e43,0x40855a,0xa5d96a,0x18353b,0x14273a,0x8955c8,0xab6cdd,0xfac8e4},
        {0x664476,0x8c5cb2,0xf2a5d0,0x3c2957,0x281c42,0x3795bd,0x77d5e5,0xc8fff5},
        {0xc2844d,0xefa94a,0xffed9b,0x67394b,0x35203b,0xb43443,0xe34048,0xff9783},
        {0xe0baa1,0xffdea5,0xfff5d8,0x704458,0x39253c,0x1c748b,0x3696ac,0x81ead1},
        {0xb94671,0xdf6280,0xffbca3,0x732c59,0x461e4a,0x128283,0x31bba9,0xbaffe1}
    };
    return colors[std::clamp(uniform,0,7)];
}
QImage head(bool closed,bool happy,bool down,int bob,int uniform){
    auto [hat,lapel,edge,navy,band,scarf,fold,fringe]=dyes(uniform);
    Sheet s(40,35);
    // Tufted ears, the distant one almost hidden by the bill.
    s.poly({{4,18},{4,9},{6,5},{9,5},{16,12},{11,20}},outline);
    s.poly({{5,17},{5,9},{7,6},{9,6},{14,12},{10,18}},milk);
    s.poly({{7,15},{7,8},{9,8},{12,13}},cocoa);
    s.oval(18,21,15,12,outline); s.oval(18,20,14,12,rust);
    s.oval(16,21,13,11,fur);
    s.oval(14,21,11,10,orange);
    s.oval(15,18,12,6,fur);
    s.poly({{25,10},{27,7},{32,4},{35,4},{37,6},{37,14},{35,18},{31,20}},outline);
    s.poly({{26,11},{29,7},{33,5},{35,5},{36,7},{36,14},{33,18},{29,17}},cream);
    s.path({{26,11},{29,7},{32,6},{35,6},{35,9}},milk);
    s.poly({{28,12},{30,9},{34,7},{35,8},{34,15},{32,17}},shadow);
    s.poly({{31,12},{32,10},{34,9},{33,14},{32,15}},0xbd5750);
    s.poly({{24,16},{29,14},{33,16},{34,20},{38,24},{35,24},{37,27},{33,27},{34,29},{27,31},{22,31}},outline);
    s.poly({{24,17},{29,15},{32,16},{33,20},{36,23},{33,23},{35,26},{31,26},{32,28},{24,30}},rust);
    s.poly({{25,19},{28,16},{31,17},{29,17},{33,20},{30,20},{34,23},{29,25},{25,25}},fur);
    s.poly({{19,26},{27,19},{30,19},{32,21},{29,21},{34,25},{30,25},{32,27},{24,30},{16,32}},buff);
    s.poly({{20,25},{26,19},{29,19},{31,20},{28,20},{32,23},{29,23},{31,25},{25,27},{21,28}},milk);
    s.poly({{6,17},{3,18},{1,22},{3,22},{1,25},{5,25},{8,30},{12,30}},outline);
    s.poly({{6,18},{4,18},{3,21},{5,21},{3,24},{6,24},{8,29},{12,29}},cream);
    s.path({{5,19},{4,21},{6,21},{4,23},{7,23}},milk);
    // Chocolate cheek stripes. Highlights on the snout break the contour.
    s.poly({{5,20},{7,18},{10,20},{9,26},{7,27},{6,25}},cocoa);
    s.poly({{15,19},{18,17},{23,18},{24,22},{28,27},{26,29},{21,30},{17,26}},cocoa);
    s.poly({{15,21},{18,18},{22,19},{24,23},{26,26},{22,26},{19,24},{16,23}},shadow);
    s.path({{22,25},{23,26},{25,26}},0xfe7756);
    s.path({{6,24},{7,24}},0xfe7756);
    s.oval(13,28,7,4,buff);s.oval(13,27,7,4,milk);
    s.oval(11,25,5,2,milk);s.hline(11,22,3,cream);s.hline(10,23,4,milk);
    s.box(9,24,5,2,outline);s.hline(10,26,3,outline);s.pt(10,24,0x936272);
    if(down)s.path({{12,29},{13,28},{15,29}},cocoa);
    else if(happy){s.cut(11,27,6,4,1,shadow);s.hline(13,30,3,0xf77b5b);s.hline(12,27,4,milk);}
    else s.path({{11,28},{12,29},{14,29},{16,28}},cocoa);
    for(int x:{7,19}){
        int y=x==7?21:20;
        if(happy){s.path({{x-1,y+1},{x,y-1},{x+1,y-1},{x+2,y+1}},outline);s.hline(x,y,2,outline);}
        else if(closed){s.hline(x-1,y+1,4,outline);s.pt(x+2,y,outline);}
        else{
            s.cut(x-1,y-2,x==7?3:4,6,1,outline);s.pt(x,y-1,0xfff6cc);s.pt(x,y+2,0xa05745);
            if(x==19){s.pt(x+1,y-1,0xfde4bd);s.pt(x+1,y+1,0x552c32);}
        }
    }
    int by=down?1:0;
    s.path({{5,17-by},{7,16-by},{9,16-by}},milk,1);s.hline(6,17-by,3,cream);
    s.path({{17,16-by},{18,15-by},{21,15},{22,16}},cream,2);s.hline(18,15-by,4,milk);
    // Teal railway cap with an enamel pine-cone badge.
    s.poly({{3,10},{4,6},{8,3},{12,2},{22,2},{27,4},{31,7},{30,11},{27,14},{12,13}},outline);
    s.poly({{4,9},{5,6},{10,3},{22,3},{27,5},{30,7},{29,10},{26,12},{10,12}},hat);
    s.poly({{5,8},{7,5},{11,3},{21,3},{24,5},{26,8},{16,7},{8,9}},lapel);
    s.path({{5,7},{8,5},{12,4},{18,4}},edge);
    s.path({{21,4},{23,6},{24,8}},hat);s.hline(25,7,3,blend(lapel,edge,.28));
    s.poly({{5,10},{15,8},{23,9},{27,11},{26,14},{13,13},{3,13}},band);
    s.path({{5,11},{14,10},{20,10},{25,12}},honey);
    s.hline(4,11,5,gold);s.pt(25,11,cream);
    s.poly({{2,12},{12,11},{22,12},{16,14},{5,15},{0,14},{0,13}},outline);
    s.path({{1,13},{8,12},{18,12}},lapel);s.hline(2,13,10,edge);s.hline(5,14,8,hat);
    s.cut(8,5,8,7,2,band);s.cut(9,6,6,5,1,honey);
    s.hline(10,6,4,milk);s.hline(10,8,4,0xb5512d);s.box(11,9,2,1,0xb5512d);s.pt(12,10,cream);
    s.pt(26,12,orange);
    if(uniform>0){
        s.box(22,9,2,2,gold);s.pt(22,9,milk);
        if(uniform>2)s.box(25,10,2,2,gold);
        if(uniform>4){
            s.poly({{23,6},{25,2},{29,0},{31,0},{30,3},{26,7}},outline);
            if(uniform==7){
                s.circle(28,4,3,outline);s.circle(28,4,2,0xff92a2);
                s.pt(27,3,milk);s.hline(29,1,3,sprig);
            }else s.path({{24,6},{26,3},{29,1},{30,1},{28,4},{26,5}},uniform==5?milk:mint);
            s.hline(25,6,3,honey);
        }
    }
    (void)bob;
    return s.image;
}
QImage tail(int phase){
    Sheet t(34,31);
    t.poly({{0,24},{6,16},{14,12},{17,7},{17,4},{16,3},{21,3},{21,1},{26,3},{30,6},{32,11},{32,18},{29,24},{24,27},{17,29},{8,29},{2,27}},outline);
    t.poly({{1,24},{7,16},{15,12},{18,7},{18,4},{22,5},{22,3},{26,4},{30,8},{31,12},{31,18},{28,23},{23,26},{16,28},{7,28}},cocoa);
    t.poly({{3,24},{7,17},{16,12},{19,6},{19,5},{24,6},{23,4},{27,6},{30,11},{30,17},{27,22},{22,25},{14,26}},fur);
    t.poly({{9,16},{14,13},{18,16},{22,21},{23,26},{17,28},{16,23},{13,19}},cocoa);
    t.poly({{9,16},{14,13},{18,16},{21,21},{18,20},{17,22},{14,18}},rust);
    t.poly({{17,10},{18,6},{24,7},{29,10},{31,13},{31,18},{27,15},{23,13},{21,14}},rust);
    t.poly({{25,13},{30,15},{31,17},{30,19},{28,17}},cocoa);
    t.poly({{15,13},{16,11},{20,12},{24,15},{26,18},{24,17},{24,19},{20,16},{19,17}},orange);
    t.poly({{8,18},{11,18},{15,23},{15,26},{11,25}},orange);
    t.path({{14,13},{17,11},{20,12}},sun);
    t.poly({{18,5},{23,6},{22,3},{26,4},{29,7},{30,10},{25,7},{26,9},{22,7},{19,7}},orange);
    t.hline(19,5,3,sun);t.hline(22,3,3,cream);t.path({{25,4},{28,6}},sun);
    if(!phase)return t.image;
    // Per-frame contour redraw at the tail tip, anchored at the base.
    Sheet frame(34,35);
    for(int x=0;x<34;x++)for(int y=0;y<31;y++)if(t.rgb(x,y)){
        int lift=qRound(phase*std::min(1.,x/21.0));
        frame.pt(x,y+lift,t.rgb(x,y));
    }
    return frame.image;
}
}
QImage panda(Pose pose,int cell,bool closed,int uniform){
    auto [hat,lapel,edge,navy,band,scarf,fold,fringe]=dyes(uniform);
    Sheet s(70,65);cell=mod(cell,8);
    constexpr int up[]{0,1,2,1,0,1,2,1},walk[]{0,3,5,3,0,-3,-5,-3},idle[]{0,0,1,1,1,1,0,0},sway[]{0,0,1,2,3,3,2,1};
    bool walking=pose==Pose::Walk||pose==Pose::Carry,
         letter=pose==Pose::Carry||pose==Pose::Hold||pose==Pose::Take||pose==Pose::Post||pose==Pose::Read,
         jumping=pose==Pose::Cheer||pose==Pose::Jump,sad=pose==Pose::Sad;
    int bob=walking?up[cell]:jumping?up[cell]*2:idle[cell];
    int x=24-(pose==Pose::Take||pose==Pose::Post?3:0)-(walking?1:0),y=39-bob;
    int swing=walking?walk[cell]:0;
    s.over(tail(sway[(cell+4)%8]),32,31-bob/2);
    if(!walking) s.hline(46,57-bob,4,0x93272b);
    for(int i:{-1,1}){
        int a=24+i*5+swing*i+(walking?1:0);
        int b=walking&&swing*i>0?61-up[cell]-1:jumping?61-up[cell]*2:61;
        s.stroke(25+i*3,52-bob,a-1,b-5,outline,5);
        s.cut(a-5,b-5,11,7,2,outline);
        s.cut(a-4,b-4,9,5,1,paw);
        s.hline(a-4,b-1,9,0x6e3731);s.hline(a-3,b-3,4,0xb15837);s.hline(a-4,b,8,0x2d1927);
    }
    if(jumping){s.stroke(x-8,y+4,x-16,y-3,outline,6);s.circle(x-14,y-1,4,outline);s.circle(x-14,y-1,3,paw);}
    else {s.oval(x-9,y+8,5,7,outline);s.oval(x-9,y+8,4,6,paw);}
    s.poly({{x-8,y-4},{x+7,y-4},{x+12,y+6},{x+13,y+15},{x+9,y+18},{x-8,y+18},{x-11,y+15},{x-11,y+7}},outline);
    s.poly({{x-7,y-3},{x+6,y-3},{x+11,y+7},{x+11,y+15},{x+9,y+16},{x-8,y+16},{x-10,y+14},{x-10,y+7}},navy);
    s.poly({{x-7,y+1},{x+6,y},{x+5,y+14},{x,y+16},{x-8,y+15},{x-9,y+9}},hat);
    s.path({{x-7,y+4},{x-9,y+8},{x-9,y+13},{x-6,y+14},{x-3,y+14}},lapel);
    s.vline(x-5,y+5,11,navy);
    for(int dy:{6,11,14}){s.box(x-4,y+dy,2,2,0xad522d);s.hline(x-4,y+dy,2,gold);}
    // Leather strap and brass-cornered letter satchel.
    s.stroke(x-5,y,x+10,y+10,outline,4);s.stroke(x-4,y,x+10,y+9,0xb95c31,2);
    s.stroke(x-4,y,x+8,y+8,0xffb352);
    int bx=x+7+(walking?swing/3:0),by=y+7;
    s.cut(bx,by,14,12,2,outline);s.cut(bx+1,by+1,12,10,1,0x81312b);
    s.box(bx+2,by+1,10,9,0xb34b27);s.cut(bx+1,by,12,6,1,cocoa);
    s.cut(bx+1,by,11,5,1,0xde7033);s.hline(bx+2,by,9,sun);
    s.box(bx+5,by+4,3,3,0x682336);s.box(bx+5,by+4,2,2,honey);
    s.hline(bx+2,by+9,2,orange);s.pt(bx+10,by+9,orange);
    // Windblown scarf.
    int k=sway[cell];
    s.poly({{x+5,y-4},{x+16,y-4},{x+21,y-7+k},{x+27,y-7+k},{x+25,y-4+k},{x+28,y-2+k},{x+22,y-2+k},{x+15,y+1},{x+8,y+2}},outline);
    s.poly({{x+6,y-3},{x+16,y-3},{x+21,y-6+k},{x+25,y-6+k},{x+23,y-4+k},{x+25,y-3+k},{x+21,y-3+k},{x+16,y},{x+8,y}},scarf);
    s.path({{x+13,y-2},{x+17,y-3},{x+21,y-5+k},{x+24,y-5+k}},uniform?fringe:sun);
    s.cut(x-9,y-3,21,8,3,shadow);s.cut(x-8,y-3,19,7,2,fold);
    s.path({{x-7,y},{x-3,y+2},{x+6,y},{x+9,y-1}},fringe,2);s.hline(x-5,y+2,4,gold);
    s.over(head(closed||sad,pose==Pose::Cheer,sad,0,uniform),x-18+(sad?-1:0),y-33+(sad||pose==Pose::Read?2:0));
    if(letter){
        int reach=(pose==Pose::Take||pose==Pose::Post)?4:0;
        int x0=x-13-reach,y0=y+4-(pose==Pose::Read?4:0);
        s.cut(x0-1,y0-1,19,13,1,outline);
        s.box(x0,y0,17,11,cream);s.box(x0,y0,17,9,milk);
        s.path({{x0,y0+1},{x0+8,y0+6},{x0+16,y0+1}},buff);s.cut(x0+7,y0+5,4,3,1,rust);
        s.box(x0+13,y0+1,3,3,lapel);
        for(int i:{0,15}){s.circle(x0+i,y0+8,3,outline);s.circle(x0+i,y0+8,2,paw);s.hline(x0+i-1,y0+7,3,0x804041);}
        s.stroke(x+4,y+6,x0+16,y0+6,band,4);
    }else{
        int ax=x+6-swing,ay=y+12;
        if(jumping){ax=x+15;ay=y+1;}
        if(pose==Pose::Think){ax=x;ay=y+1;}
        s.stroke(x+4,y+4,ax-2,ay-2,outline,6);s.stroke(x+5,y+5,ax-1,ay-1,lapel,4);
        s.circle(ax,ay,4,outline);s.circle(ax,ay,3,paw);s.hline(ax-2,ay-1,3,0x733733);
        s.hline(x+5,y+5,4,edge);
    }
    return s.image;
}
QImage icon(int uniform){
    auto sprite=head(false,true,false,0,uniform);Sheet s(40,40);s.over(sprite,0,2);return s.image;
}
void package(Sheet& s,int x,int y,int w,int h,bool envelope){
    constexpr Color d=0x3d2030;
    s.box(x,y,w,h,d);s.box(x+1,y+1,w-2,h-2,envelope?0xffdda0:0xa44a2e);
    s.box(x+1,y+1,w-4,h-4,envelope?0xfff2c1:0xcd723a);
    s.hline(x+1,y+1,w-2,envelope?0xffffe5:0xf59b48);
    if(envelope){
        s.path({{x+1,y+2},{x+w/2,y+h/2},{x+w-2,y+2}},0xc78454);
        s.box(x+w/2-1,y+h/2,3,2,rust);s.box(x+w-5,y+1,3,2,lapel);
    }else{
        s.hline(x+1,y+3,w-2,0x7d312a);s.hline(x+1,y+h/2,w-2,0xf5c87d);
        s.vline(x+w/3,y+1,h-2,0x883528);s.box(x+w/3+1,y+1,2,h-2,0xffd68b);
        if(w>=14){s.box(x+w-8,y+2,5,4,0xffdf95);s.hline(x+w-7,y+3,3,0xb6784c);}
    }
}

void pedalMail(Sheet& s,int x,int ground,double angle,qint64 ms,int uniform){
    auto [cap,jacket,light,coat,band,scarf,fold,fringe]=dyes(uniform);
    // Keep both feet on the opposing cranks. Solve a two-link bend for each
    // knee, using the forward (left-hand) solution of the hip-ankle triangle.
    auto leg=[&](int side){
        int hipX=x+6,hipY=ground-33;
        int toeX=x+2+side*qRound(5*std::cos(angle*.5));
        int toeY=ground-14+side*qRound(5*std::sin(angle*.5));
        double dx=toeX+2-hipX,dy=toeY-2-hipY;
        double length=std::hypot(dx,dy),offset=std::sqrt(std::max(0.,13*13-length*length*.25));
        int kneeX=qRound(hipX+dx*.5-dy*offset/length),kneeY=qRound(hipY+dy*.5+dx*offset/length);
        s.path({{hipX-3,hipY-3},{kneeX-3,kneeY-3},{toeX, toeY-4}},outline,7);
        s.path({{hipX-2,hipY-2},{kneeX-2,kneeY-2},{toeX+1,toeY-3}},side<0?0x311829:0x643143,5);
        s.cut(toeX-6,toeY-4,13,7,2,outline);
        s.cut(toeX-5,toeY-3,11,4,1,paw);
        s.hline(toeX-4,toeY-2,4,0xb4603f);s.hline(toeX-4,toeY+1,10,0x854238);
    };
    leg(-1);
    bicycle(s,x,ground,angle,true);
    leg(1);
    int wave=qRound(1.5+1.5*std::sin(.006*ms)),y=ground-49-qRound(.62+.62*std::cos(angle));
    s.over(tail(wave),x+14,y-6);
    s.poly({{x-7,y-2},{x+9,y-3},{x+16,y+12},{x+14,y+18},{x,y+18},{x-10,y+5}},outline);
    s.poly({{x-6,y},{x+8,y-1},{x+14,y+11},{x+13,y+16},{x+2,y+16},{x-8,y+5}},coat);
    s.poly({{x-6,y},{x+8,y},{x+9,y+9},{x+1,y+13},{x-7,y+6}},cap);
    s.path({{x+7,y+6},{x+11,y+11},{x+11,y+14}},jacket,2);
    s.stroke(x-2,y+1,x+12,y+12,outline,4);s.stroke(x-1,y+2,x+12,y+12,0xbf6938,2);
    s.cut(x+9,y+7,16,12,2,outline);s.cut(x+10,y+8,14,10,1,0xb4462c);
    s.box(x+10,y+8,14,5,0xd86c31);s.hline(x+11,y+8,12,cream);
    s.box(x+16,y+12,3,4,outline);s.hline(x+16,y+13,3,honey);
    s.path({{x-1,y+3},{x-5,y+8},{x-11,ground-40}},band,7);
    s.path({{x,y+4},{x-5,y+9},{x-9,ground-39}},jacket,4);
    s.stroke(x+1,y+4,x-4,y+9,light);
    s.circle(x-9,ground-37,4,outline);s.circle(x-9,ground-37,3,paw);
    s.hline(x-11,ground-39,4,0x964832);
    s.hline(x-14,ground-36,10,outline);s.box(x-15,ground-39,4,3,honey);s.hline(x-14,ground-39,2,milk);
    s.poly({{x+2,y},{x+16,y-6},{x+24,y-5+wave},{x+30,y-9+wave},{x+28,y-5+wave},{x+31,y-3+wave},{x+23,y+wave},{x+16,y-1},{x+5,y+4}},outline);
    s.poly({{x+5,y},{x+15,y-5},{x+24,y-4+wave},{x+28,y-6+wave},{x+27,y-4+wave},{x+28,y-3+wave},{x+23,y-1+wave},{x+16,y-2},{x+6,y+2}},scarf);
    s.path({{x+11,y-3},{x+15,y-4},{x+23,y-3+wave}},fringe);
    s.cut(x-12,y-4,23,9,3,outline);s.cut(x-11,y-3,21,7,2,fold);
    s.path({{x-9,y+1},{x-4,y+2},{x+7,y-2}},fringe,2);
    s.over(head(ms%3571>3448,false,false,0,uniform),x-21,y-33);
}
} // namespace post::px
