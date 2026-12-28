#include "draw.h"
namespace post {
using namespace paint;
using A=Action;
using G=Glyph;
namespace {
constexpr int thresholds[]{0,1,4,7,10,12};
const QStringList names{"松针绿","晴海蓝","枫邮红","巡林绿","夜雾紫","晨湾金","雪原白","梅子汽水"};
const QStringList ranks{"见习邮差","正式邮差","巡回邮差","领班邮差","专线主管","夜邮接班人","全星纪念","加急件纪念"};
}
bool Window::earned(int uniform)const{
    if(uniform==7)return expressStations()==12;
    if(uniform<0||uniform>6)return false;
    return uniform==6?stars()==int(levels().size())*3:seals()>=thresholds[uniform];
}
void Window::wear(int uniform){
    if(!earned(uniform))return;
    outfit=uniform;
    art.faces[0]=px::face(0,0,outfit);
    setWindowIcon(QIcon(QPixmap::fromImage(px::icon(outfit))));
}
void Window::locker(QPainter&p){
    auto ms=motion();
    sprite(p,{0,0,1600,900},art.title.frame(ms,false,outfit));
    p.fillRect(R(0,0,1600,900),C(12,12,32,178));
    button(p,{54,42,153,54},A::Close,G::Prev,"返回","返回  ·  Esc");
    glowText(p,{247,30,626,80},"小栗的行李箱",40,white,left,3);
    star(p,{1167,72},17);
    txt(p,{1199,43,142,53},QString("%1 / %2").arg(stars()).arg(3*levels().size()),23,cream,left,true,2);
    pix(p,{1346,39,202,60},rank(),26,teal,right);
    R ticket(54,137,519,669);
    note(p,ticket,art.paper);
    pix(p,{92,176,435,55},"夜班邮差证",33,brown,left,2);
    txt(p,{94,231,435,37},"PINE POST    /    STAFF  101",17,dim,left,true,2,2);
    bool show=hover.action==A::Outfit&&earned(hover.id);
    int pick=show?hover.id:outfit;
    plate(p,{91,287,445,292},5,C("#373756"),brown,4);
    p.save();p.setClipRect(R(95,291,437,284));
    art.route.load(std::clamp(seals(),0,11));
    px::Sheet bg(312,106);
    art.route.paint(bg,0,0,312,106,ms/4);
    sprite(p,{-77,283,845,294},bg.image);
    p.fillRect(R(90,539,451,43),C("#6a353b"));
    p.fillRect(R(90,539,451,6),brass);
    for(int x=114;x<532;x+=43)p.fillRect(R(x,544,3,32),brown);
    p.fillRect(R(188,550,230,13),C("#362335"));
    const auto pose=show?px::Pose::Cheer:px::Pose::Hold;
    sprite(p,{179,307,280,260},px::panda(pose,int(ms/199),ms%4903>4766,pick));
    int display=hover.action==A::Charm&&hover.id>=0&&clearedAt(hover.id+1)==countIn(hover.id+1)?hover.id:souvenir;
    if(display>=0){
        line(p,{481,288},{481,343},brown,6);line(p,{480,288},{480,343},gold,2);
        sprite(p,{429,330,104,104},art.keepsakes[display]);
    }
    p.restore();
    pix(p,{94,600,422,50},QString("小栗    ·    %1").arg(names[pick]),27,ink,left,1);
    line(p,{94,663},{532,663},C("#b47e52"),2,true);
    txt(p,{92,676,428,45},QString("邮戳   %1 / 12           投递   %2 / %3").arg(two(seals())).arg(completed()).arg(levels().size()),21,green,left);
    txt(p,{92,720,427,48},display<0?"车厢挂件    暂未悬挂":"车厢挂件    "+stop(display+1).postmark,20,dim,left);
    frame(p,{596,137,946,669},deck,true);
    pix(p,{643,174,280,45},"随车制服",26,cream,left,2);
    txt(p,{867,175,623,43},QString("晋升领新制服   ·   全星纪念   ·   加急 %1 / 12 站").arg(expressStations()),18,sky,right);
    for(int i=0;i<8;i++){
        R r(641+107*i,237,98,147);
        bool can=earned(i),focus=hot(A::Outfit,i),active=i==outfit;
        plate(p,r,6,active?brown:focus?C("#41435d"):deep,active?gold:focus?sky:C("#524258"),3);
        double x=r.center().x();
        if(can){
            sprite(p,box(x,290,91,91),px::icon(i));
            if(active)glyph(p,{r.right()-11,r.top()+9},24,G::Tick,teal,4);
        }else{
            glyph(p,{x,286},30,G::Lock,mute);
            txt(p,box(x,323,92,27),i==7?"加急件":i==6?"全星":QString("%1 枚邮戳").arg(thresholds[i]),16,sky);
        }
        txt(p,box(x,356,98,35),names[i],18,can?white:mute);
        add(A::Outfit,r,i,ranks[i]+(can?"   ·   点击换装":i==7?"   ·   工坊十二站各送达一件":i==6?"   ·   获取全部星星后解锁":QString("   ·   收集 %1 枚邮戳").arg(thresholds[i])));
    }
    line(p,{646,414},{1493,414},C("#584656"),2,true);
    pix(p,{645,427,304,45},"车厢挂件",26,cream,left,2);
    txt(p,{898,429,589,42},"点选纪念物挂上，再点一次取下。",18,sky,right);
    for(int j=0;j<12;j++){
        int ch=j+1;R r(642+(j%6)*143,484+(j/6)*138,131,125);
        bool can=clearedAt(ch)==countIn(ch),active=souvenir==j,focus=hot(A::Charm,j);
        plate(p,r,6,active?green:focus?C("#41435d"):deep,active?teal:focus?cream:C("#544257"),2);
        double x=r.center().x();
        if(can)sprite(p,box(x,r.y()+47,79,79),art.keepsakes[j]);
        else glyph(p,{x,r.y()+53},28,G::Lock,mute);
        txt(p,box(x,r.bottom()-24,121,35),can?stop(ch).postmark:stop(ch).name,17,can?white:mute);
        add(A::Charm,r,j,can?stop(ch).name+"   ·   "+stop(ch).postmark:"完成"+stop(ch).name+"的全部委托后解锁");
    }
    txt(p,{100,830,1400,44},"值班时按 I 打开行李箱。换装与挂件会随程序一起保存。",19,sky);
}
} // namespace post
