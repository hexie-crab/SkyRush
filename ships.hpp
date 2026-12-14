#pragma once
#include "world.hpp"

struct Camera : Frame {
    float lens=1.5f;
    void aim(Vec target,Vec vert) {
        front=unit(target-pos); side=unit(cross(vert,front)); up=unit(cross(front,side));
    }
    void follow(const Race &game) {
        const Craft &pilot=game.craft[0];
        float time=game.clock;
        if(game.screen==Screen::Hangar) {
            pos={-.5f+.92f*sinf(time*.24f),3.22f+.29f*cosf(time*.35f),-9.45f+.37f*sinf(time*.3f)};
            aim({-3.05f,2.02f,0},SkyUp); lens=1.98f;
            return;
        }
        bool closeView=game.cam==1;
        float speed=pilot.speed/125,fast=pilot.thrust;
        float retreat=closeView?7.12f:9.55f;
        Frame base=game.road.at(pilot.dist),back=game.road.at(pilot.dist-retreat);
        float extra=pilot.height*.8f;
        float vibrate=game.shake*.45f+fast*.018f;
        pos=back.at(pilot.lane*.94f-pilot.steer*.42f+sinf(time*101)*vibrate,
                    (closeView?2.69f:4.07f)+extra+cosf(time*127)*vibrate,-fast*.75f);
        if(game.screen==Screen::Countdown && game.count>1) {
            float intro=smooth((game.count-1)*.5f);
            pos+=base.side*(intro*-4.8f)+base.up*(-1.83f*intro)+base.front*(intro*4.8f);
        }
        Vec focus=base.at(pilot.lane,1.03f+extra,0);
        float distance=std::sqrt(dot(focus-pos,focus-pos));
        Vec aimPoint=focus+base.up*(distance*(closeView?.158f:.206f))+base.side*(pilot.steer*.27f);
        aim(aimPoint,unit(mix(SkyUp,base.up,.67f)));
        roll(-pilot.steer*.034f);
        lens=(closeView?1.66f:1.69f)-speed*.19f-fast*.176f;
    }
};

