#pragma once
#include "race.hpp"

enum Surface { Alloy, Asphalt, Windows, Light, Glass, Enamel, Turbo, Arrow, Canopy, Dark, Checker, Jet, Shadow, Livery };
struct Vertex { Vec pos,norm,tint; float type,u,v; };
constexpr Vec Ice={.12f,1.52f,2.38f},Fire={2.8f,.42f,.09f},Rose={2.2f,.12f,.72f},
              Gold={2.6f,1.35f,.06f},Steel={.135f,.19f,.29f},Ink={.047f,.065f,.12f},Snow={.79f,.84f,.94f};
struct Mesh {
    vector<Vertex> verts;
    void triangle(Vec first,Vec second,Vec last,Vec tint,float type=Alloy) {
        Vec norm=unit(cross(second-first,last-first));
        verts.push_back({first,norm,tint,type,0,0}); verts.push_back({second,norm,tint,type,1,0});
        verts.push_back({last,norm,tint,type,.5f,1});
    }
    void quad(Vec left,Vec right,Vec farRight,Vec farLeft,Vec tint,float type=Alloy,float wide=1,float high=1,float base=0) {
        Vec norm=unit(cross(right-left,farLeft-left));
        Vertex low={left,norm,tint,type,0,base},side={right,norm,tint,type,wide,base};
        Vertex highSide={farRight,norm,tint,type,wide,base+high},highLeft={farLeft,norm,tint,type,0,base+high};
        verts.push_back(low); verts.push_back(side); verts.push_back(highSide);
        verts.push_back(low); verts.push_back(highSide); verts.push_back(highLeft);
    }
    void block(const Frame &basis,Vec center,float width,float height,float depth,Vec tint,float type=Alloy) {
        Vec side=basis.side*(width*.5f),up=basis.up*(height*.5f),front=basis.front*(depth*.5f);
        Vec nearLeft=center-side-front,nearRight=center+side-front,farLeft=center-side+front,farRight=center+side+front;
        quad(nearLeft-up,nearRight-up,nearRight+up,nearLeft+up,tint,type,width,height);
        quad(nearRight-up,farRight-up,farRight+up,nearRight+up,tint,type,depth,height);
        quad(farLeft-up,nearLeft-up,nearLeft+up,farLeft+up,tint,type,depth,height);
        quad(farRight-up,farLeft-up,farLeft+up,farRight+up,tint,type,width,height);
        quad(nearLeft+up,nearRight+up,farRight+up,farLeft+up,tint,type==Windows?float(Alloy):type);
        quad(farLeft-up,farRight-up,nearRight-up,nearLeft-up,tint,type==Windows?float(Alloy):type);
    }
    void beam(Vec start,Vec end,float width,Vec tint,float type=Alloy,float thickness=0) {
        Frame basis;
        basis.front=unit(end-start);
        basis.side=unit(cross(fabsf(basis.front.y)>.96f?Vec{0,0,1}:SkyUp,basis.front));
        basis.up=cross(basis.front,basis.side);
        block(basis,(start+end)*.5f,width,thickness?thickness:width,sqrtf(dot(end-start,end-start)),tint,type);
    }
    void ribbon(const Frame &from,const Frame &to,float left,float bottom,float right,float top,Vec tint,float type=Alloy) {
        quad(from.at(left,bottom),from.at(right,top),to.at(right,top),to.at(left,bottom),tint,type);
    }
    void ring(Frame basis,float radius,float width,Vec tint,float fraction=1.f,int slices=32) {
        for(int index=0;index<slices;index++) {
            float angle=TAU*fraction*index/slices;
            float end=TAU*fraction*(index+1)/slices;
            Vec radial=basis.side*cosf(angle)+basis.up*sinf(angle);
            Vec next=basis.side*cosf(end)+basis.up*sinf(end);
            quad(basis.pos+radial*radius,basis.pos+radial*(radius+width),basis.pos+next*(radius+width),basis.pos+next*radius,tint,Light);
        }
    }
};

