#pragma once
#include <mmsystem.h>
#include "race.hpp"

struct Audio {
    static constexpr int rate=32000, frames=512,blocks=6;
    HWAVEOUT device=nullptr;
    WAVEHDR buffers[blocks]={};
    int16_t samples[blocks][frames]={};
    int next=0;
    Cue sound=Cue::None;
    float age=1,phase=0,rpm=0,boost=0,wind=0,gain=0,playing=0;
    float song[30]={};
    uint64_t cursor=0;
    Random random{3};
    void init() {
        WAVEFORMATEX format={WAVE_FORMAT_PCM,1,rate,rate*2,2,16,0};
        if(waveOutOpen(&device,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) { device=nullptr; return; }
        for(int index=0;index<blocks;index++) {
            auto &header=buffers[index];
            header.lpData=(LPSTR)samples[index]; header.dwBufferLength=sizeof(samples[index]);
            if(waveOutPrepareHeader(device,&header,sizeof(header))!=MMSYSERR_NOERROR) { close(); return; }
        }
        for(int note=0;note<30;note++) song[note]=55*powf(2,note/12.f);
    }
    void close() {
        if(!device) return;
        waveOutReset(device);
        for(auto &header:buffers) if(header.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(device,&header,sizeof(header));
        waveOutClose(device); device=nullptr;
    }
    ~Audio(){ close(); }
    float tune(float noise) {
        constexpr int stepSize=3750;
        constexpr int roots[]={0,0,8,8,3,3,10,10};
        constexpr int melody[]={12,19,24,19,15,19,24,27,12,19,24,19,22,19,15,19};
        int index=int((cursor/stepSize)%128);
        int root=roots[index/16];
        float tick=float(cursor%stepSize)/rate;
        float beat=tick+(index%4)*(float(stepSize)/rate);
        float bassTime=tick+(index%2)*(float(stepSize)/rate);
        float note=song[root]*TAU*bassTime;
        float synth=.095f*(sinf(note)+.42f*sinf(2*note)+.24f*sinf(3*note))*sinf(PI*bassTime*rate/(stepSize*2));
        float kick=.22f*sinf(TAU*47*beat+9.8f*(1-expf(-45*beat)))*expf(-14*beat);
        float snare=index%8>=4?.11f*noise*expf(-21*beat):0;
        float hat=(index%4==2?.08f:.03f)*noise*expf(-82*tick);
        float lead=song[melody[index%16]]*TAU*tick*2;
        float bell=(sinf(lead)+.32f*sinf(lead*2.004f))*.038f*sinf(PI*tick*rate/stepSize);
        float measure=(index%16)*(float(stepSize)/rate)+tick;
        float chord=TAU*measure;
        float pad=.023f*(sinf(chord*song[root+12])+sinf(chord*song[root+19])+sinf(chord*song[root+24-12]*2.006f));
        ++cursor;
        return synth+kick+hat+snare+bell+pad*sinf(PI*measure*rate/(stepSize*16));
    }
    float cue(float noise) {
        if(age>=1) return 0;
        age+=1.f/rate;
        float time=age*TAU;
        switch(sound) {
            case Cue::Menu: return sinf(time*657)*.11f*expf(-42*age);
            case Cue::Tick: return sinf(time*495)*.19f*expf(-15*age);
            case Cue::Launch: return (.17f*sinf(time*990)+.09f*sinf(time*1485))*expf(-5*age);
            case Cue::Pad: return (.16f*wind+.109f*sinf(time*(209+age*805)))*expf(-5*age);
            case Cue::Jump: return (.15f*sinf(time*(140+age*442))+.2f*wind)*expf(-3*age);
            case Cue::Roll: return .14f*sinf(time*340+15*sinf(time*3))*expf(-5*age);
            case Cue::Impact: return (.34f*noise+.33f*sinf(time*72))*expf(-16*age);
            case Cue::Finish: return .113f*(sinf(time*440)+sinf(time*554.37f)+sinf(time*659.25f)+sinf(time*880))*expf(-2.8f*age);
            default: return 0;
        }
    }
    void pump(Race &game,bool active) {
        if(game.cue!=Cue::None) {
            sound=game.cue; game.cue=Cue::None; age=0;
            if(sound==Cue::Launch && game.elapsed<.05f) cursor=0;
        }
        if(!device) return;
        float audible=!game.muted && active?1.f:0.f;
        bool racing=game.screen==Screen::Running;
        for(int block=0;block<blocks;block++) {
            WAVEHDR &header=buffers[next];
            if(header.dwFlags&WHDR_INQUEUE) break;
            for(int sample=0;sample<frames;sample++) {
                float noise=random.number(-1,1);
                gain=blend(gain,audible,.006f); playing=blend(playing,racing?1.f:0.f,.002f);
                rpm=blend(rpm,game.craft[0].speed/125,.0018f);
                boost=blend(boost,game.craft[0].thrust,.001f);
                wind=blend(wind,noise,.14f);
                phase+=(53+rpm*135+boost*36)*TAU/rate;
                if(phase>TAU) phase-=TAU;
                float engine=(.043f*sinf(phase)+.021f*sinf(phase*3)+.013f*sinf(phase*7))*(.32f+.68f*rpm);
                engine+=wind*(.14f*rpm+.22f*boost)+(game.drifting?.031f*noise:0);
                float music=playing>.003f?tune(noise):0;
                float signal=(playing*(engine+music*.76f)+cue(noise))*gain;
                samples[next][sample]=int16_t(clamp(signal,-1,1)*22500);
            }
            if(waveOutWrite(device,&header,sizeof(header))!=MMSYSERR_NOERROR) break;
            next=(next+1)%blocks;
        }
    }
};
