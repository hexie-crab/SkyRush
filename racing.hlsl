cbuffer Flight : register(b0) {
    float3 eye; float lens;
    float3 rightDir; float aspect;
    float3 upDir; float clock;
    float3 frontDir; float night;
    float2 pixel; float pace; float burst;
    float flash; float impact; float inTunnel; float idle;
};
Texture2D first : register(t0);
Texture2D second : register(t1);
SamplerState linearSample : register(s0);
struct Post { float4 pos:SV_POSITION; float2 uv:TEXCOORD0; };
Post fullscreen(uint id : SV_VertexID) {
    Post output;
    output.uv=float2((id<<1)&2,id&2);
    output.pos=float4(output.uv*float2(2,-2)+float2(-1,1),1,1);
    return output;
}
float hash(float2 pair) {
    float3 coord=frac(float3(pair.xyx)*float3(.1031,.1030,.0973));
    coord+=dot(coord,coord.yzx+33.33);
    return frac((coord.x+coord.y)*coord.z);
}
float3 environment(float3 ray) {
    float2 uv=float2(.5+atan2(ray.x,ray.z)*.298,.547-asin(clamp(ray.y,-1,1))*.628);
    uv.x=1-abs(frac(uv.x*.5)*2-1);
    return first.SampleLevel(linearSample,uv,0).rgb;
}
float4 atmosphere(Post input):SV_TARGET {
    float2 screen=(input.uv-.5)*float2(aspect*2,-2);
    float3 ray=normalize(rightDir*screen.x+upDir*screen.y+frontDir*lens);
    float3 background=environment(ray);
    return float4(background*1.04,1);
}
struct Surface {
    float3 pos:POSITION;
    float3 normal:NORMAL;
    float3 tint:COLOR;
    float material:TEXCOORD0;
    float2 uv:TEXCOORD1;
};
struct Fragment {
    float4 screen:SV_POSITION;
    float3 pos:POSITION;
    float3 normal:NORMAL;
    float3 tint:COLOR;
    nointerpolation float material:TEXCOORD0;
    float2 uv:TEXCOORD1;
};
Fragment projected(Surface input) {
    Fragment output;
    float3 relative=input.pos-eye;
    float depth=dot(relative,frontDir);
    output.screen=float4(dot(relative,rightDir)*lens/aspect,dot(relative,upDir)*lens,(depth-.13)*1.00013,depth);
    output.pos=input.pos; output.normal=input.normal; output.tint=input.tint;
    output.material=input.material; output.uv=input.uv;
    return output;
}
float lineMask(float distance, float size) {
    float blur=max(.0005,fwidth(distance)*.53);
    return 1-smoothstep(size-blur,size+blur,abs(distance));
}
float3 roadDeck(float2 uv,float3 ray,float3 normal,float3 base,float distance) {
    float lane=abs(uv.x-13);
    float grain=hash(floor(uv*float2(77,25)));
    float noise=hash(floor(uv*float2(23,2)));
    float3 ambient=lerp(float3(.11,.15,.236),float3(.07,.13,.217),night);
    float3 reflected=environment(reflect(ray,normal));
    float wet=.19+.083*noise+pow(1-abs(dot(ray,normal)),4)*.25;
    float3 tint=ambient*(.77+.22*grain+noise*.09)+reflected*wet*(base.r-.53)*1.35;
    tint+=float3(.02,.033,.046)*hash(float2(floor(uv.x*.25),floor(uv.y*.115)));
    float transverse=abs(frac(uv.y*.125+.5)-.5)*8;
    float seams=max(lineMask(lane-7.75,.028),lineMask(lane-1.32,.019));
    seams=max(seams,lineMask(transverse,.035));
    tint*=1-seams*.49;
    float stripes=lineMask(lane-4.3,.083)*smoothstep(.08,.12,frac(uv.y*.094))*(1-smoothstep(.48,.55,frac(uv.y*.094)));
    stripes+=lineMask(lane-11.48,.11)+lineMask(lane-11.16,.025);
    tint=lerp(tint,float3(.73,.835,.925),saturate(stripes)*.81);
    float3 neon=lerp(float3(.026,.76,1.31),float3(.055,1.1,.84),night);
    tint+=neon*.42*exp(-abs(lane-12.31)*.86)*(.64+.53*noise);
    tint+=neon*.27*lineMask(lane-7.9,.028);
    float warning=step(.49,frac(uv.y*.43+lane*.38))*lineMask(lane-10.66,.31);
    tint=lerp(tint,float3(.76,.88,.97),warning*.61);
    float3 key=normalize(float3(.25,.133,1));
    float spec=pow(saturate(dot(reflect(ray,normal),key)),78);
    tint+=float3(1,.48,.17)*spec*(.22+grain*.24+noise*.16)*(1-night)*smoothstep(.76,1,base.r);
    float shade=step(.85,frac(uv.y*.05))*(1-base.r)*.33;
    tint+=float3(.34,.08,.48)*(1-base.r)*(.46+.54*cos(uv.y*.314));
    return tint*(1-shade);
}
float4 paint(Fragment input):SV_TARGET {
    float3 relative=input.pos-eye;
    float distance=length(relative);
    float3 ray=relative/distance;
    float3 normal=input.normal;
    normal*=dot(ray,normal)>0?-1:1;
    float2 uv=input.uv;
    float3 tint=input.tint;
    int kind=(int)(input.material+.5);
    float alpha=1;
    float3 sun=normalize(lerp(float3(.28,.44,.9),float3(-.32,.5,.76),night));
    float3 warm=lerp(float3(1,.6,.34),float3(.33,.68,1),night);
    float diffuse=saturate(dot(normal,sun));
    float3 glossy=reflect(ray,normal);
    if(kind==1) {
        tint=roadDeck(uv,ray,normal,tint,distance);
    } else if(kind==2) {
        float2 coords=uv*float2(.44,.56);
        float2 cells=floor(coords);
        float2 grid=frac(coords);
        float light=hash(cells+floor(input.pos.xz*.022));
        float pane=step(.13,grid.x)*step(.17,grid.y)*step(grid.y,.63)*step(grid.x,.86);
        float3 lamps=lerp(float3(.31,.7,1),float3(1,.53,.24),step(.58,light));
        tint=tint*(.42+.4*diffuse)+environment(glossy)*.13;
        tint+=lamps*step(.62,hash(cells*.75))*pane*(.21+light*.69)*saturate(1.4-distance*.0029);
        tint+=float3(.045,.08,.16)*step(frac(uv.x*.16),.084);
    } else if(kind==3) {
        tint*=.96;
    } else if(kind==4) {
        tint=tint*.36+environment(glossy)*.74+float3(.015,.06,.13);
        tint+=pow(1-saturate(-dot(normal,ray)),3)*float3(.16,.52,.68);
    } else if(kind==6) {
        float arrow=frac(uv.y+abs(uv.x-.5)*.87-clock*.8);
        float lit=max(step(.53,arrow),step(.456,abs(uv.x-.5)));
        tint=tint*(.25+lit*.71)+lit*.24;
    } else if(kind==7) {
        float arrow=frac(uv.x-abs(uv.y-.5)*1.03);
        float lit=step(.54,arrow)*step(.068,uv.y)*step(uv.y,.932);
        tint=lerp(float3(.038,.043,.103),tint,lit);
    } else if(kind==8) {
        tint=tint*.71+float3(.012,.025,.054)+float3(.034,.015,.042)*sin(input.pos.z*.5);
    } else if(kind==10) {
        tint*=.09+.96*step(1,fmod(floor(uv.x)+floor(uv.y),2));
    } else if(kind==11) {
        float intensity=saturate(1-abs(uv.x-.5)*2.1)*(1-uv.y);
        alpha=saturate(intensity*2.6);
        tint=tint*1.29+float3(1.1,.92,.77)*intensity;
    } else if(kind==12) {
        alpha=(1-smoothstep(.17,.53,length(uv-.5)))*tint.x*.91;
        tint=float3(.008,.019,.043);
    } else {
        float facing=saturate(-dot(normal,ray));
        float paint=kind==5?1:0;
        float3 light=float3(.53,.61,.78)*(.75+.33*normal.y)+warm*(.59*diffuse);
        tint*=light*(1-paint*.16);
        tint+=environment(glossy)*(.064+.18*pow(1-facing,3)+paint*.038);
        tint+=warm*pow(saturate(dot(glossy,sun)),24)*.51;
        tint+=float3(.049,.11,.18)*pow(1-facing,2);
    }
    float mist=smoothstep(59,684,distance);
    float3 fog=lerp(float3(.814,.49,.49),float3(.155,.343,.654),night);
    tint=lerp(tint,fog,mist*.68);
    if(distance>429) tint=lerp(tint,environment(ray),smoothstep(429,680,distance));
    return float4(tint,alpha);
}
float4 luminous(Post input):SV_TARGET {
    float3 color=0;
    for(int row=-1;row<=1;row+=2) for(int col=-1;col<=1;col+=2) {
        float3 value=first.Sample(linearSample,input.uv+pixel*float2(row,col)).rgb;
        color+=max(0,value-.76);
    }
    return float4(color*.25,1);
}
float3 spread(float2 uv,float2 offset) {
    float3 color=first.Sample(linearSample,uv).rgb*.227;
    color+=(first.Sample(linearSample,uv+offset*1.385).rgb+first.Sample(linearSample,uv-offset*1.385).rgb)*.316;
    color+=(first.Sample(linearSample,uv+offset*3.23).rgb+first.Sample(linearSample,uv-offset*3.23).rgb)*.0705;
    return color;
}
float4 horizontal(Post input):SV_TARGET { return float4(spread(input.uv,float2(pixel.x*6.4,0)),1); }
float4 vertical(Post input):SV_TARGET { return float4(spread(input.uv,float2(0,pixel.y*6.4)),1); }
float4 resolve(Post input):SV_TARGET {
    float2 uv=input.uv,offset=uv-.5;
    float radius=dot(offset,offset);
    float2 drag=offset*radius*(.003*pace+.026*burst);
    float3 color=first.Sample(linearSample,uv).rgb;
    if(burst>.03 || pace>.75) {
        float3 softer=first.Sample(linearSample,uv-drag).rgb;
        softer+=first.Sample(linearSample,uv-drag*2).rgb+first.Sample(linearSample,uv-drag*3).rgb;
        color=lerp(color,softer*.333,saturate(radius*2.5)*(.19+.54*burst));
    }
    color+=second.Sample(linearSample,uv).rgb*(.72+.36*burst);
    color=(color-.28)*1.077+.28;
    color*=1-.59*radius*radius-.21*radius;
    color+=float3(.26,.81,.97)*flash*.8+float3(.021,.19,.32)*radius*burst;
    color+=float3(2,.084,.015)*impact*radius;
    return float4(color,1);
}
