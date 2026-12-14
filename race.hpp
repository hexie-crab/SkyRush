#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using std::vector;
using std::wstring;
constexpr float PI = 3.14159265f, TAU = 2 * PI, HALF = 13.0f, LIMIT = 10.95f;
constexpr int Racers = 8;
inline float clamp(float value, float low = 0, float high = 1) {
    return std::min(std::max(low,value),high);
}
inline float blend(float from, float to, float rate) { return from + (to-from)*rate; }
inline float smooth(float value) { value=clamp(value); return value*value*(3-2*value); }
inline float decay(float value,float delta) { return std::max(0.f,value-delta); }

struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec other) const { return {x+other.x,y+other.y,z+other.z}; }
    Vec operator-(Vec other) const { return {x-other.x,y-other.y,z-other.z}; }
    Vec operator-() const { return {-x,-y,-z}; }
    Vec operator*(float factor) const { return {x*factor,y*factor,z*factor}; }
    Vec& operator+=(Vec other) { return *this = *this+other; }
};
inline float dot(Vec first, Vec second) { return first.x*second.x+first.y*second.y+first.z*second.z; }
inline Vec cross(Vec first, Vec second) {
    return {first.y*second.z-first.z*second.y,first.z*second.x-first.x*second.z,first.x*second.y-first.y*second.x};
}
inline Vec unit(Vec vec) { return vec*(1.f/std::sqrt(.0000001f+dot(vec,vec))); }
inline Vec mix(Vec from, Vec to, float amount) { return from+(to-from)*amount; }
inline Vec color(unsigned hex) { return {((hex>>16)&255)/255.f,((hex>>8)&255)/255.f,(hex&255)/255.f}; }
constexpr Vec SkyUp={0,1,0};
struct Frame {
    Vec pos, side={1,0,0}, up=SkyUp, front={0,0,1};
    Vec at(float lateral=0,float height=0,float ahead=0) const {
        return pos+side*lateral+up*height+front*ahead;
    }
    Vec point(Vec local) const { return at(local.x,local.y,local.z); }
    void roll(float radians) {
        Vec old=side;
        side=old*cosf(radians)+up*sinf(radians);
        up=up*cosf(radians)-old*sinf(radians);
    }
    void yaw(float radians) {
        Vec old=front;
        front=old*cosf(radians)+side*sinf(radians);
        side=side*cosf(radians)-old*sinf(radians);
    }
    void pitch(float radians) {
        Vec old=front;
        front=old*cosf(radians)+up*sinf(radians);
        up=up*cosf(radians)-old*sinf(radians);
    }
};
struct Random {
    uint32_t seed;
    float number(float low=0,float high=1) {
        seed=seed*1664525u+1013904223u;
        return blend(low,high,(seed>>8)*(1.f/16777216));
    }
};
struct Pad { float dist,lane; bool jump; };
struct Road {
    vector<Frame> path;
    vector<Pad> pads;
    int theme=0,length=5400;
    float yaw(float dist) const {
        float phase=std::max(0.f,dist-135.f);
        float onset=smooth(phase/140);
        if (!theme) return onset*(.54f*sinf(phase*.0084f)+.32f*sinf(phase*.0036f)+.13f*sinf(phase*.016f));
        return onset*(-.51f*sinf(phase*.012f)-.3f*sinf(phase*.006f)+.21f*sinf(phase*.019f));
    }
    float curve(float dist) const { return (yaw(dist+2)-yaw(dist-2))*.25f; }
    float slope(float dist) const {
        return smooth((dist-55)/130)*(.118f*sinf(dist*.0102f+1)+.074f*sinf(dist*.024f+theme)+.07f*sinf(dist*.005f));
    }
    bool tunnel(float dist) const {
        if (theme) return (dist>=800 && dist<1100)||(dist>=2910 && dist<3260)||(dist>=5050 && dist<5410);
        return (dist>=1260 && dist<1560)||(dist>=3850 && dist<4160);
    }
    void build(int chosen) {
        theme=chosen; length=theme?6400:5400;
        path.clear(); pads.clear();
        Vec origin={0,0,-160};
        for(int meter=-160;meter<=length+1200;meter+=2) {
            Frame frame;
            frame.pos=origin; frame.yaw(yaw(meter)); frame.pitch(slope(meter));
            frame.roll(clamp(-curve(meter)*37,-.37f,.37f));
            path.push_back(frame);
            origin+=frame.front*2;
        }
        Random random{uint32_t(151+theme)};
        int index=0;
        for(int start=124;start<length-100;start+=int(random.number(135,199))) {
            float lane=index==0 ? 0.f : (int(random.number(0,3))-1)*7.f;
            bool jump=index%4==2 && !tunnel(start) && !tunnel(start+130);
            pads.push_back({float(start),lane,jump});
            ++index;
        }
    }
    Frame at(float dist) const {
        float coord=clamp(dist*.5f+80,0,float(path.size()-2));
        int index=int(coord);
        const Frame &first=path[index],&last=path[index+1];
        float factor=coord-index;
        return {mix(first.pos,last.pos,factor),mix(first.side,last.side,factor),mix(first.up,last.up,factor),mix(first.front,last.front,factor)};
    }
};

