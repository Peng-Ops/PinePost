#include "draw.h"
#include <QFontDatabase>
#include <QPainterPath>
#include <QTextLayout>
namespace post {
Art::Art():map(px::railMap()){
    static const int loaded=QFontDatabase::addApplicationFont(":/rail/fusion.ttf");
    static const int math=QFontDatabase::addApplicationFont(":/rail/symbols.ttf");
    if(loaded<0||math<0)qFatal("Bundled font could not be loaded");
    for(int i=0;i<12;i++){stamps[i]=px::stamp(i+1);keepsakes[i]=px::souvenir(i+1);}
    for(int k=0;k<5;k++)faces[k]=px::face(k);
    px::Sheet tex(144,144);px::Dice d(23981);
    tex.box(0,0,144,144,0xffedc2);
    for(int k=0;k<600;k++)tex.hline(d(144),d(144),d(1,3),d.one(2)?0xfff2cf:0xf9e4b8);
    paper=tex.image;
}
}
namespace post::paint {
bool systemType=false;
QFont font(int size,bool bold,int family,double spacing){
    static const auto installed=QFontDatabase::families();
    static const QString body=installed.contains("Microsoft YaHei UI")?"Microsoft YaHei UI":
                              installed.contains("Microsoft YaHei")?"Microsoft YaHei":"Fusion Pixel 12px Prop zh-Hans";
    static const QString monospaced=installed.contains("Consolas")?"Consolas":body;
    bool pixel=family==1&&!systemType;
    QString face=pixel?"Fusion Pixel 12px Prop zh-Hans":family==2?monospaced:body;
    QStringList faces{face,"Pine Post Symbols"};
    if(face!="Fusion Pixel 12px Prop zh-Hans")faces.append("Fusion Pixel 12px Prop zh-Hans");
    QFont f(faces);
    f.setPixelSize(pixel?size:family==1?qMax(12,qRound(size*.89)):size);
    f.setWeight(bold&&!pixel?QFont::Bold:QFont::Normal);
    if(spacing)f.setLetterSpacing(QFont::AbsoluteSpacing,spacing);
    if(pixel){f.setStyleStrategy(QFont::NoAntialias);f.setHintingPreference(QFont::PreferNoHinting);}
    else f.setHintingPreference(QFont::PreferNoHinting);
    return f;
}
void txt(QPainter &p,R r,const QString& s,double size,C c,int align,bool bold,int face,double spacing){
    if(s.isEmpty()||r.width()<=0)return;
    p.setPen(c);p.setBrush(Qt::NoBrush);
    QFont f=font(qRound(size),bold,face,spacing);
    double need=QFontMetricsF(f).horizontalAdvance(s);
    if(need>r.width()+1)f.setPixelSize(qMax(10,int(f.pixelSize()*r.width()/need)));
    if(face==1&&!systemType){
        // Pixel faces have twelve rows. Nearest-edge hinting drops strokes when
        // a logical pixel spans a fractional number of physical screen pixels.
        double px=f.pixelSize()*p.deviceTransform().m11();
        if(px<17&&std::any_of(s.begin(),s.end(),[](QChar c){return c.unicode()>0x3000;})){
            int sz=f.pixelSize();f=font(qMax(14,qRound(sz*.91)),true,0);
            double width=QFontMetricsF(f).horizontalAdvance(s);
            if(width>r.width())f.setPixelSize(qMax(11,int(f.pixelSize()*r.width()/width)));
        }else if(std::abs(px/12.-std::round(px/12.))>.03)
            f.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias|QFont::NoSubpixelAntialias));
    }
    p.setFont(f);
    const QString shown=need>r.width()+1?QFontMetricsF(f).elidedText(s,Qt::ElideRight,r.width()+1):s;
    p.drawText(r,align|Qt::TextSingleLine|Qt::TextDontClip,shown);
}
void pix(QPainter&p,R r,const QString&s,int sz,C col,int align,double tracking){
    txt(p,r,s,sz,col,align,true,1,tracking);
}
void glowText(QPainter&p,R r,const QString&s,int sz,C col,int align,double tracking){
    pix(p,r.translated(2,3),s,sz,dark,align,tracking);
    pix(p,r,s,sz,col,align,tracking);
}
void para(QPainter &p,R r,const QString &s,int size,C c,bool bold,int lineH,int align) {
    if(s.isEmpty()) return;
    const auto f=font(size,bold);
    QTextOption opt;
    opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    opt.setAlignment(Qt::Alignment(align));
    auto text=s;text.replace('\n',QChar::LineSeparator);
    QTextLayout l(text,f);
    l.setTextOption(opt);
    l.beginLayout();
    qreal y=0;
    while(true) {
        auto row=l.createLine();
        if(!row.isValid()) break;
        row.setLineWidth(r.width());
        row.setPosition(V(0,y));
        y+=lineH?lineH:std::ceil(row.height()*1.18);
    }
    l.endLayout();
    if(y>r.height()+1 && size>13) {para(p,r,s,size-1,c,bold,lineH?lineH-1:0,align);return;}
    p.setPen(c);
    l.draw(&p,r.topLeft()+V(0,align&Qt::AlignVCenter?(r.height()-y)/2:0));
}

