// Original key art composed from the game's scenery, engine and character layers.
// All dimensions here are intended as offline previews for a design review.
namespace kit {
QImage insignia(){
    Sheet panel(240,112);
    panel.over(titleLogo(),15,23,false,2);
    for(int sign:{-1,1}){
        for(int i=0;i<3;i++){
            int edge=120+sign*(48+3*i),length=30-i*8;
            panel.hline(sign>0?edge:edge-length,7+4*i,length,0x14112c);
            panel.hline(sign>0?edge:edge-length,6+4*i,length,2-i?0xffdc92:0xe87634);
        }
        int x=120+sign*95;
        panel.hline(sign>0?178:37,96,26,0xe89242);panel.hline(sign>0?179:44,99,17,0xb95432);
        px::star(panel,x,97,0xffd57d,4);
    }
    panel.cut(58,84,124,25,4,0x0b1026);panel.cut(60,85,120,22,3,0xea9250);
    panel.cut(61,86,118,20,2,0x5c2637);panel.cut(62,87,116,16,2,0x902e34);
    panel.hline(65,87,110,0xce4835);panel.hline(66,105,108,0xb95736);
    for(int x:{65,173})panel.box(x,95,2,2,0xffcf74);
    QPainter p(&panel.image);
    QFont type("Fusion Pixel 12px Prop zh-Hans");type.setPixelSize(12);
    type.setStyleStrategy(QFont::NoAntialias);type.setHintingPreference(QFont::PreferNoHinting);
    type.setLetterSpacing(QFont::AbsoluteSpacing,3);
    p.setFont(type);p.setPen(C("#0a112b"));p.drawText(R(61,1,120,22),center,"PINE POST");
    p.setPen(C("#ffe2a0"));p.drawText(R(60,0,120,22),center,"PINE POST");
    p.setPen(C("#43182b"));p.drawText(R(35,85,172,24),center,"最后一班邮车");
    p.setPen(C("#ffebaa"));p.drawText(R(34,84,172,24),center,"最后一班邮车");
    return panel.image;
}
void flowers(Sheet& s,Dice& d,int start,int finish,int base,int amount,bool amber){
    for(int i=0;i<amount;i++){
        int x=d(start,finish),y=base-d(6),h=d(5,19),lean=d(-4,4);
        auto leaf=amber?(d.one(2)?0xc75a30:0x8b3e32):(d.one(2)?0x0b4c51:0x19806a);
        s.stroke(x,y,x+lean,y-h,leaf);
        s.stroke(x,y-2,x-4,y-6,leaf,2);s.stroke(x+lean/2,y-h/2,x+3,y-h/2-5,leaf,2);
        if(!d.one(2))continue;
        auto hue=d.one(3)?0xf46c48:0xffc85b;
        s.cut(x+lean-2,y-h-2,5,5,2,hue);s.box(x+lean-1,y-h-1,2,2,0xffefb0);
    }
}
void locomotive(Sheet& s,const TitleArt& a,int head,int rail){
    Dice d(2245);
    for(int i=0;i<51;i++){
        double t=i/50.;
        int x=head-18-int(162*t)+d(-3,3);
        int y=rail-38-int(26*std::sqrt(t))+d(-4,4);
        int r=2+qRound(t*10);
        if(x+r<=0)continue;
        for(int j=-r;j<=r;j++)for(int u=-r;u<=r;u++)
            if(j*j+2*u*u<=r*r)s.tint(x+j,y+u,u<0?0xfce7cd:0xc098b3,.41*(1-t));
    }
    for(int j=0;j<88;j++){
        int h=2+j/6;
        for(int k=-h;k<=h;k++)s.tint(head+j-6,rail-28+k,0xffc379,(1.-j/88.)*.64*(1.-.25*std::abs(k)/h));
    }
    s.over(a.locomotive,head-399,rail-42);
    s.glow(head-9,rail-28,19,19,0xff9d35,.72);s.box(head-11,rail-29,3,3,0xffffc8);
}
void highPass(Sheet& s,int w,int h,Dice& d){
    // Portrait skies have their own lower moon and snow line.
    int floor=h-134,mx=int(.73*w),my=floor-25;
    for(int y=0;y<floor;y++){
        double k=double(y)/floor;
        auto shade=k<.62?px::blend(0x090e26,0x23336a,k/.62):px::blend(0x23336a,0xde8192,(k-.62)/.38);
        s.hline(0,y,w,shade);
    }
    s.glow(mx,my,56,50,0xffb468,.5);s.glow(mx,my,27,27,0xffbc67,.6);
    s.circle(mx,my,17,0xffdb8b);s.circle(mx+1,my-1,16,0xffedac);
    s.circle(mx+3,my-3,13,0xfff3c1);
    for(int i=0;i<8;i++)s.hline(mx+d(-10,6),my+d(-11,9),d(1,4),0xffe3a0);
    for(int j=0;j<6;j++){
        int a=j%2==0?d(-14,w/3):d(mx+2,w-10),b=floor-d(7,30);
        auto c=j%2?0x8b658c:0x73598a;
        for(int k=0;k<7;k++)s.hline(a+d(-8,19),b+d(-3,1),d(8,51),c);
        s.hline(a+12,b+2,d(15,31),0xffaf8f);
    }
    int pos=0;
    // Jagged sky-line, then a shorter, darker forested ridge.
    for(int i=0;i<2;i++){
        double old=0;int offset=d(10);
        for(int col=0;col<w;col++){
            if(col%4==0)old=d(-2,2);
            double slope=std::abs((col+offset+11*i)%55-27);
            int top=floor+(i?4:-7)-int(slope*(i?.47:.78))+int(old);
            if(!i&&col>mx-30)top+=int(std::clamp(23.-std::abs(double(col-mx))*.68,0.,19.));
            top=qMin(top,floor-1);
            s.vline(col,top,floor+8-top,i?0x332a55:0x6e557f);
            if(!i&&col>0&&top<=pos){
                s.vline(col,top,d(1,4),0xfdc2ae);
                if(d.one(4))s.stroke(col,top+2,col-6,top+11,0xba8291);
            }
            pos=top;
        }
    }
    // Far trees and the staggered village roofs lead into the engine level.
    for(int u=-12;u<w+12;u+=3)
        spruce(s,u,floor+d(13,24),d(15,30),0x28284b,0x433664,d);
    for(int x=-9;x<w;x+=d(7,13)){
        int low=floor+d(17,24),h0=d(7,15),span=d(6,12);
        s.box(x,low-h0,span,h0,0x302445);
        s.poly({{x-1,low-h0},{x+span/2,low-h0-4},{x+span,low-h0}},0x503353);
        s.stroke(x-1,low-h0,x+span/2,low-h0-4,0xcf8278);
        for(int j=2;j<span-1;j+=3)for(int k=3;k<h0;k+=4)
            if(d.one(3))s.box(x+j,low-h0+k,2,2,d.one(2)?0xffc179:0xfe9650);
    }
    for(int x=0;x<w+9;x+=6)spruce(s,x,floor+d(27,34),d(10,18),0x20223c,0x302845,d);
}
QImage wideValley(const Art& a) {
    // Widen the valley rather than cropping the moon or the train's wheels.
    // The quiet left third can sit behind a game-library logo.
    constexpr int w=720,h=232,shore=130,horizon=-7;
    Sheet s(w,h); Dice d(35167);
    for (int row=0;row<h;row++)
        s.hline(0,row,w,px::blend(0x111433,0x273362,std::min(1.,row/79.)));
    s.over(a.title.lake,shore,horizon);
    for(int x=0;x<w;x++){
        int step=std::min(x-shore,shore+479-x);
        if(step<0||step>=19)continue;
        for(int y=0;y<94;y++)s.tint(x,y,px::blend(0x111433,0x273362,std::min(1.,y/79.)),(19-step)/19.);
    }
    for(int k=0;k<138;k++){
        int x=d(w),y=d(65);
        if(std::hypot(x-448,y-42)<34)continue;
        if(d.one(10))px::star(s,x,y,px::gold,d(1,2));
        else s.pt(x,y,d.one(3)?0xffdca6:0x868dbe);
    }
    s.over(a.title.bridge,shore,horizon);
    for(int x=-25;x<242;x+=7)spruce(s,x,h+13,d(162,236)-x/5,0x182443,0x25345a,d);
    for(int x=565;x<w+42;x+=6)spruce(s,x,h+12,d(183,267),0x0e1d38,0x1c3650,d,-1);
    locomotive(s,a.title,410,182+horizon);
    for(int x=-28;x<307;x+=9)spruce(s,x,h+21,d(215,254)-x/3,0x101731,0x152340,d);
    for(int x=-17;x<309;x+=7)spruce(s,x,h+20,d(148,221)-x/3,0x0d132b,0x101b36,d);
    for(int x=-11;x<340;x+=6)spruce(s,x,h+22,d(38,64),0x102238,0x174354,d);
    for(int x=618;x<w+31;x+=14)spruce(s,x,h+18,d(156,269),0x0e162d,0x142844,d,-1);
    for(int k=0;k<32;k++){
        int x=d(23,310),y=d(77,212);
        s.glow(x,y,6,6,0xfebb36,.32);s.hline(x,y,d(1,2),d.one(3)?0xffbe6c:0x9d9166);
    }
    beam(s,674,62,176);
    s.glow(674,62,45,45,0xff9934,.29);
    s.box(0,218,w,14,0x101329);
    s.hline(317,217,402,0x50263b);
    package(s,406,190,47,29);package(s,421,168,33,25);
    package(s,380,196,34,24);package(s,392,182,28,17,true);
    s.glow(425,187,51,36,0xff9431,.15);
    s.oval(541,217,86,6,0x15122a);
    s.over(panda(Pose::Hold,1,false,0),459,31,false,3);
    flowers(s,d,-8,248,h+2,84,false);
    flowers(s,d,633,w+8,h+2,40,true);
    return s.image;
}
QImage keyScene(const Art& a,int w,int h,int kind){
    // The upper sky is extended for portrait artwork, leaving the mountain
    // ridge, viaduct, lamp and courier at the original pixel pitch.
    Sheet s(w,h);Dice d(51353);
    bool portrait=kind==1,slim=kind==2;
    int x=portrait?int(.71*w)-318:0;
    int y=portrait?h-245:slim?-22:h<250?-20:2;
    for(int row=0;row<h;row++)s.hline(0,row,w,px::blend(0x0a0c24,0x0c1030,std::min(1.,row/60.)));
    s.over(a.title.lake,x,y);
    if(portrait)highPass(s,w,h,d);
    for(int i=0;i<w/6;i++){
        int u=d(w),v=d(std::max(30,y+64));
        if(std::hypot(u-318-x,v-49-y)<27)continue;
        if(i%5==0)px::star(s,u,v,px::gold,i%3+1);
        else s.pt(u,v,i%3?0x6f8fbf:0xffecba);
    }
    s.over(a.title.bridge,x,y);
    int rail=y+182;
    if(portrait){
        for(int i=0;i<6;i++)spruce(s,d(-8,18),h+4,d(120,206),0x0e162f,0x233753,d);
        for(int i=0;i<4;i++)spruce(s,d(w-8,w+14),h+3,d(107,182),0x0b1a32,0x204659,d);
    }else s.over(a.title.bank,0,y);
    int front=portrait?w-133:slim?280:276;
    locomotive(s,a.title,front,rail);
    if(!portrait){
        // A dark pine slope for the lettering, with the engine crossing in front.
        for(int i=-18;i<172;i+=10)
            spruce(s,i,h+20,h+14-int(i*.66)+d(17),0x0e142d,0x12283f,d);
        for(int i=-5;i<205;i+=11)
            spruce(s,i,h+21,h+5-int(i*.81)+d(20),0x0d1129,0x122033,d);
        for(int u=-14;u<175;u+=9)
            spruce(s,u,h+17,d(27,63)+int(75*std::exp(-u*.024)),0x0e1f36,0x15374b,d);
        for(int u=51;u<156;u+=13){
            int k=h-24-d(56);
            s.glow(u,k,7,7,0xfebb36,.32);s.pt(u,k,0xffbe6c);
        }
        for(int u=36;u<199;u+=3){
            if(d.one(4))s.pt(u,d(17,h-16),d.one(2)?0xffcd89:0x6197b5);
        }
    }else{
        // Maintain one common foreground plane for both vertical trims.
        for(int i=-15;i<w+12;i+=8)spruce(s,i,h+29,d(41,80),0x0f2036,0x234651,d);
    }
    int scale=(slim||portrait)?2:3;
    int pw=scale*70;
    int heroX=portrait?w-143:slim?322:269;
    int ground=h-13;
    int lx=portrait?w-22:slim?439:454;
    int ly=portrait?rail-27:slim?35:62;
    beam(s,lx,ly,h-ly+12);
    s.glow(lx,ly,42,51,0xffa832,.33);
    s.box(0,h-11,w,11,0x11152a);
    int parcel=portrait?19:slim?292:244;
    package(s,parcel,h-44,42,28);package(s,parcel+11,h-65,34,23);
    package(s,parcel-16,h-34,30,19);package(s,parcel-8,h-47,24,14,true);
    s.glow(parcel+8,h-41,49,38,0xff8d35,.16);
    s.oval(heroX+scale*27,ground,scale*31,5,0x141326);
    s.over(panda(Pose::Hold,1,false,0),heroX,ground-scale*62,false,scale);
    for(int i=0;i<25;i++){
        int u=d(w),v=d(h);
        if(u>=heroX-1&&u<heroX+pw-18&&v>ground-scale*60)continue;
        if(!d.one(3))continue;
        s.glow(u,v,6,5,0xffbd46,.28);s.pt(u,v,0xffdb90);
    }
    flowers(s,d,-8,portrait?53:122,h+3,portrait?38:65,false);
    flowers(s,d,w-(portrait?47:53),w+7,h+3,36,true);
    return s.image;
}
// Output canvas preserves square pixel geometry even when store crops differ.
QImage poster(const Art& a,int width,int height,int kind){
    bool vertical=kind==1,tiny=kind==2,hero=kind==3;
    int w=vertical?(height==900?200:248):480,h=qRound(w*height/double(width));
    auto background=hero?wideValley(a):keyScene(a,w,h,kind);
    QImage out(width,height,QImage::Format_ARGB32_Premultiplied);out.fill(0xff111329);
    QPainter p(&out);p.drawImage(out.rect(),background);
    if(!hero){
        auto logo=insignia();
        double size=vertical?width*1.01:tiny?width*.524:width*.532;
        double x=vertical?(width-size)*.5:width*.009;
        double logoH=size*logo.height()/logo.width();
        double y=vertical?height*.019:(height-logoH)*.208;
        p.drawImage(R(x,y,size,logoH),logo);
    }
    return out;
}
void covers(Save& save,Art& art){
    save.put("covers/main-1232x706",poster(art,1232,706,0));
    save.put("covers/header-920x430",poster(art,920,430,0));
    save.put("covers/small-462x174",poster(art,462,174,2));
    save.put("covers/vertical-748x896",poster(art,748,896,1));
    save.put("covers/library-600x900",poster(art,600,900,1));
    save.put("covers/hero-3840x1240",poster(art,3840,1240,3));
    auto logo=insignia().scaledToWidth(1200,Qt::FastTransformation);
    save.put("covers/logo-1200x560",logo,1,1,true);
}
} // namespace kit
