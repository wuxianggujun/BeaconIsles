#pragma once
#include <tina/audio/miniaudio/MiniaudioDevice.hpp>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

namespace isles {
enum Cue { Breeze, Step, Push, Light, Star, Portal, Back, Select, Deny, Finish, Count };
class Sound {
    static constexpr int rate=24000;
    std::array<std::vector<float>,Cue::Count> pcm;
    std::optional<Tina::Audio::MiniaudioAudioBundle> output;
    bool silenced=false;
    Tina::Audio::AudioPcmClipView clip(Cue id) const {
        return {pcm[id].data(),pcm[id].size(),1,rate};
    }
    // Independently generated resonant partials, exponential release and short anti-click attack.
    void chime(Cue id,float freq,float onset,float length,float gain,float bend=0) {
        auto& data=pcm[id];
        int start=int(onset*rate), n=int(length*rate);
        data.resize(std::max(data.size(),size_t(start+n)));
        for(int i=0;i<n;i++) {
            float t=float(i)/rate, u=float(i)/n;
            float phase=6.2831853f*t*(freq+bend*u*.5f);
            float env=std::min(t*190,1.f)*std::exp(-5*u)*(1-u);
            data[start+i]+=gain*env*(std::sin(phase)+.21f*std::sin(phase*2.016f)+.075f*std::sin(phase*4.14f));
        }
    }
    void compose() {
        // A loop of soft wind, distant glass tones and a sparse original plucked motif.
        constexpr float beat=.625f;
        auto& wind=pcm[Breeze]; wind.resize(32*rate*5/8);
        unsigned seed=42789;
        float noise=0;
        for (size_t i=0;i<wind.size();i++) {
            seed=1664525u*seed+1013904223u;
            noise=noise*.967f+(float(seed>>8)/8388608.f-1.f)*.033f;
            float k=float(i)/wind.size();
            wind[i]=noise*(.09f+.04f*std::sin(k*31.416f))*std::min({k*20,1.f,(1-k)*20});
        }
        const float notes[]={196,293.66f,440,493.88f,587.33f,659.26f,880,987.77f};
        const int phrase[]={2,-1,4,5,-1,3,-1,1, 2,4,-1,6,-1,5,-1,-1, 3,-1,2,1,4,-1,3,-1, 2,5,-1,4,1,-1,-1,-1};
        for (int i=0;i<32;i++) {
            if (phrase[i]>=0) chime(Breeze,notes[phrase[i]],beat*i,2.35f,.049f);
            if (i%8==0) {
                float root=std::array{146.83f,110.f,98.f,130.81f}[i/8];
                chime(Breeze,root,beat*i,4.95f,.064f);
                chime(Breeze,root*1.5f,beat*(i+1),4.14f,.038f);
            }
        }
        chime(Step,154,0,.107f,.125f,-76); chime(Step,711,0,.048f,.04f);
        chime(Push,109,0,.23f,.21f,-47); chime(Push,280,.04f,.15f,.066f,-75);
        chime(Light,587,0,1,.19f); chime(Light,880,.092f,1.2f,.14f);
        chime(Star,988,0,.94f,.13f); chime(Star,1318,.078f,.81f,.126f);
        chime(Portal,275,0,.81f,.15f,712); chime(Portal,550,.045f,.61f,.09f,874);
        chime(Back,494,0,.3f,.14f,-380); chime(Select,659,0,.27f,.098f);
        chime(Deny,125,0,.19f,.12f,-45); chime(Deny,99,.07f,.21f,.077f);
        for(int i=0;i<5;i++) chime(Finish,notes[std::array{1,3,4,6,7}[i]],i*.118f,1.49f,.162f);
    }
public:
    void start(bool muted) {
        auto dev=Tina::Audio::createMiniaudioAudioBundle({.streamSlotCapacity=0},{.useNullBackend=false});
        if (!dev) return;
        output.emplace(std::move(*dev));
        compose();
        mute(muted);
        auto voice=output->engine.playPcm(clip(Breeze),{.loopMode=Tina::Audio::AudioLoopMode::Loop},Tina::Audio::AudioBusId::Music);
        if (!voice || !output->engine.pumpCompletions() || !output->device.start()) stop();
    }
    bool available() const { return output.has_value(); }
    void suspend() { if(output) output->device.stop(); }
    void resume() { if(output && !output->device.start()) stop(); }
    void mute(bool muted) {
        if (output && muted!=silenced && output->engine.setBusMuted(Tina::Audio::AudioBusId::Master,muted)) silenced=muted;
    }
    void play(Cue id) { if(output) (void)output->engine.playOneShotPcm(clip(id)); }
    void pump() { if(output) (void)output->engine.pumpCompletions(); }
    void stop() { if(output) { output->device.stop(); output->device.shutdown(); output->engine.shutdown(); output.reset(); } }
    ~Sound() { stop(); }
};
} // namespace isles