struct City : Mesh {
    vector<unsigned> chunks;
    Vec mainLight,secondLight;
    Random random{123};
    void skyline(const Road &road,int meter,float side) {
        if(meter>-80 && meter<180 && side>0 && meter%60!=0) return;
        Frame spot=road.at(meter);
        float size=random.number(9,29),offset=random.number(36,143)+size*.55f;
        Vec center=spot.pos+unit(Vec{spot.side.x,0,spot.side.z})*side*offset;
        for(float scan=meter-235;scan<meter+240;scan+=13) {
            Vec diff=road.at(scan).pos-center;
            if(diff.x*diff.x+diff.z*diff.z<(size*.8f+21)*(size*.8f+21)) return;
        }
        float cap=random.number(-9,74)*(offset/100+.24f);
        if(road.theme && (meter/20)%3!=1) {
            Frame basis; basis.pos=center;
            basis.yaw(random.number(0,3));
            basis.roll(random.number(-.32f,.32f));
            float reach=random.number(15,85),width=size*1.3f;
            for(int wall=0;wall<7;wall++) {
                float angle=wall*TAU/7,next=(wall+1)*TAU/7;
                Vec first=basis.at(cosf(angle)*width,0,sinf(angle)*width);
                Vec second=basis.at(cosf(next)*width,0,sinf(next)*width);
                Vec tip=basis.at(2,reach,6);
                Vec cliff=mix(color(0x123265),color(0x76C2ED),random.number(.07f,.68f));
                Vec snowLeft=mix(first,tip,.66f+.075f*cosf(3*angle)),snowRight=mix(second,tip,.66f+.075f*cosf(3*next));
                quad(first,second,snowRight,snowLeft,cliff);
                quad(first,second,second-SkyUp*155,first-SkyUp*155,cliff*.82f);
                triangle(snowLeft,snowRight,tip,Snow);
            }
            return;
        }
        Frame basis; basis.pos={center.x,spot.pos.y+cap,center.z}; basis.yaw(random.number(-.36f,.36f));
        Vec stone=mix(color(0x141733),color(0x375078),random.number());
        Vec neon=random.number()>.48f ? mainLight:secondLight;
        float depth=size*random.number(.71f,1.28f);
        block(basis,basis.at(0,-96),size,192,depth,stone,Windows);
        int style=int(random.number(0,4));
        if(style==1 || style==3) {
            block(basis,basis.at(0,6),size*.72f,12,depth*.74f,stone,Windows);
            block(basis,basis.at(0,12),size*.72f,.65f,depth*.74f,neon,Light);
            block(basis,basis.at(0,19),.52f,14,.52f,Steel);
            block(basis,basis.at(0,26),.9f,1,.9f,Fire,Light);
        }
        block(basis,basis.at(0,-.8f),size+.22f,.56f,depth+.22f,neon*.82f,Light);
        if(style==0) {
            for(int band=0;band<3;band++) block(basis,basis.at(0,-4-band*2),size+.15f,.35f,depth+.15f,neon*.6f,Light);
        } else {
            for(float edge:{-1.f,1.f}) block(basis,basis.at(size*.47f*edge,-21,-depth*.502f),.44f,42,.18f,neon*.67f,Light);
        }
    }
    void gate(const Frame &base,bool finish,bool start) {
        Vec lamp=finish?Gold:mainLight;
        for(float side:{-1.f,1.f}) {
            Vec bottom=base.at(side*14,-2),bend=base.at(side*14,8),upper=base.at(side*10.2f,12);
            beam(bottom,bend,1.4f,Steel); beam(bend,upper,1.38f,Steel);
            beam(base.at(side*13.2f,0,-.72f),base.at(side*13.2f,7.9f,-.72f),.23f,lamp,Light);
            beam(base.at(side*13.2f,7.9f,-.72f),base.at(side*9.8f,11.5f,-.72f),.23f,lamp,Light);
            for(int index=0;index<3;index++) {
                float lane=side*(8.5f-index*1.2f);
                beam(base.at(lane,11.65f,-1.3f),base.at(lane-side*.66f,12.85f,-1.3f),.4f,lamp,Light);
            }
        }
        block(base,base.at(0,12.25f),21,1.68f,2.3f,Ink);
        block(base,base.at(0,11.35f),21,.18f,2.4f,lamp,Light);
        if(finish || start) {
            quad(base.at(-5,11.57f,-1.2f),base.at(5,11.57f,-1.2f),base.at(5,12.97f,-1.2f),base.at(-5,12.97f,-1.2f),Snow,Checker,12,2);
            quad(base.at(-13,.04f,-1.5f),base.at(13,.04f,-1.5f),base.at(13,.04f,1.5f),base.at(-13,.04f,1.5f),Snow,Checker,26,3);
        } else block(base,base.at(0,12.23f,-1.2f),9,.22f,.23f,secondLight,Light);
    }
    void section(const Road &road,int meter) {
        Frame base=road.at(meter),next=road.at(meter+5);
        bool enclosed=road.tunnel(meter);
        Vec asphalt=enclosed?Vec{.68f,.69f,.86f}:Vec{1,1,1};
        quad(base.at(-HALF),base.at(HALF),next.at(HALF),next.at(-HALF),asphalt,Asphalt,26,5,float(meter));
        for(float side:{-1.f,1.f}) {
            float edge=side*HALF;
            ribbon(base,next,edge,0,edge,.92f,Steel);
            ribbon(base,next,edge,.92f,edge+side*.9f,1.1f,Snow);
            ribbon(base,next,side*12.96f,.51f,side*12.96f,.82f,mainLight,Light);
            ribbon(base,next,side*12.22f,.031f,side*12.48f,.031f,mainLight,Light);
            ribbon(base,next,edge+side*.9f,1.1f,edge+side*.9f,-1.4f,Ink);
            ribbon(base,next,edge+side*.9f,-1.4f,edge-side*1.3f,-2,mainLight*.8f,Light);
            if(meter%15==0) {
                block(base,base.at(side*13.49f,.66f),1.1f,1.46f,.61f,Steel);
                block(base,base.at(side*13.42f,1.36f),1.1f,.16f,.76f,secondLight,Light);
            }
            if(enclosed) {
                ribbon(base,next,side*14,0,side*14,7,Ink,Canopy);
                ribbon(base,next,side*14,7,side*9,12,Ink,Canopy);
                ribbon(base,next,side*9,12,0,12,Steel,Canopy);
                ribbon(base,next,side*13.95f,3.35f,side*13.95f,3.9f,secondLight,Light);
                ribbon(base,next,side*4,11.95f,side*4.42f,11.95f,mainLight,Light);
                if(meter%20==0) {
                    beam(base.at(side*13.77f,.8f),base.at(side*13.77f,6.8f),.47f,mainLight,Light);
                    beam(base.at(side*13.77f,6.8f),base.at(side*8.6f,11.6f),.47f,mainLight,Light);
                    beam(base.at(side*8.6f,11.6f),base.at(0,11.6f),.47f,mainLight,Light);
                }
            }
            float curve=road.curve(meter);
            if(meter%20==0 && curve*side<-.0034f) {
                Frame sign=base; sign.pos=base.at(side*14.3f,2.64f);
                sign.yaw(-side*.49f);
                quad(sign.at(-2.85f,-1.36f),sign.at(2.85f,-1.36f),sign.at(2.85f,1.36f),sign.at(-2.85f,1.36f),Gold,Arrow,side*3);
            }
            if(!enclosed && meter%20==0) skyline(road,meter,side);
            if(!enclosed && meter%80==0) {
                Vec lower=base.at(side*15.8f,-6),upper=base.at(side*17.9f,11);
                beam(lower,upper,.75f,Steel); beam(upper,base.at(side*13,12),.66f,Steel);
                beam(base.at(side*17.4f,10.62f),base.at(side*13,11.55f),.32f,Ice,Light);
            }
        }
        if(!enclosed && meter>=200 && meter%400==0 && meter<road.length-70) gate(base,false,false);
        if(meter==55 || meter==road.length) gate(base,meter==road.length,meter==55);
        if(meter%100==0 && meter>125 && !enclosed && meter%1200<320) {
            Frame hoop=base; hoop.pos=base.at(0,-1);
            ring(hoop,20,.65f,secondLight,.5f,24); ring(hoop,21,.22f,mainLight,.5f,24);
        }
        for(auto &pad:road.pads) if(pad.dist>=meter && pad.dist<meter+5) {
            for(int piece=0;piece<4;piece++) {
                Frame from=road.at(pad.dist-18+piece*5),to=road.at(pad.dist-13+piece*5);
                float lane=pad.lane;
                quad(from.at(lane-3.1f,.081f),from.at(lane+3.1f,.081f),to.at(lane+3.1f,.081f),to.at(lane-3.1f,.081f),pad.jump?Gold:Ice,Turbo,1,1,float(piece));
            }
            if(pad.jump) {
                Frame hoop=road.at(pad.dist+14); hoop.pos=hoop.at(pad.lane,.3f);
                ring(hoop,6.88f,.35f,Gold,.5f,26);
                ring(hoop,7.42f,.12f,Fire,.5f,26);
            }
        }
    }
    void generate(const Road &road) {
        mainLight=road.theme?Vec{.14f,2.25f,1.55f}:Ice;
        secondLight=road.theme?Vec{1.48f,.21f,2.52f}:Rose;
        random.seed=18293; verts.clear(); chunks.clear();
        verts.reserve(1250000);
        for(int meter=-100;meter<road.length+950;meter+=5) {
            if(meter%50==0) chunks.push_back(unsigned(verts.size()));
            section(road,meter);
        }
        chunks.push_back(unsigned(verts.size()));
    }
};
