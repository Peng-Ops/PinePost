#include "effects.h"
#include "window.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cmath>
#include <array>
#include <algorithm>
#include <cstdio>

using namespace post;
#define CHECK(expr) do{if(!(expr))qFatal("Sound check failed at %d: %s",__LINE__,#expr);}while(0)
namespace {
struct Meter{
    int peak=0;
    long long samples=0,over=0;
    double energy=0;
    void record(const short* pcm,int n){
        for(int i=0;i<n;i++){
            int a=std::abs(int(pcm[i]));
            peak=std::max(peak,a);over+=a>=32766;energy+=double(a*a);
        }
        samples+=n;
    }
    double rms()const{return std::sqrt(energy/std::max(1LL,samples));}
};
Meter read(Soundscape& s,int frames){
    Meter m;
    while(frames>0){
        int n=std::min(frames,4800);
        std::array<short,9600> block{};
        s.render(block.data(),n);m.record(block.data(),2*n);frames-=n;
    }
    return m;
}
}
int main(int argc,char**argv){
    QCoreApplication app(argc,argv);
    Soundscape mixer(false);
    CHECK(mixer.tracksReady()&&!mixer.connected());
    CHECK(read(mixer,4800).peak==0);
    constexpr int seconds[4]={81,130,116,108};
    for(int track=0;track<4;track++){
        mixer.set(track,5,0,0,false,false);
        auto m=read(mixer,seconds[track]*48000);
        std::printf("Track %d   RMS %.2f  peak %d  limited %lld\n",track,m.rms(),m.peak,m.over);
        CHECK(m.rms()>100&&m.rms()<8000&&m.over==0);
    }
    mixer.set(3,0,0,0,false,false);read(mixer,48000);CHECK(read(mixer,4800).peak==0);
    mixer.set(3,0,0,7,true,true);
    auto ambience=read(mixer,96000);CHECK(ambience.peak>250&&ambience.rms()<3500);
    mixer.set(3,0,6,0,false,false);read(mixer,96000);
    for(int i=0;i<10;i++){
        mixer.trigger(Effect(i));
        auto m=read(mixer,48000);CHECK(m.peak>=100&&m.over==0);
    }
    mixer.set(3,0,0,0,false,false);mixer.trigger(Effect::Win);CHECK(read(mixer,48000).peak==0);
    QTemporaryDir folder;CHECK(folder.isValid());
    Soundscape missing(false,folder.path());CHECK(!missing.tracksReady());
    missing.set(1,5,5,0,false,false);CHECK(read(missing,2400).peak==0);
    missing.trigger(Effect::Tap);CHECK(read(missing,8000).peak>300);
    std::puts("Silent output, music, crossfade, weather, ten effects and fallback verified.");
}