struct Fleet : Mesh {
    struct Rib { float forward,center,high,width,rise; };
    using Octagon=std::array<Vec,8>;
    Octagon section(const Frame &base,Rib rib) {
        constexpr float widths[]={-.58f,.58f,1,1,.56f,-.56f,-1,-1};
        constexpr float rises[]={1,1,.38f,-.46f,-1,-1,-.46f,.38f};
        Octagon result;
        for(int edge=0;edge<8;edge++)
            result[edge]=base.at(rib.center+widths[edge]*rib.width,rib.high+rises[edge]*rib.rise,rib.forward);
        return result;
    }
    void loft(const Frame &base,std::initializer_list<Rib> ribs,Vec paint,float type=Enamel) {
        Octagon before{};
        for(auto iter=ribs.begin();iter!=ribs.end();++iter) {
            Octagon after=section(base,*iter);
            for(int edge=0;edge<8;edge++) {
                int adjacent=(edge+1)%8;
                if(iter!=ribs.begin()) {
                    Vec shade=edge>=3 && edge<=5?paint*.56f:paint;
                    quad(before[edge],before[adjacent],after[adjacent],after[edge],shade,type);
                }
                if(iter==ribs.begin() || iter+1==ribs.end()) {
                    triangle(after[edge],after[adjacent],base.at(iter->center,iter->high,iter->forward),paint*.73f,type);
                }
            }
            before=after;
        }
    }
    void wing(const Frame &base,Vec first,Vec second,Vec third,Vec last,float thick,Vec paint) {
        Vec down=base.up*thick;
        first=base.point(first); second=base.point(second); third=base.point(third); last=base.point(last);
        quad(first,second,third,last,paint,Enamel);
        quad(first-down,last-down,third-down,second-down,Steel);
        quad(first,first-down,second-down,second,paint*.6f,Enamel);
        quad(second,second-down,third-down,third,paint*.7f,Enamel);
        quad(third,third-down,last-down,last,paint*.58f,Enamel);
    }
    void engine(const Frame &base,float lane,float height,float ahead,float size,Vec neon,float plume) {
        Frame center=base; center.pos=base.at(lane,height,ahead);
        for(int edge=0;edge<12;edge++) {
            float angle=edge*TAU/12,other=(edge+1)*TAU/12;
            Vec ray=(base.side*cosf(angle)+base.up*sinf(angle))*size;
            Vec next=(base.side*cosf(other)+base.up*sinf(other))*size;
            Vec behind=center.at(0,0,-.15f);
            quad(center.pos+ray*1.13f,center.pos+next*1.13f,behind+next,behind+ray,edge%2?Steel:Ink,Enamel);
            triangle(behind,behind+ray,behind+next,neon*1.38f,Light);
            triangle(behind-base.front*.02f,behind+ray*.63f-base.front*.02f,behind+next*.63f-base.front*.02f,{2,3,4},Light);
        }
        ring(center,size*1.12f,.042f,neon,1,12);
        if(plume>.08f) {
            for(Vec axis:{base.side,base.up}) {
                Vec width=axis*(size*.91f),tip=center.at(0,0,-plume);
                quad(center.pos-width,center.pos+width,tip+width*.056f,tip-width*.056f,neon,Jet);
            }
        }
    }
    void ship(const Race &game,int index) {
        const Craft &rider=game.craft[index];
        float time=game.clock+index;
        bool hangar=game.screen==Screen::Hangar;
        int model=index?index%3:game.model;
        float span=model==1?1.18f:(model==2?.91f:1.f);
        const unsigned palette[]={0,0xffbc16,0x17ee8c,0xfd3d8a,0x7357fa,0x249fff,0xff5918,0xc9f446};
        Vec shell=color(index?palette[index]:ships[model].shell);
        Vec accent=index?Snow:color(ships[model].paint);
        Vec lamp=index?mix(shell,Ice,.43f):(model==2?Gold:Ice);
        Frame base=game.road.at(rider.dist);
        base.pos=base.at(rider.lane,.032f);
        if(hangar) base.yaw(-.84f+.088f*sinf(time*.41f));
        float yaw=rider.steer*(game.drifting && !index?.36f:.087f)+rider.slide*.007f;
        base.yaw(yaw);
        float alpha=1-clamp(rider.height*.105f);
        quad(base.at(-2.46f,.017f,-3.4f),base.at(2.46f,.017f,-3.4f),base.at(2.46f,.017f,3.4f),base.at(-2.46f,.017f,3.4f),{alpha,0,0},Shadow);
        base.pos=base.at(0,.94f+rider.height+.06f*sinf(time*3.4f));
        base.roll(-rider.steer*.254f+rider.spin*smooth(rider.roll)*TAU+.014f*sinf(time*2.25f));
        base.pitch(rider.lift*.005f+.014f*cosf(time*2));
        float stretch=1+(model==2?.16f:0);
        loft(base,{{-2.4f,0,.06f,.67f,.39f},{-1.48f,0,.02f,.91f,.6f},{.56f,0,.005f,.78f,.49f},{2.76f*stretch,0,-.08f,.37f,.22f},{3.53f*stretch,0,-.06f,.09f,.055f}},shell);
        loft(base,{{-2.49f,0,-.18f,.73f,.23f},{-.32f,0,-.27f,1.07f,.32f},{2.72f,0,-.18f,.27f,.14f}},Ink);
        loft(base,{{-1.75f,0,.38f,.57f,.17f},{-.85f,0,.45f,.65f,.58f},{.17f,0,.44f,.604f,.62f},{1.43f,0,.3f,.46f,.16f},{1.85f,0,.19f,.24f,.05f}},Steel);
        loft(base,{{-1.54f,0,.48f,.55f,.18f},{-.81f,0,.55f,.615f,.53f},{.15f,0,.54f,.59f,.57f},{1.54f,0,.33f,.41f,.09f}},color(0x102442),Glass);
        quad(base.at(-.15f,.46f,1.49f),base.at(.15f,.46f,1.49f),base.at(.055f,.016f,3.52f*stretch),base.at(-.055f,.016f,3.52f*stretch),accent,Enamel);
        for(int slat=0;slat<4;slat++) block(base,base.at(0,.51f+.046f*slat,-2.21f+.149f*slat),.86f,.085f,.098f,Ink);
        block(base,base.at(0,.185f,-2.46f),1.37f,.11f,.09f,Fire,Light);
        engine(base,0,-.12f,-2.55f,.247f,lamp,.33f+rider.thrust*2.1f);
        for(float side:{-1.f,1.f}) {
            float outer=1.34f*side*span,tip=2.24f*side*span;
            wing(base,{side*.55f,.21f,-1.59f},{tip,.22f,-2.28f},{tip*.97f,.12f,-1.76f},{side*.52f,.03f,1.69f},.17f,shell);
            wing(base,{side*.61f,.12f,-1.83f},{tip,-.02f,-2.37f},{tip,.04f,-2.08f},{side*.75f,.02f,.35f},.1f,Steel);
            loft(base,{{-2.68f,outer,.035f,.41f,.42f},{-1.83f,outer,.025f,.523f,.53f},{-.18f,outer*.97f,-.04f,.47f,.38f},{2.39f,outer*.84f,-.135f,.18f,.22f},{2.82f,outer*.79f,-.08f,.04f,.055f}},shell);
            loft(base,{{-2.71f,outer,-.02f,.482f,.36f},{-1.56f,outer,-.15f,.525f,.334f},{1.77f,outer*.88f,-.18f,.27f,.16f}},Steel);
            quad(base.at(outer-.19f,.49f,-2.65f),base.at(outer+.19f,.49f,-2.65f),base.at(outer+.2f,.57f,-1.83f),base.at(outer-.2f,.57f,-1.83f),accent,Enamel);
            quad(base.at(outer-.2f,.57f,-1.83f),base.at(outer+.2f,.57f,-1.83f),base.at(outer*.97f+.15f,.355f,-.18f),base.at(outer*.97f-.15f,.355f,-.18f),accent,Enamel);
            quad(base.at(outer*.97f-.15f,.355f,-.18f),base.at(outer*.97f+.15f,.355f,-.18f),base.at(outer*.84f+.07f,.1f,2.39f),base.at(outer*.84f-.07f,.1f,2.39f),accent,Enamel);
            beam(base.at(outer+side*.501f,.088f,-1.94f),base.at(outer*.97f+side*.451f,.07f,-.12f),.073f,lamp,Light);
            beam(base.at(outer*.97f+side*.452f,.07f,-.12f),base.at(outer*.84f+side*.18f,-.07f,2.4f),.06f,lamp,Light);
            for(int slat=0;slat<5;slat++) {
                float ahead=-1.51f+slat*.198f;
                block(base,base.at(outer,.55f-slat*.027f,ahead),.36f,.036f,.116f,Ink);
            }
            Vec root={outer,.39f,-1.09f},rear={outer,.39f,-2.29f};
            Vec fin={outer+side*(model==1?.95f:.42f),model==1?.88f:1.46f,-2.84f};
            Vec peak={fin.x,fin.y,-2.41f};
            wing(base,root,rear,fin,peak,.054f,shell);
            Vec high=mix(fin,peak,.94f);
            for(float face:{-1.f,1.f}) {
                Vec shift=base.side*(face*.045f);
                quad(base.point(mix(root,peak,.42f))+shift,base.point(mix(rear,fin,.42f))+shift,base.point(fin)+shift,base.point(high)+shift,accent,Enamel);
            }
            beam(base.point(rear),base.point(fin),.08f,Fire,Light);
            beam(base.at(tip,.22f,-2.3f),base.at(tip*.97f,.12f,-1.74f),.075f,Fire,Light);
            float power=rider.speed/91.f;
            float plume=(.31f+power*.82f+rider.thrust*2.7f)*(1+.09f*sinf(time*53));
            engine(base,outer,.02f,-2.73f,.355f,lamp,plume);
            if(model==2) beam(base.at(0,.87f,-2.29f),base.at(outer,.87f,-2.29f),.15f,Ink);
            if(rider.speed>26) {
                Vec last=base.at(tip,.19f,-2.3f);
                for(int trail=1;trail<=10;trail++) {
                    float amount=trail*.1f,step=amount*(3.9f+3*power+5*rider.thrust);
                    Frame previous=game.road.at(rider.dist-2.3f-step);
                    Vec end=previous.at(rider.lane+tip-rider.slide*step*.01f,1.05f+rider.height-rider.lift*step*.008f);
                    float fade=1-amount;
                    Vec width=base.up*(.03f+.047f*fade);
                    quad(last-width,last+width,end+width*.84f,end-width*.84f,(game.drifting && !index?Gold:lamp)*(.35f+.85f*fade),Light);
                    last=end;
                }
            }
        }
    }
    void assemble(const Race &game,const Camera &view) {
        verts.clear();
        if(game.screen!=Screen::Hangar && !game.mode) for(int index=1;index<Racers;index++) {
            float gap=game.craft[index].dist-game.craft[0].dist;
            if(gap>-5.6f && gap<450) ship(game,index);
        }
        ship(game,0);
        for(auto &spark:game.sparks) {
            Vec spread=view.side*.046f;
            triangle(spark.pos-spread,spark.pos+spread,spark.pos-spark.vel*.036f,Gold,Light);
        }
    }
};
