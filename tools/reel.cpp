// A deterministic recording of real widget input and frames, using Windows' H.264 encoder.
// This optional tool is not linked into the player's executable.
#include "draw.h"
#include "effects.h"
#include <QApplication>
#include <QDir>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QFontDatabase>
#include <cstdio>
#include <algorithm>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wrl/client.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

namespace {
using Microsoft::WRL::ComPtr;
constexpr int width=1600,height=900,fps=25;
constexpr LONGLONG frameTicks=10000000/fps;
void check(HRESULT hr, int line){
    if(FAILED(hr)) {std::fprintf(stderr,"Media Foundation failure at line %d: %08lx\n",line,(unsigned long)hr);std::exit(3);}
}
#define MF_OK(call) check((call),__LINE__)

struct Encoder{
    ComPtr<IMFSinkWriter> sink;
    DWORD stream=0,audio=0;
    int count=0;
    explicit Encoder(const QString &dest){
        MF_OK(MFCreateSinkWriterFromURL(dest.toStdWString().c_str(),nullptr,nullptr,sink.GetAddressOf()));
        for(int pass=0;pass<2;++pass){
            ComPtr<IMFMediaType> type;
            MF_OK(MFCreateMediaType(type.GetAddressOf()));
            MF_OK(type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
            MF_OK(type->SetGUID(MF_MT_SUBTYPE,pass?MFVideoFormat_NV12:MFVideoFormat_H264));
            MF_OK(MFSetAttributeSize(type.Get(),MF_MT_FRAME_SIZE,width,height));
            MF_OK(MFSetAttributeRatio(type.Get(),MF_MT_FRAME_RATE,fps,1));
            MF_OK(MFSetAttributeRatio(type.Get(),MF_MT_PIXEL_ASPECT_RATIO,1,1));
            MF_OK(type->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
            MF_OK(type->SetUINT32(MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT709));
            if(!pass) {
                MF_OK(type->SetUINT32(MF_MT_AVG_BITRATE,5400000));
                MF_OK(sink->AddStream(type.Get(),&stream));
            } else {
                MF_OK(type->SetUINT32(MF_MT_DEFAULT_STRIDE,width));
                MF_OK(sink->SetInputMediaType(stream,type.Get(),nullptr));
            }
        }

        for(int pass=0;pass<2;pass++){
            ComPtr<IMFMediaType> sound;
            MF_OK(MFCreateMediaType(sound.GetAddressOf()));
            MF_OK(sound->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));
            MF_OK(sound->SetGUID(MF_MT_SUBTYPE,pass?MFAudioFormat_PCM:MFAudioFormat_AAC));
            MF_OK(sound->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2));
            MF_OK(sound->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,48000));
            MF_OK(sound->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));
            MF_OK(sound->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,pass?192000:24000));
            if(pass){
                MF_OK(sound->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4));
                MF_OK(sound->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT,TRUE));
                MF_OK(sink->SetInputMediaType(audio,sound.Get(),nullptr));
            }else{
                MF_OK(sound->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE,0));
                MF_OK(sound->SetUINT32(MF_MT_AAC_AUDIO_PROFILE_LEVEL_INDICATION,0x29));
                MF_OK(sink->AddStream(sound.Get(),&audio));
            }
        }
        MF_OK(sink->BeginWriting());
    }
    void writeAudio(post::Soundscape& mix){
        constexpr DWORD samplesPerFrame=48000/fps,len=samplesPerFrame*4;
        static_assert(48000%fps==0);
        ComPtr<IMFMediaBuffer> buf;
        MF_OK(MFCreateMemoryBuffer(len,buf.GetAddressOf()));
        BYTE *ptr=nullptr;
        MF_OK(buf->Lock(&ptr,nullptr,nullptr));
        mix.render(reinterpret_cast<short*>(ptr),samplesPerFrame);
        MF_OK(buf->Unlock());MF_OK(buf->SetCurrentLength(len));
        ComPtr<IMFSample> smp;MF_OK(MFCreateSample(smp.GetAddressOf()));
        MF_OK(smp->AddBuffer(buf.Get()));
        MF_OK(smp->SetSampleTime(frameTicks*count));
        MF_OK(smp->SetSampleDuration(frameTicks));
        MF_OK(sink->WriteSample(audio,smp.Get()));
    }
    void write(const QImage& image){
        constexpr DWORD size=width*height*3/2;
        ComPtr<IMFMediaBuffer> buffer;
        MF_OK(MFCreateMemoryBuffer(size,buffer.GetAddressOf()));
        BYTE *out=nullptr;MF_OK(buffer->Lock(&out,nullptr,nullptr));
        // Limited-range BT.709. Chroma is averaged over the complete 2x2 block.
        BYTE *uv=out+width*height;
        for(int y=0;y<height;y+=2){
            const auto *a=image.constScanLine(y),*b=image.constScanLine(y+1);
            for(int x=0;x<width;x+=2){
                int r=0,g=0,blue=0;
                auto put=[&](const uchar *q,int offset){
                    r+=q[2];g+=q[1];blue+=q[0];
                    out[offset]=16+((47*q[2]+157*q[1]+16*q[0]+128)>>8);
                };
                put(a+x*4,y*width+x);put(a+x*4+4,y*width+x+1);
                put(b+x*4,(y+1)*width+x);put(b+x*4+4,(y+1)*width+x+1);
                *uv++=128+((-26*r-86*g+112*blue+512)>>10);
                *uv++=128+((112*r-102*g-10*blue+512)>>10);
            }
        }
        MF_OK(buffer->Unlock());MF_OK(buffer->SetCurrentLength(size));
        ComPtr<IMFSample> sample;
        MF_OK(MFCreateSample(sample.GetAddressOf()));
        MF_OK(sample->AddBuffer(buffer.Get()));
        MF_OK(sample->SetSampleTime(frameTicks*count++));
        MF_OK(sample->SetSampleDuration(frameTicks));
        MF_OK(sink->WriteSample(stream,sample.Get()));
    }
    void finish(){
        MF_OK(sink->Finalize());sink.Reset();
        std::printf("Wrote %d frames at %d fps, %.2f seconds\n",count,fps,double(count)/fps);
    }
};
void inspect(const QString& path,const QString &folder){
    ComPtr<IMFSourceReader> reader;
    MF_OK(MFCreateSourceReaderFromURL(path.toStdWString().c_str(),nullptr,reader.GetAddressOf()));
    constexpr DWORD stream=MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    ComPtr<IMFMediaType> type;
    MF_OK(MFCreateMediaType(type.GetAddressOf()));
    MF_OK(type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
    MF_OK(type->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_NV12));
    MF_OK(reader->SetCurrentMediaType(stream,nullptr,type.Get()));
    ComPtr<IMFMediaType> actual;
    MF_OK(reader->GetCurrentMediaType(stream,actual.GetAddressOf()));
    UINT32 w=0,h=0;MF_OK(MFGetAttributeSize(actual.Get(),MF_MT_FRAME_SIZE,&w,&h));
    if(w!=width || h!=height)qFatal("Unexpected decoded size");
    int count=0;LONGLONG last=-1;
    for(;;){
        DWORD flags=0;LONGLONG t=0;ComPtr<IMFSample> sample;
        MF_OK(reader->ReadSample(stream,0,nullptr,&flags,&t,sample.GetAddressOf()));
        if(flags & MF_SOURCE_READERF_ENDOFSTREAM)break;
        if(!sample)continue;
        if(t<=last) qFatal("Non-monotonic time");
        last=t;
        if(!folder.isEmpty() && (count%125)==40){
            ComPtr<IMFMediaBuffer> buffer;
            MF_OK(sample->ConvertToContiguousBuffer(buffer.GetAddressOf()));
            BYTE *data=nullptr;DWORD len=0;
            MF_OK(buffer->Lock(&data,nullptr,&len));
            if(len<width*height*3/2)qFatal("Short frame");
            if(count==40)std::printf("Decoded NV12 bytes %lu, active %d expected, padded rows %lu\n",len,width*height*3/2,len*2/(3*width));
            // H.264 decoding may include macroblock padding after the last luma row.
            const int uvPlane=int(len/3*2);
            QImage picture(width,height,QImage::Format_RGB32);
            const auto c=[](int v){return qBound(0,v,255);};
            for(int y=0;y<height;++y){
                auto row=reinterpret_cast<QRgb*>(picture.scanLine(y));
                for(int x=0;x<width;++x){
                    int Y=298*(int(data[y*width+x])-16);
                    int off=uvPlane+(y/2)*width+(x/2)*2;
                    int u=data[off]-128,v=data[off+1]-128;
                    row[x]=qRgb(c((Y+459*v+128)>>8),c((Y-55*u-136*v+128)>>8),c((Y+541*u+128)>>8));
                }
            }
            MF_OK(buffer->Unlock());
            QDir dir(folder);dir.mkpath(".");
            picture.save(dir.filePath(QString("frame-%1.png").arg(count)));
        }
        count++;
    }
    std::printf("Decoded %d frames, %ux%u; last timestamp: %.2f seconds\n",count,w,h,last/1.e7);
    if(count<1 || std::abs(last-frameTicks*(count-1))>500)qFatal("Invalid frame timeline");
    ComPtr<IMFSourceReader> audioReader;
    MF_OK(MFCreateSourceReaderFromURL(path.toStdWString().c_str(),nullptr,audioReader.GetAddressOf()));
    constexpr DWORD index=MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    ComPtr<IMFMediaType> pcm;
    MF_OK(MFCreateMediaType(pcm.GetAddressOf()));
    MF_OK(pcm->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio));
    MF_OK(pcm->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM));
    MF_OK(pcm->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));
    MF_OK(audioReader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));
    MF_OK(audioReader->SetStreamSelection(index,TRUE));
    MF_OK(audioReader->SetCurrentMediaType(index,nullptr,pcm.Get()));
    LONGLONG bytes=0;int peak=0;double energy=0;
    for(;;){
        DWORD flags=0;LONGLONG time=0;ComPtr<IMFSample> s;
        MF_OK(audioReader->ReadSample(index,0,nullptr,&flags,&time,s.GetAddressOf()));
        if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
        if(!s)continue;
        ComPtr<IMFMediaBuffer> b;MF_OK(s->ConvertToContiguousBuffer(b.GetAddressOf()));
        BYTE* src=nullptr;DWORD len=0;MF_OK(b->Lock(&src,nullptr,&len));
        auto* data=reinterpret_cast<const short*>(src);
        for(DWORD j=0;j<len/2;j++){int v=std::abs(int(data[j]));peak=std::max(peak,v);energy+=v*v;}
        bytes+=len;MF_OK(b->Unlock());
    }
    double sec=bytes/192000.,rms=std::sqrt(energy/std::max(1LL,bytes/2));
    std::printf("Decoded audio %.3f s, RMS %.2f, peak %d\n",sec,rms,peak);
    if(std::abs(sec-double(count)/fps)>.25||peak<500||rms<90)qFatal("Missing or unsynchronised audio.");

}
} // namespace
namespace post {
struct Reel{
    using A=Action;
    using O=Op;
    using M=Overlay;
    Window game{""};
    QImage canvas{width,height,QImage::Format_RGB32};
    Encoder writer;
    QPointF pointer{942,286};
    bool held=false;
    int flash=0;
    explicit Reel(const QString &path):writer(path){
        game.resize(width,height);
        game.ticker.stop();
        game.audio=std::make_unique<Soundscape>(false);
        if(!game.audio->tracksReady())qFatal("Missing soundtrack");
        game.musicVolume=8;game.syncAudio();
        game.show();
        QApplication::processEvents();
    }
    void frame(){
        game.clock+=1000/fps;
        game.pulse(1000/fps);
        QPainter p(&canvas);
        p.setClipRect(0,0,width,height);
        game.render(p);
        p.translate(pointer);
        if(flash>0) {
            double a=flash/9.;
            paint::dot(p,{0,0},27-15*a,QColor(255,220,98,int(86*a)),QColor(255,210,88,int(240*a)),3.);
            --flash;
        }
        p.setBrush(held?paint::gold:paint::white);
        p.setPen(QPen(paint::dark,2.4,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPolygon(QPolygonF{{0,0},{4,27},{10,20},{16,31},{22,28},{16,17},{26,16}});
        p.end();writer.writeAudio(*game.audio);writer.write(canvas);
    }
    void wait(int frames){while(frames-->0)frame();}
    void send(QEvent::Type type,QPointF pt){
        pointer=pt;
        QMouseEvent event(type,pt,pt,type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
            held?Qt::LeftButton:Qt::NoButton,Qt::NoModifier);
        QApplication::sendEvent(&game,&event);
    }
    void glide(QPointF destination,int frames){
        QPointF a=pointer;
        for(int i=1;i<=frames;i++){
            double t=paint::ease(double(i)/frames);
            send(QEvent::MouseMove,a+(destination-a)*t+QPointF(0,-24*t*(1-t)));
            frame();
        }
    }
    QPointF locate(A a,int id){
        for(auto &h:game.hits)if(h.action==a && h.id==id) {
            auto v=h.box.center();
            if(a==A::Edge||a==A::Close){
                // Prefer the edge badge and the large dialog footer.
                for(auto it=game.hits.rbegin();it!=game.hits.rend();++it)
                    if(it->action==a && it->id==id)return it->box.center();
            }
            return v;
        }
        qFatal("No such game action: %d, id %d",int(a),id);
    }
    void click(A a,int id=0,int n=9){
        auto v=locate(a,id);
        glide(v,n);
        held=true;flash=9;send(QEvent::MouseButtonPress,v);wait(3);
        held=false;send(QEvent::MouseButtonRelease,v);wait(4);
    }
    void drag(O op,int row){
        auto v=locate(A::Add,int(op));
        glide(v,9);
        held=true;flash=9;send(QEvent::MouseButtonPress,v);wait(3);
        glide({1371.,double(layout::first+layout::pitch*row+19)},15);
        if(!game.dragging)qFatal("Expected a card drag");
        held=false;send(QEvent::MouseButtonRelease,pointer);wait(6);
    }

    void complete(bool literal=true){
        if(literal&&game.script()!=game.level().example)qFatal("Recorded solution changed.");
        click(A::Play);
        glide({914,756},11);
        int watchdog=800;
        while(game.overlay!=M::Done&&--watchdog)frame();
        if(!game.verdict.passed||watchdog<=0)qFatal("Recording failed to solve the level.");
        wait(40);
    }
    void choose(Puzzle puzzle){
        int m=0;while(m<int(levels().size())&&levels()[m].puzzle!=puzzle)++m;
        if(m==int(levels().size()))qFatal("No mission.");
        click(A::Book);wait(12);
        if(game.bookTab==0)click(A::SwitchTab,1);
        click(A::Station,levels()[m].chapter,15);wait(15);
        click(A::Choose,m,13);glide({912,492},12);wait(21);
    }
    // A second cut follows one real dispatch, one counterexample and the
    // nine experimental desks. Like the longer tour it uses normal clicks.
    void nightShift(){
        using K=yard::Kind;using T=yard::Tool;
        auto park=[&](int time){glide({942,699},9);wait(time);};
        auto expect=[&](M mode){
            if(game.overlay!=mode)qFatal("New shift: expected screen %d, got %d",int(mode),int(game.overlay));
        };
        auto yard=[&](K kind){
            click(A::YardTab,int(kind),7);click(A::YardMove,int(T::Demo),9);wait(12);
        };
        auto move=[&](T tool,int delay=9){
            click(A::YardMove,int(tool),8);wait(delay);
            if(!game.yardView.error.isEmpty())qFatal("Yard operation failed");
        };
        wait(49);click(A::Orders,6);click(A::SelectOrder,7);park(54);
        click(A::Leg,0);wait(22);
        for(int i:{2,0,4,6}){
            click(A::Edge,i,7);click(A::Add,int(O::Add),7);
        }
        click(A::Fast);expect(M::Done);park(47);
        click(A::Next);expect(M::None);wait(20);
        click(A::Hint);click(A::Reveal,1);click(A::Reveal,2);click(A::Answer);wait(21);
        click(A::Fast);expect(M::Done);park(54);
        click(A::Next);wait(28);click(A::Fast);expect(M::Failed);park(40);
        click(A::Retry);click(A::Delete,3);click(A::Edge,5);click(A::Add,int(O::Add));
        click(A::Play);glide({912,762},9);
        for(int left=250;game.overlay==M::None&&left>0;--left)frame();
        expect(M::Done);wait(123);
        if(game.stamped()!=1)qFatal("Dispatch incomplete");
        click(A::Orders);click(A::Title);expect(M::Title);wait(17);
        click(A::ToLab,2);click(A::Station,12);wait(14);click(A::Choose,baseIndex(Puzzle::Balance));
        wait(23);click(A::Add,int(O::Extract));click(A::Clinic);park(50);expect(M::Clinic);
        click(A::TraceDrill,3);expect(M::Log);park(47);
        click(A::SeekStep,1);park(28);click(A::Proof);park(35);click(A::Close);
        click(A::BackMenu);click(A::Title);expect(M::Title);
        click(A::Yard,7);expect(M::Yard);
        yard(K::Stack);move(T::Turn);move(T::Take);
        yard(K::Queue);move(T::Shuffle,19);
        yard(K::Chain);click(A::YardPick,3);move(T::MoveFirst);move(T::Reverse,21);
        yard(K::Telegraph);for(int i=0;i<4;++i)move(T::Tick,5);move(T::Run,18);
        yard(K::Heap);move(T::Build);move(T::PopMax,14);
        yard(K::Rail);move(T::Roads,12);
        click(A::YardPick,0);click(A::YardPick,4);move(T::Shortest,22);
        yard(K::Hash);click(A::YardPick,14);move(T::Discard);
        click(A::YardPick,28);move(T::Find,17);move(T::Stride,23);
        yard(K::Archive);move(T::Store,21);click(A::YardPick,4);
        click(A::YardDial,1);move(T::Range,16);
        yard(K::Tree);move(T::DeleteNode);move(T::Scan,16);
        click(A::YardPick,10);move(T::RotateLeft,18);
        click(A::YardPick,18);move(T::Paint,21);
        click(A::YardPlay);park(132);
        auto& tree=game.experiments.current().board.tree;
        if(game.yardView.playing||tree.root!=15||!tree.audit(tree.keys()).isEmpty())qFatal("Replay differs");
        click(A::Close);expect(M::Title);glide({922,847},18);wait(47);writer.finish();
    }
    void record(){
        wait(59);click(A::Start,0,14);wait(76);
        click(A::Forward,0,13);wait(63);
        click(A::Forward);wait(41);
        click(A::Copy);wait(11);
        drag(O::Jump,2);wait(11);
        click(A::Compare);glide({847,483},8);wait(49);
        if(game.trials[0].count>=game.trials[1].count||game.trials[1].count!=6)
            qFatal("Unexpected comparison results.");
        click(A::Close);wait(9);
        click(A::Speed);click(A::Speed,0,2);complete();
        click(A::Next);wait(18);
        choose(Puzzle::Pairs);
        drag(O::Out,3);
        click(A::Add,int(O::Pop));
        click(A::Add,int(O::Out));
        drag(O::Jump,6);
        click(A::Step);wait(13);click(A::Step,0,3);wait(14);
        click(A::Back);wait(14);complete();
        click(A::Continue);click(A::Log);wait(26);
        click(A::PrevPage);wait(20);
        click(A::SeekStep,10);
        if(game.state.steps!=10||game.resolved)qFatal("Recording lost the history cursor");
        wait(25);click(A::Fast);wait(20);
        if(game.overlay!=M::Done||!game.verdict.passed)qFatal("Playback after seeking failed.");
        click(A::Continue);click(A::Packet);
        for(auto key:{Qt::Key_1,Qt::Key_0,Qt::Key_2,Qt::Key_4}){
            QKeyEvent press(QEvent::KeyPress,key,Qt::NoModifier),release(QEvent::KeyRelease,key,Qt::NoModifier);
            QApplication::sendEvent(&game,&press);QApplication::sendEvent(&game,&release);
            wait(6);
        }
        if(game.packetPreview.code!=1024)qFatal("Wrong express order");
        wait(27);click(A::PacketLoad);wait(22);click(A::Fast);wait(34);
        if(game.overlay!=M::Done||game.record().delivered!=1024)qFatal("Express program failed.");
        click(A::Continue);choose(Puzzle::Routes);
        for(int k:{2,0,4,6}){
            click(A::Edge,k,11);click(A::Add,int(O::Add),10);
        }
        complete();click(A::Continue);
        choose(Puzzle::Huffman);
        drag(O::LightTree,0);click(A::Add,int(O::LightTree));
        click(A::Add,int(O::Bind));drag(O::Jump,3);
        complete();click(A::Continue);choose(Puzzle::Erase);
        for(auto c:game.level().example){
            click(A::Node,c.arg,12);
            click(A::Add,int(c.op),11);
        }
        // Use 1x for a clear view of the transplant and rotation.
        for(int i=0;i<3;i++)click(A::Speed,0,i?1:8);
        for(int i=0;i<3;i++){
            click(A::Step,0,i?3:11);
            wait(i==0?30:i==1?44:26);
            if(i==0){
                click(A::Proof);glide({964,430},9);wait(52);
                click(A::Close);wait(13);
            }
        }
        if(game.overlay!=M::Done||!game.verdict.passed||game.state.tree.root!=15)qFatal("Tree was not repaired");
        wait(31);
        click(A::Continue);click(A::Proof);glide({941,446},10);wait(49);
        click(A::Close);glide({938,760},16);wait(36);
        click(A::BackMenu);click(A::Title);glide({886,841},21);
        if(game.overlay!=M::Title)qFatal("Recording did not return to title.");
        wait(67);
        writer.finish();
    }

};
}
int main(int argc,char **argv){
    QApplication app(argc,argv);
    if(argc<2)return 1;
    if(app.platformName()=="offscreen"){
        const auto sys=qEnvironmentVariable("WINDIR")+"/Fonts/";
        for(auto f:{"msyh.ttc","msyhbd.ttc","consola.ttf","consolab.ttf"})
            QFontDatabase::addApplicationFont(sys+f);
    }
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    MF_OK(MFStartup(MF_VERSION));
    auto path=QDir::toNativeSeparators(QFileInfo(app.arguments().at(1)).absoluteFilePath());
    if(argc==2) {post::Reel tape(path);tape.record();}
    else if(app.arguments().at(2)=="--night"){post::Reel tape(path);tape.nightShift();}
    else inspect(path,app.arguments().at(2));
    MF_OK(MFShutdown());
    if(SUCCEEDED(com))CoUninitialize();
}
