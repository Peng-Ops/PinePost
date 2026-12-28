// Two new, horizontally repeating layers for the art book's rolling cycle test.
// The trestle and verge use the same whole-pixel grid as the in-game horizon.
namespace kit {
void trail(Save& save){
    Sheet deck(624,176),flowerside(624,176);
    Dice d(55823);
    constexpr Color shade=0x201933,iron=0x413047,wood=0x743c42,
                    lit=0xd57442,copper=0x9f4d37,cap=0xffbb68;
    // Stone footing, timber rail and glazed marker lamps.
    deck.box(0,102,624,74,0x1b2135);
    for(int x=13;x<624;x+=26){
        deck.box(x-3,88,7,29,shade);deck.box(x-1,89,3,26,wood);
        deck.vline(x-2,89,25,lit);deck.box(x-4,86,9,4,shade);
        deck.hline(x-3,87,7,lit);deck.hline(x-2,87,3,cap);
        if((x-13)%156==0){
            deck.box(x-2,67,5,22,shade);deck.vline(x-1,70,16,lit);
            deck.cut(x-6,53,13,19,2,shade);deck.box(x-4,55,9,13,lit);
            deck.cut(x-3,56,7,11,1,honey);deck.box(x-1,57,3,9,paper);
            deck.hline(x-5,68,11,copper);deck.hline(x-5,69,11,lit);
            deck.hline(x-7,54,15,shade);deck.hline(x-6,53,13,cap);
            deck.poly({{x-7,52},{x,47},{x+7,52}},shade);
            deck.hline(x-3,51,5,copper);deck.box(x-1,46,3,3,shade);
            deck.hline(x-1,46,2,cap);
            // A lamp is a translucent light source, including on empty pixels.
            QPainter g(&deck.image);
            for(int j=-26;j<=26;j++)for(int i=-18;i<=18;i++){
                double r=1.-i*i/324.-j*j/676.;
                if(r<=0)continue;
                g.fillRect(x+i,61+j,1,1,QColor(255,149,51,int(116*r*r*r)));
            }
        }
    }
    for(int y:{91,103}){
        deck.box(0,y,624,6,shade);deck.hline(0,y+1,624,lit);
        deck.hline(0,y+2,624,wood);deck.hline(0,y+3,624,iron);
        for(int x=13;x<624;x+=26)deck.pt(x,y+2,honey);
    }
    for(int i=0;i<372;i++){
        int x=d(624),y=d(109,119);
        deck.oval(x,y,4,3,d.one(2)?0x16424c:0x184b50);
        deck.stroke(x-1,y,x+1,y-3,d.one(3)?0x5c9173:0x287165);
        if(d.one(3)){deck.hline(x,y-4,2,d.one(2)?px::gold:0xff7850);deck.pt(x,y-5,paper);}
    }
    deck.hline(0,116,624,0x47293a);deck.hline(0,117,624,cap);
    for(int j=0;j<8;j++){
        int y=118+6*j;
        Color planks=blend(0xc46743,0x543244,(j+1)/9.);
        deck.box(0,y,624,5,planks);
        deck.hline(0,y,624,blend(planks,lit,.6));
        deck.hline(0,y+4,624,blend(shade,wood,.67));
        for(int x=d(9,44);x<624;x+=52){
            deck.vline(x,y,5,shade);deck.vline(x+1,y,4,wood);
            deck.pt(x+4,y+2,iron);deck.pt(x-3,y+2,iron);
            deck.hline(x+7,y+d(1,3),d(5,21),blend(planks,lit,.31));
            deck.hline(x+24,y+2,d(3,13),blend(planks,shade,.18));
        }
    }
    for(int x=13;x<624;x+=156)deck.glow(x,124,32,16,0xff9b48,.39);
    deck.box(0,166,624,10,shade);
    // The rider travels on the boards, with stems and petals in front.
    flowerside.box(0,168,624,8,0x111c30);
    for(int j=0;j<225;j++){
        int x=d(624),y=d(163,175),r=d(2,6);
        flowerside.oval(x,y,r+3,r,d.one(2)?0x112638:0x153542);
        flowerside.hline(x-1,y-r,d(1,5),0x205353);
    }
    for(int i=0;i<8;i++){
        int x=29+i*78;
        flowers(flowerside,d,x-24,x+24,176,d(8,16),i%3==0);
    }
    save.put("layers/trestle",deck.image,1,1,true);
    save.put("layers/wildflowers",flowerside.image,1,1,true);
}
} // namespace kit