enum class Screen { Hangar, Countdown, Running, Paused, Result };
enum class Cue { None, Menu, Tick, Launch, Pad, Jump, Impact, Roll, Finish };
struct Control {
    float steering=0;
    bool thrust=false,brake=false,drift=false,nitro=false;
};
struct ShipSpec {
    const wchar_t *name,*feature;
    float cruise,power,grip;
    unsigned shell,paint;
};
constexpr ShipSpec ships[]={
    {L"白隼",L"均衡型",88,30,1.00f,0xE9F6FF,0xFF3923},
    {L"电鳐",L"操控型",85,34,1.25f,0x05EBC8,0x253053},
    {L"赤焰",L"极速型",93,27,.86f,0xFF4721,0xFFBA19}
};
constexpr const wchar_t *stages[]={L"落日港湾",L"极光冰峡"};
struct Craft {
    float dist=0,lane=0,speed=0,slide=0,steer=0,height=0,lift=0,roll=0,boost=0,thrust=0;
    float contact=0;
    int spin=0;
    bool flying=false;
};
struct Spark { Vec pos,vel; float ttl; };
struct Race {
    Road road;
    Screen screen=Screen::Hangar,was=Screen::Running;
    Cue cue=Cue::None;
    int model=0,mode=0,cam=0,selection=0;
    bool muted=false;
    std::array<Craft,Racers> craft{};
    float clock=0,elapsed=0,count=0,energy=72,drift=0,flash=0,shake=0,red=0,toastTime=0,peak=0;
    int position=8,jumps=0,rolls=0,boosts=0;
    bool slip=false,overdrive=false,drifting=false,record=false;
    wstring toast;
    float best[2][2]={};
    Random random{420};
    vector<Spark> sparks;