void cut(QPainter& p,R r,int k,C fill){
    if(r.width()<=0||r.height()<=0)return;
    k=qMin(k,int(qMin(r.width(),r.height())/2));
    if(k<=0){p.fillRect(r,fill);return;}
    p.fillRect(r.adjusted(k,0,-k,0),fill);
    p.fillRect(R(r.x(),r.y()+k,k,r.height()-k*2),fill);
    p.fillRect(R(r.right()-k,r.y()+k,k,r.height()-k*2),fill);
    if(k>=6)for(int x:{int(r.x()+k/2),int(r.right()-k)})for(int y:{int(r.y()+k/2),int(r.bottom()-k)})
        p.fillRect(R(x,y,k*.5,k*.5),fill);
}
void plate(QPainter& p,R r,int k,C fill,C outline,int w){
    if(w>0){cut(p,r,k,outline);r=pad(r,w);}
    if(fill.alpha())cut(p,r,std::max(0,k-w),fill);
}
void bevel(QPainter&p,R r,C fill,C shine,C edge,int k,bool pressed){
    cut(p,r.translated(0,pressed?1:4),k,dark);
    cut(p,r,k,dark);
    auto inside=pad(r,2);
    cut(p,inside,k-1,edge);
    cut(p,inside.adjusted(0,0,0,pressed?-1:-4),k-1,fill);
    p.fillRect(R(r.x()+k,r.y()+2,r.width()-2*k,pressed?1:3),shine);
    p.fillRect(R(r.x()+2,r.y()+k,2,r.height()-2*k-(pressed?0:3)),mixColor(fill,shine,.5));
}
void line(QPainter&p,V a,V b,C c,double w,bool dashed){
    QPen pen(c,w,dashed?Qt::DashLine:Qt::SolidLine,Qt::FlatCap,Qt::MiterJoin);
    if(dashed)pen.setDashPattern({3,2});
    p.setPen(pen);p.setBrush(Qt::NoBrush);p.drawLine(a,b);
}
void dot(QPainter&p,V a,double r,C fill,C outline,double w){
    p.setPen(w>0?QPen(outline,w):QPen(Qt::NoPen));p.setBrush(fill);p.drawEllipse(a,r,r);
}
void rivet(QPainter&p,V a,int r){
    cut(p,box(a.x(),a.y()+1,r*2+2,r*2+2),2,dark);
    cut(p,box(a.x(),a.y(),r*2,r*2),2,brass);
    p.fillRect(box(a.x()-1,a.y()-r+1,r,2),cream);p.fillRect(box(a.x()+1,a.y()+1,r+1,2),brown);
}
void sprite(QPainter&p,R r,const QImage& im){p.drawImage(r,im);}
void frame(QPainter&p,R r,C base,bool wood){
    cut(p,r.translated(0,6),8,alpha(dark,192));cut(p,r,8,dark);
    cut(p,pad(r,3),6,wood?brass:C("#59627b"));cut(p,pad(r,6),4,wood?brown:C("#38374e"));
    cut(p,pad(r,10),4,dark);cut(p,pad(r,13),2,base);
    if(wood)for(int x:{int(r.left()+7),int(r.right()-7)})for(int y:{int(r.top()+7),int(r.bottom()-7)})rivet(p,V(x,y),3);
}
void note(QPainter&p,R r,const QImage& paper,bool airmail){
    cut(p,r.translated(0,5),4,dark);cut(p,r,4,C("#974e37"));cut(p,pad(r,2),3,C("#ebb677"));
    p.save();p.setClipRect(r.adjusted(3,3,-3,-6));QBrush b(paper);b.setTransform(QTransform::fromScale(2,2));p.fillRect(r,b);
    if(airmail){
        for(int i=0;i<r.width()+25;i+=22){
            p.setPen(Qt::NoPen);p.setBrush(i%44?C("#c33c34"):C("#2a6179"));
            p.drawPolygon(QPolygonF{{r.x()+i,r.y()+4},{r.x()+i+12,r.y()+4},{r.x()+i+5,r.y()+11},{r.x()+i-7,r.y()+11}});
        }
    }
    p.restore();
}
void tag(QPainter&p,R r,C bg,C fg,const QString&s,int size){cut(p,r,4,bg);txt(p,pad(r,2),s,size,fg);}
void letter(QPainter&p,R r,const QString&s,bool active){
    C color=active?C("#ffc651"):C("#ffeac1"),tint=active?C("#e19742"):C("#e4b079");
    cut(p,r.translated(0,2),3,ink);cut(p,r,3,tint);cut(p,r.adjusted(1,1,-1,-4),3,color);
    line(p,r.topLeft()+V(1,2),r.center()+V(0,2),tint,2);line(p,r.topRight()+V(-1,2),r.center()+V(0,2),tint,2);
    txt(p,pad(r,2),s,qMin(25.,r.height()*.74),ink,center,true,2);
}
void star(QPainter&p,V pt,double r,bool on){
    static const char* pat[]={"....A....","...AAA...","...AAA...","AAAAAAAAA",".AAAAAAA.","..AAAAA..","..AA.AA..",".AA...AA.",".A.....A."};
    double k=std::max(1.,std::round(r/4.5));
    for(int y=0;y<9;y++)for(int x=0;x<9;x++)if(pat[y][x]=='A')p.fillRect(R(pt.x()+(x-4.5)*k,pt.y()+(y-4.5)*k,k,k),on?(y<4?gold:orange):C("#62566a"));
}
void pin(QPainter&p,V a,C c,int scale){
    for(int i=0;i<5;i++)p.fillRect(R(a.x()-(4-i)*scale,a.y()+i*scale,(9-2*i)*scale,scale),c);
}
Glyph opIcon(Op op) {
    using G=Glyph;
    if(def(op).arg==Arg::Line&&op!=Op::Jump)return G::Branch;
    switch(op) {
    case Op::HoldNode:case Op::Enqueue:case Op::Deposit:case Op::LeafAdd:return G::Push;
    case Op::TakeNode:case Op::Dequeue:case Op::TakeTown:case Op::SmallRun:return G::Pop;
    case Op::Extract:case Op::Unlink:return G::Bin;
    case Op::PaintDark:case Op::PaintLight:return G::Ring;
    case Op::SetRun:case Op::Locate:case Op::HashStart:case Op::SaveNext:case Op::LargerChild:return G::Eye;
    case Op::Grow:case Op::Sum:return G::Plus;
    case Op::SendSum:case Op::Yes:case Op::Boundary:return G::Tick;
    case Op::No:return G::Close;
    case Op::ReadC:return G::In;
    case Op::ReverseLink:case Op::Slide:case Op::Sink:case Op::SplitLeaf:return G::Swap;
    case Op::Stitch:case Op::Flatten:case Op::Fuse:return G::Link;
    case Op::MoveNext:case Op::NextItem:case Op::NewWord:case Op::AdvanceChar:case Op::PageNext:return G::Next;
    case Op::Return:case Op::Fallback:return G::Undo;
    case Op::GoLeft:case Op::TurnParent:return G::LeftTurn;
    case Op::GoRight:case Op::TurnSibling:return G::RightTurn;
    case Op::SaveBorder:case Op::EmitMatch:case Op::Publish:case Op::CountWord:return G::Pen;
    case Op::In:case Op::ReadA:case Op::ReadB:return G::In;
    case Op::Out:return G::Out;
    case Op::Push:return G::Push;
    case Op::Pop:return G::Pop;
    case Op::End:case Op::Report:return G::Flag;
    case Op::Jump:return G::Jump;
    case Op::Left:case Op::RotateL:return G::LeftTurn;
    case Op::Right:case Op::RotateR:return G::RightTurn;
    case Op::Erase:case Op::Drop:case Op::Remove:return G::Bin;
    case Op::Top:case Op::Visit:case Op::Middle:case Op::Seek:return G::Eye;
    case Op::Red:case Op::Black:return G::Ring;
    case Op::Compare:case Op::Swap:case Op::Shift:return G::Swap;
    case Op::Join:case Op::Add:case Op::AddPicked:return G::Link;
    case Op::IsX:case Op::IsLeft:case Op::Linked:case Op::Empty:case Op::Past:
    case Op::FirstA:case Op::Ordered:case Op::More:case Op::Less:return G::Branch;
    case Op::Parent:case Op::Home:return G::Up;
    case Op::High:case Op::Low:case Op::Sibling:case Op::Next:return G::Next;
    case Op::Record:return G::Pen;
    default:return G::Point;
    }
}
void glyph(QPainter &p,V pos,double size,Glyph g,C col,double width) {
    using G=Glyph;
    p.save();p.setRenderHint(QPainter::Antialiasing,false);p.translate(pos);p.scale(size/24,size/24);p.translate(-12,-12);
    p.setPen(QPen(col,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
    auto path=[&](std::initializer_list<V> v){p.drawPolyline(QPolygonF(v));};
    auto fill=[&](std::initializer_list<V> v){p.setBrush(col);p.drawPolygon(QPolygonF(v));p.setBrush(Qt::NoBrush);};
    auto oval=[&](int x,int y,double r){p.drawEllipse(V(x,y),r,r);};
    auto rect=[&](double x,double y,double w,double h,double r=1){p.drawRoundedRect(R(x,y,w,h),r,r);};
    auto point=[&](V a,double r=1.55){p.save();dot(p,a,r,col);p.restore();};
    switch(g) {
    case G::Settings:
        oval(12,12,7);oval(12,12,2.3);
        for(int i=0;i<8;i++){path({{12,4},{12,2}});p.translate(12,12);p.rotate(45);p.translate(-12,-12);}break;
    case G::Clock:oval(12,12,10);path({{12,5},{12,12},{17,15}});break;
    case G::Fast:fill({{2,4},{11,12},{2,20}});fill({{12,4},{21,12},{12,20}});break;
    case G::Copy:rect(8,8,13,13);path({{5,16},{3,16},{3,3},{16,3},{16,5}});break;
    case G::Chart:rect(3,13,3,6);rect(10,4,3,15);rect(17,8,3,11);break;
    case G::Pin:oval(12,10,7);point({12,10},2.5);path({{6,14},{12,22},{18,14}});break;
    case G::Home:path({{2,11},{12,2},{22,11}});path({{5,10},{5,21},{19,21},{19,10}});break;
    case G::Play:fill({{6,3},{20,12},{6,21}});break;
    case G::Pause:p.setBrush(col);rect(5,4,4,16);rect(15,4,4,16);break;
    case G::Step:fill({{4,5},{14,12},{4,19}});path({{20,4},{20,20}});break;
    case G::Back:fill({{20,5},{10,12},{20,19}});path({{4,4},{4,20}});break;
    case G::Down:path({{5,9},{12,16},{19,9}});break;
    case G::Up:path({{5,15},{12,8},{19,15}});break;
    case G::Next:path({{9,5},{16,12},{9,19}});break;
    case G::Prev:path({{15,5},{8,12},{15,19}});break;
    case G::Close:path({{5,5},{19,19}});path({{19,5},{5,19}});break;
    case G::Plus:path({{12,4},{12,20}});path({{4,12},{20,12}});break;
    case G::Tick:path({{3,13},{9,19},{21,5}});break;
    case G::Note:case G::Menu:
        for(int i:{5,12,19}) {point({3.,double(i)});path({{8.,double(i)},{21.,double(i)}});}break;
    case G::Book:
        path({{12,6},{8,4},{2,4},{2,19},{8,19},{12,21},{16,19},{22,19},{22,4},{16,4},{12,6},{12,21}});break;
    case G::Sound:case G::Mute:
        fill({{2,10},{6,10},{11,5},{11,19},{6,14},{2,14}});
        if (g==G::Mute){path({{15,9},{21,15}});path({{21,9},{15,15}});}
        else {p.drawArc(R(7,6,10,12),-50*16,100*16);p.drawArc(R(4,2,18,20),-48*16,96*16);}
        break;
    case G::Full:
        for(int i=0;i<4;++i){path({{3,9},{3,3},{9,3}});p.translate(12,12);p.rotate(90);p.translate(-12,-12);}break;
    case G::Help:
        oval(12,12,10);p.drawArc(R(9,6,6,6),-90*16,258*16);path({{12,12},{12,13}});point({12,17},1.4);break;
    case G::Bulb:
        p.drawArc(R(5,2,14,14),-42*16,264*16);
        path({{6.8,13.8},{9,17},{15,17},{17.2,13.8}});path({{10,21},{14,21}});break;
    case G::Pen:
        path({{4,15},{16,3},{21,8},{9,20},{3,21},{4,15},{9,20}});path({{13,6},{18,11}});break;
    case G::Undo:case G::Redo:case G::Jump: {
        if (g==G::Redo){p.translate(24,0);p.scale(-1,1);}
        QPainterPath q;q.moveTo(4,8);q.lineTo(14,8);q.cubicTo(23,8,23,20,15,20);q.lineTo(8,20);
        p.drawPath(q);path({{8,3},{3,8},{8,13}});break;}
    case G::Reset:case G::LeftTurn:case G::RightTurn:
        if(g==G::RightTurn){p.translate(24,0);p.scale(-1,1);}
        p.drawArc(R(4,4,16,16),-148*16,287*16);
        path({{4,2},{4,9},{11,9}});if(g!=G::Reset)point({12,12},2);break;
    case G::Speed:path({{3,5},{10,12},{3,19}});path({{13,5},{20,12},{13,19}});break;
    case G::Bin:path({{5,7},{6,21},{18,21},{19,7}});path({{3,6},{21,6}});path({{9,5},{10,3},{14,3},{15,5}});
        path({{10,10},{10,17}});path({{14,10},{14,17}});break;
    case G::Flag:path({{5,22},{5,3},{14,3},{15,5},{21,5},{19,9},{21,13},{13,13},{12,11},{5,11}});break;
    case G::Out:case G::In:case G::Push:case G::Pop:
        if(g==G::In || g==G::Push){path({{12,2},{12,14}});path({{7,9},{12,14},{17,9}});}
        else {path({{12,2},{12,14}});path({{7,7},{12,2},{17,7}});}
        if(g==G::In || g==G::Out)path({{3,12},{3,20},{21,20},{21,12}});
        else{path({{4,17},{20,17}});path({{4,21},{20,21}});}break;
    case G::Branch: path({{5,3},{5,19}});path({{2,16},{5,20},{8,16}});
        path({{5,12},{11,12},{14,7},{21,7}});path({{18,3},{22,7},{18,11}});break;
    case G::Mail:rect(1.8,4,20.4,16,2);path({{2,6},{12,14},{22,6}});break;
    case G::Swap: path({{3,7},{20,7},{16,3}});path({{21,17},{4,17},{8,21}});break;
    case G::Point:oval(12,12,8);point({12,12},3);break;
    case G::Link:oval(5,18,3.5);oval(19,6,3.5);path({{8,15},{16,9}});break;
    case G::Stack:
        path({{3,3},{3,21},{21,21},{21,3}});rect(7,14,10,3);rect(7,7,10,3);break;
    case G::Leaf:
        oval(12,5,3);oval(5,18,3);point({19,18},3.7);
        path({{12,8},{12,11},{5,11},{5,15}});path({{12,11},{19,11},{19,15}});break;
    case G::Ring:p.setBrush(col);oval(12,12,8);break;
    case G::Eye:{QPainterPath e;e.moveTo(1,12);e.quadTo(12,-2,23,12);e.quadTo(12,26,1,12);p.drawPath(e);point({12,12},3.3);break;}
    case G::Arrow:path({{2,12},{21,12}});path({{15,6},{21,12},{15,18}});break;
    case G::Star:star(p,{12,12},11);break;
    case G::Lock:rect(5,10,14,11,2);p.drawArc(R(8,3,8,12),0,180*16);point({12,15},1.3);break;
    default:point({5,12});point({12,12});point({19,12});break;
    }
    p.restore();
}
} // namespace post::paint
