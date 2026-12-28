#include "pixel.h"
namespace post::px {
QImage souvenir(int chapter){
    Sheet s(24,24);
    constexpr Color dk=0x211428,br=0x934039,wood=0xcc6b3d,shadow=0x672f3d,light=0xffedb1,
        red=0xc83b35,leaf=0x207069,snow=0xfff5d5,blue=0x4b85bf,sky=0x9cdfea;
    switch(chapter){
    case 1: // The station master's copper key.
        s.circle(16,7,6,dk);s.circle(16,7,5,wood);s.circle(16,7,4,honey);s.circle(16,7,2,shadow);
        s.path({{12,7},{12,5},{15,3},{17,3}},snow);
        s.stroke(11,8,1,18,dk,5);s.stroke(12,9,2,19,honey,3);
        s.stroke(11,10,3,18,light);s.hline(7,17,4,br);s.box(5,19,4,3,br);s.hline(6,19,3,honey);
        break;
    case 2: // A bicycle bell with a nick on the rim.
        s.box(10,2,4,6,dk);s.hline(11,3,2,honey);
        s.oval(12,13,8,9,dk);s.oval(12,13,7,8,br);s.oval(12,11,7,6,honey);
        s.oval(10,11,5,5,gold);s.path({{7,12},{8,9},{11,7}},snow,2);
        s.cut(2,15,20,5,1,dk);s.box(3,16,18,2,wood);s.hline(3,16,11,gold);
        s.box(6,17,2,2,dk);s.box(16,11,4,5,dk);s.stroke(17,13,21,8,dk,2);
        s.cut(19,5,5,5,1,dk);s.box(20,6,3,2,red);break;
    case 3:
        s.poly({{1,11},{6,12},{13,3},{17,11},{23,10},{19,20},{6,20}},dk);
        s.poly({{7,13},{13,5},{13,15}},snow);
        s.poly({{14,7},{16,11},{14,14}},0xe5a56c);
        s.poly({{3,13},{10,15},{21,12},{18,18},{7,18}},0xffc881);
        s.poly({{3,13},{10,15},{7,18}},0xbf6542);s.stroke(9,16,19,13,snow);
        s.hline(5,21,12,sky);s.hline(17,20,5,blue);break;
    case 4:
        s.cut(8,1,8,5,2,dk);s.hline(10,2,4,wood);
        s.cut(5,4,14,17,2,dk);s.box(6,5,12,15,br);s.box(7,8,10,9,honey);s.box(9,8,6,9,light);
        s.box(11,10,2,6,snow);s.hline(7,7,10,dk);s.hline(6,18,12,dk);
        s.cut(4,18,16,4,1,dk);s.hline(6,19,12,wood);s.hline(7,19,6,gold);break;
    case 5:
        s.stroke(3,20,18,4,dk,3);s.stroke(4,21,19,5,br);
        for(int k=0;k<4;k++){
            int x=6+k*3,y=17-k*3;
            s.stroke(x,y,x-1,y-8+k,dk,3);s.stroke(x+1,y-1,x,y-8+k,leaf,2);
            s.stroke(x+2,y+1,x+9-k,y+2,dk,3);s.stroke(x+2,y+1,x+9-k,y+2,mint);
            s.vline(x,y-8+k,3,sprig);
        }
        s.stroke(16,6,20,2,mint,2);
        for(auto pt:{P(6,11),P(14,14),P(15,3)}){s.circle(pt.x(),pt.y(),2,red);s.pt(pt.x(),pt.y()-1,light);}
        break;
    case 6:
        s.oval(12,12,10,10,dk);s.circle(12,12,9,br);s.circle(12,11,8,honey);s.circle(12,11,6,leaf);
        s.hline(9,3,6,snow);s.box(5,5,2,3,light);
        s.poly({{8,8},{16,8},{15,12},{12,15},{9,12}},honey);s.hline(8,8,9,light);
        s.hline(9,10,7,wood);s.pt(11,12,wood);s.pt(13,12,wood);s.hline(11,19,4,gold);break;
    case 7:
        s.poly({{2,5},{9,2},{16,5},{22,2},{22,19},{16,22},{9,19},{2,22}},dk);
        s.poly({{3,6},{9,4},{16,6},{21,4},{21,18},{16,20},{9,18},{3,20}},paper);
        s.poly({{9,4},{15,6},{15,20},{9,18}},0xe8a15f);
        s.path({{4,16},{7,12},{12,14},{14,10},{19,7}},leaf,2);
        s.stroke(4,7,9,10,blue);s.stroke(14,16,19,11,blue);
        s.circle(18,7,3,red);s.pt(18,6,snow);s.pt(6,14,honey);break;
    case 8:
        s.cut(6,1,12,10,2,dk);s.box(7,2,10,7,honey);
        for(int k=0;k<3;k++)s.stroke(7+k*4,6,9+k*4,2,br,2);
        s.box(10,9,5,6,dk);s.vline(11,9,5,sky);
        s.path({{11,12},{7,15},{7,18},{10,21},{14,21},{18,17},{17,14}},dk,3);
        s.path({{12,12},{8,15},{8,18},{11,21},{14,21},{19,16},{18,14}},sky);
        s.path({{12,11},{9,15},{9,17},{12,20},{14,20}},paper);break;
    case 9:
        s.oval(12,20,10,3,dk);s.oval(12,19,9,2,sky);
        s.cut(14,9,9,9,3,dk);s.cut(15,10,7,7,2,light);s.cut(16,11,5,4,1,dk);
        s.cut(3,8,15,12,3,dk);s.cut(4,9,13,10,2,blue);s.box(5,10,10,7,sky);
        s.oval(10,9,7,2,light);s.oval(10,9,5,1,br);s.hline(5,12,4,snow);
        s.path({{8,5},{6,3},{8,1}},sky);s.path({{12,6},{14,4},{12,2}},paper);break;
    case 10:
        s.cut(2,2,20,20,3,dk);s.cut(3,3,18,18,2,wood);s.cut(4,4,16,15,2,gold);
        for(auto v:{P(6,11),P(10,8),P(14,8),P(18,11)})s.oval(v.x(),v.y(),1,2,red);
        s.oval(12,15,4,2,red);s.circle(12,13,2,red);
        s.hline(5,4,12,light);break;
    case 11:
        s.cut(3,1,18,20,2,dk);s.cut(4,2,16,18,1,shadow);s.box(6,3,13,15,0xffd69f);
        for(int i:{5,8,11,14})s.hline(8,i,9,wood);
        s.box(13,2,5,20,dk);s.box(14,2,3,19,red);s.pt(15,20,dk);
        s.hline(14,4,3,honey);s.vline(9,3,14,0xde9b65);break;
    default:
        s.circle(12,12,11,dk);s.circle(12,12,10,honey);s.circle(12,12,8,shadow);
        s.circle(12,12,7,red);s.circle(12,12,5,gold);
        s.hline(8,10,9,light);s.box(5,14,15,3,leaf);s.hline(5,14,15,dk);
        s.hline(10,15,5,mint);s.hline(11,17,3,sky);s.hline(10,2,5,snow);break;
    }
    return s.image;
}
} // namespace post::px