    void home() {
        screen=Screen::Hangar; selection=0; cue=Cue::Menu;
        sparks.clear(); craft={}; shake=red=flash=0;
        craft[0].dist=0;
    }
    void start() {
        screen=Screen::Countdown; selection=0; count=3; cue=Cue::Tick;
        elapsed=drift=flash=shake=red=toastTime=peak=0;
        position=mode?1:8; jumps=rolls=boosts=0; energy=72;
        slip=overdrive=drifting=record=false;
        craft={}; sparks.clear();
        for(int index=1;index<Racers;index++) {
            craft[index].dist=9+(index-1)/2*10+(index%2)*2;
            craft[index].lane=(index%2?1.f:-1.f)*(index%3==0?7.9f:4.4f);
        }
    }
    void pause() {
        if(screen==Screen::Paused) { screen=was; cue=Cue::Menu; }
        else if(screen==Screen::Running || screen==Screen::Countdown) {
            was=screen; screen=Screen::Paused; selection=0;
        }
    }
    void announce(const wchar_t *text,Cue sound,float duration=1.2f) {
        toast=text; toastTime=duration; cue=sound;
    }
    void flip() {
        Craft &pilot=craft[0];
        if(screen==Screen::Running && pilot.flying && !pilot.spin && pilot.lift>-4) {
            pilot.spin=pilot.steer<-.1f ? 1:-1; cue=Cue::Roll;
        }
    }
    void impact(float side,float force) {
        Craft &pilot=craft[0];
        Frame place=road.at(pilot.dist);
        for(int index=0;index<22;index++) {
            Vec velocity=place.side*(-side*random.number(0,10))+place.up*random.number(-2,12)+place.front*random.number(-25,35);
            sparks.push_back({place.at(pilot.lane+1.8f*side,pilot.height+.65f),velocity,random.number(.15f,.42f)});
        }
        shake=.26f*force; red=.33f*force; cue=Cue::Impact;
    }
    void ai(int index,float delta) {
        Craft &bot=craft[index];
        float gap=craft[0].dist-bot.dist;
        float desired=84.2f+index*2.55f+3.35f*sinf(elapsed*.84f+index)+clamp(gap*.048f,-6.f,10.f);
        if(bot.boost>0) desired+=21;
        desired-=fabsf(road.curve(bot.dist))*650;
        bot.speed+=clamp(desired-bot.speed,-delta*16,delta*(23+index*.9f));
        float target=6.8f*sinf(index*12.9f+bot.dist*.0107f)+1.5f*sinf(clock+index*2);
        for(auto &pad:road.pads) {
            if(pad.dist>bot.dist-6 && pad.dist<bot.dist+84 && (int(pad.dist)+index)%5==0) {
                target=pad.lane; break;
            }
        }
        for(int other=0;other<Racers;other++) if(other!=index) {
            float ahead=craft[other].dist-bot.dist,side=craft[other].lane-bot.lane;
            if(ahead>0 && ahead<13 && fabsf(side)<4.8f) target-=copysignf(5.f,side);
        }
        bot.slide=blend(bot.slide,clamp((target-bot.lane)*2.4f,-13,13),delta*6);
        bot.lane=clamp(bot.lane+bot.slide*delta,-LIMIT,LIMIT);
        bot.steer=bot.slide/22.f;
    }
    void physics(Control control,float delta) {
        Craft &pilot=craft[0];
        const ShipSpec &spec=ships[model];
        slip=false;
        for(int index=1;!mode && index<Racers;index++) {
            float gap=craft[index].dist-pilot.dist;
            if(gap>4 && gap<34 && fabsf(craft[index].lane-pilot.lane)<2.8f && pilot.speed>47) slip=true;
        }
        float turning=road.curve(pilot.dist);
        pilot.steer=blend(pilot.steer,control.steering,delta*12);
        drifting=control.drift && fabsf(pilot.steer)>.18f && pilot.speed>38 && !pilot.flying;
        if(drifting) drift=std::min(1.7f,drift+delta);
        if(!control.drift || pilot.flying || pilot.speed<32) {
            if(drift>.42f && !pilot.flying) {
                pilot.boost=std::max(pilot.boost,.25f+drift*.49f);
                energy=clamp(energy+drift*12,0,100);
                announce(L"漂移增压",Cue::Pad,.86f);
            }
            drift=0;
        }
        bool manual=control.nitro && !control.brake && energy>(overdrive?.05f:4.f);
        if(manual && !overdrive) { cue=Cue::Pad; flash=.12f; }
        energy=clamp(energy+delta*(manual?-26.f:((pilot.speed>20?1.7f:0)+(slip?12:0))),0,100);
        overdrive=manual;
        bool power=(manual || pilot.boost>0) && !control.brake;
        float target=spec.cruise+(power?36:0)+(slip?4:0)-(drifting?7:0);
        if(control.brake) pilot.speed=decay(pilot.speed,delta*49);
        else if(control.thrust || power) {
            pilot.speed+=clamp(target-pilot.speed,-delta*16,delta*(power?55:spec.power));
        } else pilot.speed=decay(pilot.speed,delta*13);
        float handling=spec.grip*(pilot.flying?.65f:1.f);
        float lateral=pilot.steer*(drifting?28.f:21.f)*clamp(pilot.speed*.04f);
        float centrifugal=turning*pilot.speed*pilot.speed*(drifting?.35f:.94f);
        pilot.slide+=delta*((lateral-pilot.slide)*(drifting?3.6f:4.6f)*handling-centrifugal);
        pilot.lane+=pilot.slide*delta;
        if(fabsf(pilot.lane)>LIMIT) {
            float side=copysignf(1,pilot.lane); pilot.lane=side*LIMIT;
            if(pilot.contact<=0 && pilot.speed>8) {
                impact(side,clamp(fabsf(pilot.slide)/11,.45f,1));
                pilot.speed*=.7f; pilot.contact=.5f; pilot.boost=0; drift=0;
            }
            pilot.slide=-side*std::max(5.2f,fabsf(pilot.slide)*.48f);
        }
        peak=std::max(peak,pilot.speed*3.6f);
    }
    void move(int index,float delta) {
        Craft &rider=craft[index];
        float old=rider.dist;
        rider.dist+=rider.speed*delta;
        rider.boost=decay(rider.boost,delta); rider.contact=decay(rider.contact,delta);
        rider.thrust=blend(rider.thrust,(rider.boost>0 || (index==0 && overdrive))?1.f:0.f,delta*7);
        if(rider.flying) {
            rider.lift-=delta*43; rider.height+=rider.lift*delta;
            if(rider.spin) rider.roll=clamp(rider.roll+delta*2.15f);
            if(rider.height<0) {
                rider.flying=false; rider.height=rider.lift=0;
                if(!index) {
                    shake=.14f;
                    if(rider.roll>=.99f) {
                        ++rolls; rider.boost=1.8f; energy=clamp(energy+30,0,100);
                        announce(L"空翻着陆   +30",Cue::Launch); flash=.16f;
                    } else announce(L"平稳着陆",Cue::Tick,.7f);
                }
                rider.spin=0; rider.roll=0;
            }
        }
        for(auto &pad:road.pads) {
            if(pad.dist<=old || pad.dist>rider.dist || rider.flying || fabsf(rider.lane-pad.lane)>3.65f) continue;
            rider.boost=pad.jump?1.4f:1.12f;
            if(pad.jump) { rider.flying=true; rider.lift=25; }
            if(!index) {
                energy=clamp(energy+15,0,100); flash=.16f;
                if(pad.jump) { ++jumps; announce(L"飞跃！  按空格翻滚",Cue::Jump); }
                else { ++boosts; announce(L"加速带   +15",Cue::Pad,.85f); }
            }
        }
    }
    void tick(Control control,float delta) {
        if(screen==Screen::Paused) return;
        clock+=delta;
        if(screen==Screen::Hangar || screen==Screen::Result) return;
        if(screen==Screen::Countdown) {
            int previous=int(ceilf(count)); count-=delta;
            if(count<=0) { screen=Screen::Running; count=0; cue=Cue::Launch; flash=.19f; }
            else if(int(ceilf(count))!=previous) cue=Cue::Tick;
            return;
        }
        elapsed+=delta; toastTime=decay(toastTime,delta); flash=decay(flash,delta);
        shake=decay(shake,delta); red=decay(red,delta);
        for(auto &spark:sparks) { spark.pos+=spark.vel*delta; spark.vel.y-=delta*16; spark.ttl-=delta; }
        sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](const Spark &spark){return spark.ttl<0;}),sparks.end());
        physics(control,delta); move(0,delta);
        Craft &pilot=craft[0];
        position=1;
        for(int index=1;!mode && index<Racers;index++) {
            Craft &bot=craft[index];
            ai(index,delta); move(index,delta);
            float side=pilot.lane-bot.lane;
            if(bot.dist>pilot.dist) ++position;
            if(fabsf(bot.dist-pilot.dist)<4.4f && fabsf(side)<3.35f && fabsf(pilot.height-bot.height)<1.5f && bot.contact<=0) {
                float direction=copysignf(1.f,side);
                bot.contact=.65f; bot.slide-=direction*9; pilot.slide+=direction*6;
                bot.lane=clamp(bot.lane-direction*(3.35f-fabsf(side)),-LIMIT,LIMIT);
                if(pilot.contact<=0) { impact(-direction,.27f); pilot.contact=.27f; }
            }
        }
        if(pilot.dist>=road.length) {
            screen=Screen::Result; selection=0; cue=Cue::Finish;
            float &previous=best[road.theme][mode];
            record=!previous || elapsed<previous;
            if(record) previous=elapsed;
            shake=red=flash=0;
        }
    }
};
