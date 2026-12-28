#include "effects.h"
#include "window.h"
#include <QCoreApplication>
#include <QFile>
#include <QDir>
#include <QtEndian>
#include <mutex>
#include <thread>
#include <atomic>
#include <array>
#include <cmath>
#ifdef Q_OS_WIN
# define WIN32_LEAN_AND_MEAN
# ifndef NOMINMAX
# define NOMINMAX
# endif
# include <windows.h>
# include <mmsystem.h>
#endif

namespace post {
namespace {
constexpr int rate=48000;
struct Wav {
    QByteArray samples;
    int pos=0,frames=0;
    void load(const QString& name){
        QFile f(name);if(!f.open(QIODevice::ReadOnly)||f.size()<48||f.size()>40000000)return;
        auto h=f.read(44);auto p=h.constData();
        if(std::memcmp(p,"RIFF",4)||std::memcmp(p+8,"WAVEfmt ",8)||std::memcmp(p+36,"data",4)||
           qFromLittleEndian<quint16>(p+20)!=1||qFromLittleEndian<quint16>(p+22)!=2||
           qFromLittleEndian<quint32>(p+24)!=rate||qFromLittleEndian<quint16>(p+34)!=16||
           qFromLittleEndian<quint32>(p+40)!=f.size()-44)return;
        samples=f.readAll();frames=int(samples.size()/4);
    }
    void get(double& left,double& right,double gain){
        if(!frames||gain<.0001)return;
        if(pos>=frames)pos=0;
        auto v=samples.constData()+pos*4;
        double a=std::min({1.,pos/(rate*.22),(frames-pos)/(rate*.55)});
        left+=gain*a*qFromLittleEndian<qint16>(v);right+=gain*a*qFromLittleEndian<qint16>(v+2);
        ++pos;
    }
};
using Wave=std::vector<float>;
Wave foley(int n){
    // Mechanical transients only. All music comes from the four original WAV files.
    constexpr double times[]{.061,.14,.17,.19,.18,.65,.88,.32,.085,.26};
    int len=int(times[n]*rate);Wave a(len);px::Dice rand(8180+n*3);double lp=0;
    for(int i=0;i<len;i++){
        double t=i/double(rate),x=i/double(len),noise=rand(-32767,32767)/32767.;
        lp+=.19*(noise-lp);
        auto sine=[&](double hz){return std::sin(6.283185307*t*hz);};
        double v=0;
        switch(n){
        case 0:v=(.7*sine(577)+.44*sine(971)+lp*3)*std::exp(-x*8);break;
        case 1:v=(noise-lp)*std::sin(x*3.14159)*(.33+.12*sine(34))+.1*lp;break;
        case 2:v=(sine(188-31*x)+lp*3)*std::exp(-x*10)+.3*sine(930)*std::exp(-x*5)+lp*.5*std::exp(-std::abs(x-.48)*23);break;
        case 3:v=(sine(139)+lp*5)*std::exp(-x*9)+.7*std::sin(3.14159*x)*lp;break;
        case 4:v=(sine(178-49*x)+sine(276-82*x)+.6*noise)*std::exp(-x*5);break;
        case 5:v=(.8*sine(1159)+.48*sine(2326)+.33*sine(3237)) * std::exp(-x*6)+.3*sine(1181)*std::exp(-x*8);break;
        case 6:v=(sine(347+3*sine(2))+.46*sine(528+3*x)+lp*.94)*.39*std::pow(std::sin(x*3.14159),.53);break;
        case 7:v=(noise-.4*lp)*(.38*std::exp(-std::abs(x-.31)*6)+.27*std::exp(-std::abs(x-.66)*12))*(1+.3*sine(53));break;
        case 8:v=(sine(296+221*x)+sine(628+52*x)*.3)*std::exp(-4*x);break;
        case 9:v=(sine(207)+1.8*lp)*std::exp(-x*15)+lp*std::exp(-std::abs(x-.26)*16);break;
        }
        a[i]=float(3400*v*std::min({1.,i/120.,(len-i)/350.}));
    }
    return a;
}
}
struct Soundscape::Impl {
    std::array<Wav,4> music;
    std::array<Wave,10> effects;
    std::array<int,10> voices;
    std::array<double,4> gain{};
    int track=0;
    double musicVolume=0,fxVolume=0,ambient=0,room=0,rain=0,wet=0;
    bool moving=false;
    px::Dice dice{49816};
    double wind=0,low=0,clack=0,air=0;
    int rail=0;
    std::mutex gate;
#ifdef Q_OS_WIN
    HWAVEOUT out=nullptr;
    HANDLE available=nullptr;
    std::array<WAVEHDR,5> headers{};
    std::array<std::array<short,1920>,5> buffers{};
    std::atomic<bool> alive{false};
    std::thread worker;
    void open(Soundscape* parent){
        WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
        available=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!available||waveOutOpen(&out,WAVE_MAPPER,&fmt,reinterpret_cast<DWORD_PTR>(available),0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){out=nullptr;return;}
        for(int i=0;i<int(headers.size());i++){
            auto& header=headers[i];
            header.lpData=reinterpret_cast<LPSTR>(buffers[i].data());
            header.dwBufferLength=DWORD(buffers[i].size()*sizeof(short));
            if(waveOutPrepareHeader(out,&header,sizeof(header))!=MMSYSERR_NOERROR){stop();return;}
        }
        alive=true;
        worker=std::thread([this,parent]{
            while(alive){
                for(int i=0;i<int(headers.size())&&alive;i++)if(!(headers[i].dwFlags&WHDR_INQUEUE)){
                    parent->render(buffers[i].data(),int(buffers[i].size()/2));
                    if(waveOutWrite(out,&headers[i],sizeof(WAVEHDR))!=MMSYSERR_NOERROR){alive=false;break;}
                }
                WaitForSingleObject(available,40);
            }
        });
    }
    void stop(){
        alive=false;
        if(available)SetEvent(available);
        if(worker.joinable())worker.join();
        if(out){
            waveOutReset(out);
            for(auto& h:headers)if(h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(out,&h,sizeof(h));
            waveOutClose(out);out=nullptr;
        }
        if(available){CloseHandle(available);available=nullptr;}
    }
#endif
    explicit Impl(QString folder){
        if(folder.isEmpty())folder=QCoreApplication::applicationDirPath()+"/sound";
        for(int k=0;k<4;k++)music[k].load(folder+QString("/track%1.wav").arg(k));
        for(int k=0;k<10;k++)effects[k]=foley(k);
        voices.fill(-1);
    }
};
Soundscape::Soundscape(bool device,const QString& folder):impl(std::make_unique<Impl>(folder)){
#ifdef Q_OS_WIN
    if(device)impl->open(this);
#else
    Q_UNUSED(device);
#endif
}
Soundscape::~Soundscape(){
#ifdef Q_OS_WIN
    impl->stop();
#endif
}
bool Soundscape::tracksReady()const{
    for(auto &w:impl->music)if(!w.frames)return false;
    return true;
}
bool Soundscape::connected()const{
#ifdef Q_OS_WIN
    return impl->alive;
#else
    return false;
#endif
}
void Soundscape::set(int track,int music,int effects,int ambience,bool moving,bool rain){
    auto &m=*impl;std::lock_guard<std::mutex> guard(m.gate);
    m.track=std::clamp(track,0,3);m.musicVolume=music*.102;
    m.fxVolume=effects*.11;m.ambient=ambience*.10;m.moving=moving;m.rain=rain?1:0;
}
void Soundscape::trigger(Effect e){
    std::lock_guard<std::mutex> guard(impl->gate);if(impl->fxVolume>0)impl->voices[int(e)]=0;
}
void Soundscape::render(short* pcm,int frames){
    auto& m=*impl;std::lock_guard<std::mutex> guard(m.gate);
    for(int i=0;i<frames;i++){
        double left=0,right=0;
        for(int k=0;k<4;k++){
            constexpr double trim[]{1.00,2.23,1.34,1.55};
            double target=k==m.track?m.musicVolume*trim[k]:0;
            m.gain[k]+=(target-m.gain[k])*(target==0&&m.musicVolume==0?.002:.000065);
            m.music[k].get(left,right,m.gain[k]);
        }
        double effects=0;
        for(int k=0;k<10;k++){
            int& v=m.voices[k];if(v<0)continue;
            effects+=m.effects[k][v++];if(v>=int(m.effects[k].size()))v=-1;
        }
        m.room+=((m.moving?m.ambient:0)-m.room)*.00022;
        m.wet+=(m.rain-m.wet)*.00011;
        const double noise=m.dice(-16383,16383)/16383.;
        m.wind+=(noise-m.wind)*.009;m.low+=(m.wind-m.low)*.016;
        m.air+=(noise-m.air)*.24;
        if(m.rail==0||m.rail==7000)m.clack=m.rail?.8:1;
        m.clack*=.99884;m.rail=(m.rail+1)%36400;
        double under=(m.low*3000+m.wind*1860+m.clack*(m.air*930+m.wind*2900)+m.wet*(m.air*500+noise*104))*m.room;
        double common=effects*m.fxVolume+under;
        pcm[i*2]=short(std::clamp(left+common,-32766.,32766.));
        pcm[i*2+1]=short(std::clamp(right+common,-32766.,32766.));
    }
}
} // namespace post
