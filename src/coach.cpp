#include "pixel.h"

namespace post::px {
namespace {
constexpr Color dk=0x211627,black=0x14152a,wood=0x633038,wood2=0x913e33,
      wood3=0xb85934,maple=0xf39a4a,nut=0x3b202f,brass=0xc96e38,shine=0xffdd78,
      navy=0x102336,greenwall=0x184254;
void plank(Sheet& s,int x,int y,int w,int h,Color a,Color b,Dice& d){
    s.box(x,y,w,h,a);s.hline(x,y,w,b);s.hline(x,y+h-1,w,dk);
    for(int j=0;j<w*h/100;j++){
        int xx=d(0,w-1);int yy=d(1,h-2);
        s.hline(x+xx,y+yy,std::min(w-xx,d(2,21)),blend(a,d.one(3)?b:dk,.17));
    }
}
void dotNail(Sheet& s,int x,int y){
    s.box(x,y,2,2,dk);s.hline(x,y,2,0xb1693d);s.pt(x,y,0xffba58);
}
void boxWood(Sheet& s,int x,int y,int w,int h,Dice& d){
    s.box(x,y,w,h,dk);plank(s,x+1,y+1,w-2,h-2,wood,wood3,d);
    s.vline(x+1,y+1,h-2,wood2);s.box(x+3,y+3,w-6,h-6,nut);
    s.box(x+4,y+4,w-8,h-8,wood2);s.hline(x+3,y+h-4,w-6,wood3);
    int c=x+w/2;
    s.cut(c-5,y+6,11,5,1,dk);s.cut(c-4,y+6,9,3,1,brass);
    s.hline(c-3,y+6,7,shine);s.hline(c-2,y+8,5,0x693037);
}
void vase(Sheet& s,int x,int y,int size,Dice& d){
    int b=size/3;
    s.oval(x,y,b+1,2,nut);
    s.poly({{x-b-1,y-b-3},{x+b+1,y-b-3},{x+b-1,y},{x-b+1,y}},dk);
    s.poly({{x-b,y-b-2},{x+b,y-b-2},{x+b-2,y-1},{x-b+2,y-1}},0xbe5132);
    s.hline(x-b,y-b-2,2*b+1,0xff9750);s.hline(x-b+2,y-3,b*2-3,0x963635);
    s.vline(x-b+2,y-b-1,b-2,0xf97c3c);
    for(int k=0;k<19;k++){
        int a=x+d(-size/2,size/2),v=y-d(b+3,size);
        int sign=a<x?-1:1;Color c=d.one(2)?0x286348:0x185243;
        s.stroke(x,y-b-4,a,v,c);
        s.poly({{a,v+2},{a+sign*5,v-5},{a-sign*2,v-2}},c);
        s.stroke(a,v,a+sign*4,v-5,d.one(3)?0x99c858:0x49965a);
    }
}
void dropLamp(Sheet& s,int x,int y){
    s.box(x-2,0,5,y-6,dk);s.vline(x-1,0,y-6,0xce7137);
    for(int i=1;i<y-5;i+=5)s.box(x-2,i,5,2,wood);
    s.cut(x-7,y-10,15,10,3,dk);s.cut(x-6,y-9,13,9,3,0x85432d);
    s.cut(x-5,y-9,10,7,3,0xcd7231);s.hline(x-2,y-9,5,shine);
    s.vline(x-3,y-8,4,0xffbc4d);s.box(x+2,y-7,3,6,0x97482c);
    s.poly({{x-17,y+6},{x-6,y-3},{x+6,y-3},{x+17,y+6}},dk);
    s.poly({{x-15,y+5},{x-5,y-2},{x+5,y-2},{x+15,y+5}},0xaa5027);
    s.poly({{x-15,y+5},{x-5,y-2},{x,y-2},{x+4,y+5}},0xf69133);
    s.path({{x-11,y+4},{x-5,y},{x-3,y}},0xffdb6f,2);
    s.hline(x-6,y-3,13,0xf89841);
    s.cut(x-18,y+5,37,5,2,dk);s.hline(x-16,y+6,33,honey);
    s.oval(x,y+9,14,2,0xe56a27);s.oval(x,y+9,12,1,shine);
    s.oval(x,y+11,5,5,0xffbd4e);s.oval(x,y+10,4,4,0xfff9b5);
}
void drape(Sheet& s,int x,int dir,int h,Dice& d){
    for(int y=15;y<=h;y++){
        int k=std::abs(68-y);
        int w=5+k*k/144;
        if(y>69)w=7+(y-69)/5;
        for(int j=0;j<w;j++){
            int n=j*15/w;
            Color c=n<=2?0x601f34:n<5?0xb53533:n<7?0x7d2131:n<10?0xd84931:n<=12?0x782535:0xa42d2e;
            if(j==w-1)c=0x411a2a;
            if(j==w-2)c=0xec7239;
            s.pt(x+j*dir,y,c);
        }
        if(y==69||y==70||y==72)for(int j=0;j<=w;j++)s.pt(x+j*dir,y,y==69?shine:brass);
    }
    for(int j=0;j<12;j++)s.vline(x+dir*j,h,d(1,4),j%3?0xed923e:0xffce6a);
    s.stroke(x+dir*4,71,x+dir*9,80,brass);
    s.box(x+dir*9-1,79,3,6,brass);s.hline(x+dir*9-1,80,3,shine);
}
void clockFace(Sheet& s,int x,int y){
    s.circle(x,y+2,17,dk);s.circle(x,y,17,nut);s.circle(x,y,16,brass);s.circle(x,y,15,0xfcad50);
    s.circle(x,y,14,wood);s.circle(x,y,13,nut);s.circle(x,y,12,0xe69a58);s.circle(x,y,11,0xffda8f);
    for(int j=0;j<12;j++){
        double a=j*.5235988;
        int u=qRound(x+std::sin(a)*10),v=qRound(y-std::cos(a)*10);
        s.pt(u,v,nut);
        if(j%3==0)s.pt(qRound(x+std::sin(a)*9),qRound(y-std::cos(a)*9),nut);
    }
    s.pt(x-8,y-13,shine);s.pt(x-9,y-12,shine);
}
void cubbies(Sheet& s,int x,int y,int columns,int rows,Dice& d){
    s.box(x-2,y-2,columns*14+4,rows*10+4,dk);
    for(int row=0;row<rows;++row)for(int col=0;col<columns;col++){
        int a=x+col*14,b=y+row*10;
        s.box(a,b,14,10,wood);s.box(a+1,b+1,12,8,dk);s.hline(a,b,14,wood3);
        if(!d.one(4)){
            int n=d(1,4);
            for(int k=0;k<n;k++){
                int xx=a+d(1,3);
                s.hline(xx,b+8-k*2,10,0xa45733);s.hline(xx,b+7-k*2,10,d.one(3)?0xe99a52:0xffd78d);
            }
        }
    }
}
QImage room(){
    Sheet s(312,208);Dice d(50729);
    s.box(0,0,312,208,dk);
    for(int x=0;x<312;x+=9){
        s.box(x,0,8,134,d.one(2)?greenwall:0x1a4555);
        s.vline(x,0,134,0x2a5962);s.vline(x+7,0,134,0x143247);
    }
    for(int i=0;i<3;++i){
        int a=i==0?47:i==1?113:198,w=i==1?86:67;
        s.cut(a-5,15,w+10,92,7,wood2);s.cut(a-4,16,w+8,91,7,maple);
        s.cut(a-3,17,w+6,89,7,wood);s.cut(a-2,18,w+4,87,6,nut);
        s.cut(a,19,w,84,5,0xd6793a);s.cut(a+1,20,w-2,82,5,0x32182a);
        s.cut(a+2,21,w-4,80,5,0x12203b);s.cut(a+3,22,w-6,78,4,0x332039);
        // Open window area uses alpha, so moving scenery is always behind the glass.
        for(int y=23;y<=98;++y){
            int b=std::max(0,std::max(27-y,y-94));
            int k=b<2?0:b-1;
            for(int x=a+4+k;x<a+w-4-k;x++)s.image.setPixel(x,y,0);
        }
    }
    // Beaded roof beams and luggage shelf.
    plank(s,0,0,312,8,wood,wood3,d);plank(s,0,8,312,6,wood2,wood3,d);
    s.hline(0,14,312,dk);s.box(0,15,312,3,nut);s.hline(0,15,312,0xe8883b);
    s.hline(4,7,304,brass);
    for(int x=11;x<312;x+=31)dotNail(s,x,10);
    for(int x:{2,39,268,302}){
        s.box(x,0,8,134,dk);s.box(x+1,0,6,132,wood);s.vline(x+2,0,114,wood3);
        s.vline(x+5,14,96,wood2);
        for(int y:{11,18,81,99}){s.box(x-1,y,10,4,nut);s.hline(x-1,y,10,brass);dotNail(s,x+3,y+1);}
    }
    for(int a:{113,198}){s.box(a-3,14,6,92,dk);s.box(a-2,19,4,86,wood2);s.vline(a-2,19,84,0xbb643a);s.vline(a+1,19,84,wood);}
    drape(s,47,1,96,d);drape(s,264,-1,96,d);
    // Brass conduit, fixed timetables and clock.
    clockFace(s,23,39);
    cubbies(s,10,61,2,4,d);cubbies(s,274,21,2,6,d);
    s.cut(276,83,23,17,1,dk);s.box(277,84,21,15,0xd69656);s.box(278,84,18,13,0xffcb83);
    for(int i=0;i<5;i++)s.hline(280,86+i*2,d(5,14),i==0?0xac4a36:0xbb8058);
    s.box(287,83,2,2,0xe33b32);
    // Low cabinets under the windows.
    for(int x=0;x<320;x+=26)boxWood(s,x,109,26,20,d);
    plank(s,0,102,312,8,wood2,maple,d);s.hline(0,103,312,0xffb75b);
    s.hline(0,107,312,0x6e2c2e);
    plank(s,0,129,312,6,wood,wood2,d);
    s.hline(0,134,312,0xdc6838);
    package(s,9,88,25,14);package(s,21,80,15,10,true);vase(s,60,102,25,d);
    package(s,237,89,23,13);package(s,252,92,16,10);package(s,242,82,16,9,true);
    for(int t=0;t<4;t++){
        int x=84+d(-2,2),y=99-t*3;
        s.box(x,y,19,3,dk);s.hline(x+1,y,17,0xe89c58);s.hline(x+2,y+1,16,0xffdf9c);
    }
    s.oval(217,101,10,1,nut);s.cut(218,94,8,6,2,dk);s.cut(219,95,6,4,1,0xb25c37);s.box(219,96,4,2,dk);
    s.cut(211,92,11,10,2,dk);s.cut(212,92,9,9,1,0xf6b463);
    s.box(213,93,7,6,0xffdf8b);s.hline(213,92,7,0x8f3227);s.hline(213,97,7,0xd96339);
    for(int i=0;i<4;i++){int x=187+3*i,y=101-d(8,13);
        s.box(x,y,4,102-y,dk);s.box(x+1,y,2,101-y,i%2?0x2f7974:0xbc3430);s.hline(x+1,y+2,2,honey);}
    dropLamp(s,69,21);dropLamp(s,242,21);
    // Raised boards in one-point perspective.
    int y=135;
    for(int j=0;y<208;++j){
        int h=8+j*2;
        plank(s,0,y,312,h,j%2?0x843b34:0x743339,j%2?0xbb5835:0xa74e36,d);
        for(int k=-4;k<5;k++){
            int x=156+int((k+.5*j)*(65+j*11));
            s.stroke(x,y,x+2*k,y+h-1,0x482033);
            if(d.one(2))s.pt(x+2,y+3,0x3f1b2d);
        }
        y+=h;
    }
    for(int x=0;x<312;x+=2){
        int a=std::abs(x-156),k=std::max(0,(a-62)/5);
        for(int j=135;j<208;++j)if(k>0)s.tint(x,j,0x21182c,k*.018);
        for(int j=135;j<208;++j)if(k>0)s.tint(x+1,j,0x21182c,k*.018);
    }
    // Woven border and central pine motif.
    for(int j=0;j<47;j++){
        int side=81-j/2;
        Color c=(j<2||j>43)?0x351e2d:j==2||j==42?0xc07741:j<6||j>38?0x803933:j==6||j==38?0xf6ab5c:0x1a4e52;
        s.hline(side,151+j,312-2*side,c);
        if(j>=2&&j<=43)for(int x:{side,310-side}){
            s.vline(x,151+j,1,0xca854b);s.hline(x+(x<156?1:-4),151+j,4,0x773431);
            s.pt(x+(x<156?5:-5),151+j,0xe09046);
        }
        if(j>6&&j<38)for(int x=side+9;x<300-side;x++)if((x+j)%7==0)s.pt(x,151+j,0x215759);
    }
    for(int x=71;x<=243;x+=7){
        s.path({{x,193},{x+3,190},{x+6,193}},0xe9a558);s.pt(x+3,192,shine);
        if(x>=83&&x<230)s.path({{x,153},{x+3,156},{x+6,153}},0xb56d3a);
    }
    for(int x=67;x<246;x+=4)s.vline(x,197,d(1,3),0xce7944);
    for(int x:{124,156,188})for(int k=0;k<3;k++)s.path({{x-k-2,171+k*3},{x,168+k*2},{x+k+2,171+k*3}},0x29665d);
    return s.image;
}
QImage cabinet(bool out){
    Sheet s(56,84);
    Color deep=out?0x702437:0x0c3640,med=out?0xb63632:0x146058,top=out?0xe04c2e:0x22877a,
          light=out?0xff8746:0x4bc293,hi=out?0xffba64:0x9ae3b7;
    s.oval(28,80,27,3,0x311e2b);
    for(int x:{9,40}){
        s.box(x,71,8,11,dk);s.box(x+1,74,6,6,brass);s.hline(x+1,79,6,shine);s.vline(x+4,75,3,0x96452b);
    }
    s.cut(4,11,48,66,6,dk);s.cut(6,12,44,63,5,deep);s.cut(7,15,40,57,4,med);
    // Enamel top, specular highlight and brass finial.
    s.oval(28,14,23,10,dk);s.oval(28,14,21,8,med);s.oval(25,14,17,8,top);
    s.path({{10,12},{14,9},{20,7},{28,7}},light);s.hline(15,10,7,hi);
    s.cut(21,4,14,4,1,dk);s.hline(23,6,10,honey);s.cut(25,0,6,6,2,nut);
    s.cut(26,1,4,4,1,brass);s.hline(27,1,2,shine);s.pt(26,2,shine);
    s.cut(2,13,52,6,2,dk);s.hline(4,14,48,shine);s.box(5,15,46,2,brass);s.hline(6,15,22,honey);
    s.hline(7,18,42,deep);
    s.vline(7,20,50,top);s.vline(8,20,49,light);s.vline(10,20,49,deep);
    s.vline(45,20,50,deep);s.vline(47,20,50,top);
    s.cut(11,20,34,13,2,deep);s.cut(12,21,32,11,2,0xab5c31);
    s.cut(13,21,30,10,2,0xffdb81);s.hline(15,21,26,0xfff2aa);s.hline(15,30,26,0xf5a349);
    s.pt(14,26,0x96502a);s.pt(41,26,0x96502a);
    s.cut(11,35,34,12,2,deep);s.cut(12,35,32,11,2,brass);s.box(14,37,28,7,nut);s.box(15,38,26,4,black);
    s.hline(14,44,28,honey);s.hline(14,35,28,shine);
    s.cut(11,48,34,21,3,deep);s.cut(12,49,32,19,3,top);s.cut(13,50,30,17,3,med);
    s.hline(15,50,26,light);
    for(int sign:{-1,1})for(int i=0;i<3;i++){
        int a=28+sign*7,y=54+i*2;
        s.stroke(a,y,a+sign*(8-2*i),y-1,deep);s.stroke(a,y-1,a+sign*(7-2*i),y-2,i==0?shine:honey);
    }
    package(s,20,53,16,11,true);s.box(26,57,4,4,0xbc3928);s.pt(27,57,shine);
    for(int y:{23,53}){
        s.cut(3,y,5,9,1,nut);s.box(4,y+1,3,7,brass);s.vline(4,y+2,4,honey);s.hline(4,y+5,3,wood2);
    }
    s.cut(2,70,52,8,2,dk);s.cut(3,71,50,5,1,deep);
    s.hline(5,71,46,honey);s.hline(5,72,46,brass);s.hline(5,75,46,top);
    for(int x:{6,48})dotNail(s,x,73);
    return s.image;
}
QImage tray(){
    Sheet s(51,29);Dice d(312);
    s.oval(25,26,25,2,nut);
    s.poly({{0,11},{6,1},{44,1},{50,11},{50,25},{0,25}},dk);
    s.poly({{2,12},{7,2},{43,2},{48,12}},brass);
    s.poly({{4,12},{8,4},{42,4},{46,12}},nut);
    plank(s,2,12,47,13,wood2,0xcb6b35,d);s.hline(2,13,47,honey);
    s.cut(11,15,29,8,2,nut);s.cut(12,16,27,6,1,honey);
    for(int x:{3,45})for(int y:{15,21})dotNail(s,x,y);
    return s.image;
}
}
Coach::Coach():room(px::room()),inBox(cabinet(false)),outBox(cabinet(true)),tray(px::tray()){}
QImage Coach::frame(int chapter,qint64 ms){
    view.load(chapter);
    Sheet s(312,208);
    s.box(0,0,312,208,black);
    view.paint(s,0,4,312,105,ms);
    for(int x:{74,106,145,217,246}){
        for(int y=23;y<99;y++){
            int a=x-y/2;
            for(int j=-1;j<=2;j++)s.tint(a+j,y,0xaeedff,.047);
            for(int j=4;j<13;j++)s.tint(a+j,y,0x9ed9ff,.04);
        }
    }
    s.over(room,0,0);
    constexpr double pi=3.14159265;
    double a=(18.5+chapter)*pi/6;
    s.stroke(23,39,23+qRound(6*std::sin(a)),39-qRound(6*std::cos(a)),nut,2);
    s.vline(23,39,10,nut);
    double b=(ms%60000)*pi/30000;
    s.stroke(23,39,23+qRound(10*std::sin(b)),39-qRound(10*std::cos(b)),0xbf3c2e);s.circle(23,39,1,dk);
    for(int x:{69,242}){
        s.glow(x,31,44,44,0xff7824,.2);s.glow(x,33,28,26,0xffaa32,.31+.018*std::cos(ms*.005));s.glow(x,32,15,15,0xffec87,.48);
        s.oval(x,31,4,4,0xfffcb9);
        s.glow(x,107,43,18,0xffb03b,.14);
        for(int y=33;y<135;y++){
            int dx=6+(y-33)/3;
            for(int k=-dx;k<=dx;k++)s.tint(x+k,y,0xffb240,.12*(1.-std::abs(k)/double(dx))*(1.-(y-33)/130.));
        }
    }
    s.glow(157,175,125,48,0xff8b35,.12);
    for(int i=0;i<4;i++){
        int u=(ms/92+i*5)%20;
        s.tint(214+i+qRound(1.4*std::sin(u*.41+i)),90-u,0xfdfce2,.52-u*.023);
    }
    Dice d(8123);
    for(int i=0;i<30;i++){
        int x=d(312),y=mod(d(180)-int(ms/(91+i*4)),168)+19;
        if(std::abs(x-69)>24&&std::abs(x-242)>24)continue;
        double a=std::sin(i+ms*.0012);
        s.tint(x,y,0xffed8a,.28+.26*a);
    }
    for(int y=200;y<208;y++)for(int x=0;x<312;x++)s.tint(x,y,dk,.1*(y-199));
    return s.image;
}
} // namespace post::px
