#pragma once
#include <QString>
#include <memory>

namespace post {
enum class Effect;
struct Soundscape{
    struct Impl;
    explicit Soundscape(bool device=true,const QString& folder=QString());
    ~Soundscape();
    Soundscape(const Soundscape&)=delete;
    Soundscape& operator=(const Soundscape&)=delete;
    void set(int track,int music,int effects,int ambience,bool moving,bool rain);
    void trigger(Effect);
    void render(short* pcm,int frames);
    bool tracksReady()const;
    bool connected()const;
private:
    std::unique_ptr<Impl> impl;
};
}
