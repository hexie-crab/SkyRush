#pragma once
#include "render.hpp"
#include <map>

inline wstring timer(float seconds) {
    if(seconds<=0) return L"--:--.---";
    wchar_t text[40];
    unsigned value=unsigned(seconds*1000+.5f);
    swprintf(text,40,L"%02u:%02u.%03u",value/60000,(value/1000)%60,value%1000);
    return text;
}
inline wstring number(int value) { return std::to_wstring(value); }
struct Hud {
    using Point=D2D1_POINT_2F;
    static constexpr unsigned cyan=0x39FFE2,white=0xFAFBFF,navy=0x060E21,grey=0xC4D3E5,yellow=0xFFDA55;
    std::map<int,Handle<IDWriteTextFormat>> fonts;
    Handle<ID2D1SolidColorBrush> brush;
    Renderer *renderer=nullptr;
    ID2D1RenderTarget *canvas=nullptr;
    float scale=1,margin=0,top=0;
    int hover=-1;
    void size(int width,int height) {
        scale=std::min(width/1280.f,height/720.f);
        margin=(width/scale-1280)*.5f; top=(height/scale-720)*.5f;
    }
    Point local(float horizontal,float vertical) const { return {horizontal/scale-margin,vertical/scale-top}; }
    int hit(const Race &game,Point point) const {
        if(game.screen==Screen::Hangar) {
            if(point.x>=68 && point.x<527) {
                for(int row=0;row<3;row++) if(point.y>=251+row*64 && point.y<308+row*64) return row;
                if(point.y>=489 && point.y<=558) return 3;
            }
            if(point.y>=27 && point.y<=75) {
                if(point.x>993 && point.x<1091) return 4;
                if(point.x>=1097 && point.x<1199) return 5;
                if(point.x>=1207 && point.x<=1254) return 6;
            }
        } else if(game.screen==Screen::Paused || game.screen==Screen::Result) {
            bool paused=game.screen==Screen::Paused;
            for(int row=0;row<(paused?3:2);row++) {
                float start=(paused?300.f:416.f)+row*68;
                if(point.x>=460 && point.x<=820 && point.y>=start && point.y<start+56) return row;
            }
        } else if(point.x>1200 && point.y>=25 && point.y<83 && point.x<1250) return 7;
        return -1;
    }
    ID2D1Brush *ink(unsigned rgb,float opacity=1) {
        brush->SetColor(D2D1::ColorF(rgb,opacity)); return brush;
    }
    void rect(float left,float upper,float width,float height,unsigned rgb,float opacity=1) {
        canvas->FillRectangle(D2D1::RectF(left,upper,left+width,upper+height),ink(rgb,opacity));
    }
    void line(float start,float upper,float end,float lower,unsigned rgb,float weight=2,float opacity=1) {
        canvas->DrawLine({start,upper},{end,lower},ink(rgb,opacity),weight);
    }
    void poly(std::initializer_list<Point> points,unsigned rgb,float opacity=1) {
        Handle<ID2D1PathGeometry> geometry; Handle<ID2D1GeometrySink> sink;
        check(renderer->factory->CreatePathGeometry(geometry.out()),"HUD shape");
        check(geometry->Open(sink.out()),"HUD path");
        sink->BeginFigure(*points.begin(),D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(points.begin()+1,UINT(points.size()-1)); sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        check(sink->Close(),"HUD fill"); canvas->FillGeometry(geometry,ink(rgb,opacity));
    }
    void panel(float left,float upper,float width,float height,float slope,unsigned rgb,float opacity=1) {
        poly({{left+slope,upper},{left+width,upper},{left+width-slope,upper+height},{left,upper+height}},rgb,opacity);
    }
    void dotAt(float horizontal,float vertical,float radius,unsigned rgb,float opacity=1) {
        canvas->FillEllipse(D2D1::Ellipse({horizontal,vertical},radius,radius),ink(rgb,opacity));
    }
    void shade(Point from,Point to,float strength,float mid=.42f) {
        D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(navy,strength)},{.56f,D2D1::ColorF(navy,strength*mid)},{1,D2D1::ColorF(navy,0.f)}};
        Handle<ID2D1GradientStopCollection> collection;
        Handle<ID2D1LinearGradientBrush> linear;
        check(canvas->CreateGradientStopCollection(stops,3,collection.out()),"Gradient");
        check(canvas->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(from,to),collection,linear.out()),"Glow");
        canvas->FillRectangle(D2D1::RectF(-margin,-top,1280+margin,720+top),linear);
    }
    void text(const wstring &value,float left,float middle,float width,int size,unsigned rgb=white,int style=0,int align=0,float opacity=1) {
        int key=size*10+style;
        auto &font=fonts[key];
        if(!font) {
            const wchar_t *family=style==0 || style==3?L"Microsoft YaHei UI":L"Segoe UI";
            auto weight=style==1?DWRITE_FONT_WEIGHT_BLACK:(style==3?DWRITE_FONT_WEIGHT_NORMAL:DWRITE_FONT_WEIGHT_BOLD);
            check(renderer->writer->CreateTextFormat(family,nullptr,weight,style==1?DWRITE_FONT_STYLE_ITALIC:DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,float(size),L"zh-CN",font.out()),"Font");
            font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        font->SetTextAlignment(align==1?DWRITE_TEXT_ALIGNMENT_CENTER:(align==2?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING));
        canvas->DrawText(value.data(),UINT32(value.size()),font,D2D1::RectF(left,middle-size,left+width,middle+size),ink(rgb,opacity));
    }
    void brand() {
        D2D1_MATRIX_3X2_F previous;
        canvas->GetTransform(&previous);
        for(int index=0;index<7;index++) {
            unsigned tint=index<3?white:cyan;
            D2D1::Matrix3x2F glyph(.942f,0,-.225f,.94f,87.f+index*65.5f,120.f);
            canvas->SetTransform(glyph*(*D2D1::Matrix3x2F::ReinterpretBaseType(&previous)));
            switch(index) {
                case 0: case 5:
                    poly({{63,0},{63,16},{20,16},{20,30},{52,30},{63,41},{63,69},{52,80},{0,80},{0,63},{43,63},{43,48},{11,48},{0,37},{0,12},{12,0}},tint); break;
                case 1:
                    poly({{0,0},{20,0},{20,31},{25,31},{43,0},{65,0},{41,39},{65,80},{42,80},{25,48},{20,48},{20,80},{0,80}},tint); break;
                case 2:
                    poly({{-2,0},{20,0},{32,31},{44,0},{65,0},{41,49},{41,80},{21,80},{21,49}},tint); break;
                case 3:
                    poly({{0,0},{51,0},{63,12},{63,40},{51,51},{65,80},{43,80},{29,52},{18,52},{18,35},{43,35},{43,16},{19,16},{19,80},{0,80}},tint); break;
                case 4:
                    poly({{0,0},{20,0},{20,62},{43,62},{43,0},{63,0},{63,68},{51,80},{12,80},{0,68}},tint); break;
                case 6:
                    poly({{0,0},{20,0},{20,30},{43,30},{43,0},{63,0},{63,80},{43,80},{43,48},{20,48},{20,80},{0,80}},tint); break;
            }
        }
        canvas->SetTransform(previous);
    }
    void keycap(float left,float middle,float width,const wstring &value) {
        panel(left,middle-13,width,26,4,0xB6DDFF,.16f);
        text(value,left,middle-.5f,width,14,white,2,1);
    }
    void bindings(float base) {
        const wchar_t *keys[]={L"W",L"A  D",L"S",L"SPACE",L"SHIFT",L"C",L"ESC"};
        const wchar_t *actions[]={L"加速",L"转向",L"刹车",L"漂移 / 空翻",L"氮气",L"视角",L"暂停"};
        float widths[]={34,54,34,72,68,34,49};
        float offset=78;
        for(int index=0;index<7;index++) {
            keycap(offset,base,widths[index],keys[index]);
            text(actions[index],offset+widths[index]+11,base,105,16,grey,0);
            offset+=widths[index]+(index==3?142.f:107.f);
        }
    }
    void arrow(float left,float middle,float direction,unsigned rgb,float factor=1) {
        line(left-4*direction*factor,middle-7*factor,left+3*direction*factor,middle,rgb,2.7f*factor);
        line(left-4*direction*factor,middle+7*factor,left+3*direction*factor,middle,rgb,2.7f*factor);
    }
    void hangar(const Race &game) {
        shade({0,0},{763,0},.988f,.87f);
        shade({0,720},{0,586},.85f,.59f);
        for(int index=0;index<3;index++) panel(73+index*12,66,15,21,8,cyan,1-.24f*index);
        text(L"裂 空 飞 驰",128,75,177,28,white);
        line(293,67,293,86,grey,1,.55f);
        text(L"反重力竞速",311,77,160,18,grey);
        brand();
        const wchar_t *keys[]={L"赛道",L"飞船",L"模式"};
        const wchar_t *values[]={stages[game.road.theme],ships[game.model].name,game.mode?L"个人计时":L"八人竞速"};
        const wchar_t *detail[]={game.road.theme?L"6.4 KM":L"5.4 KM",ships[game.model].feature,game.mode?L"独自挑战":L"对抗电脑"};
        for(int row=0;row<3;row++) {
            float start=251+64.f*row,middle=start+28;
            bool active=game.selection==row;
            panel(68,start,458,56,10,active?0x134256:0x0A142C,active?.94f:.83f);
            if(active) panel(68,start,15,56,10,cyan);
            text(keys[row],95,middle,74,17,active?cyan:grey);
            arrow(180,middle,-1,active?cyan:grey);
            text(values[row],215,middle,145,22,white);
            text(detail[row],351,middle,97,16,grey,row==0?2:3,2);
            arrow(489,middle,1,active?cyan:grey);
        }
        panel(68,489,459,69,14,game.selection==3?white:cyan);
        for(int index=0;index<3;index++) arrow(113+index*11,523,1,navy,1.25f);
        text(L"开始比赛",168,522,170,25,navy);
        text(L"ENTER",364,523,118,17,navy,1,2);
        float previous=game.best[game.road.theme][game.mode];
        text(L"个人最佳",81,592,108,15,grey);
        text(timer(previous),177,592,147,18,white,2);
        text(L"↑ ↓  选择      ← →  切换",294,592,217,14,grey,0,2);
        bindings(677);
        panel(992,28,102,45,7,navy,hover==4?.98f:.75f);
        text(game.muted?L"M   静音":L"M   声音",992,50,102,15,game.muted?grey:white,0,1);
        panel(1097,28,105,45,7,navy,hover==5?.98f:.75f);
        text(L"F11  全屏",1097,50,105,15,white,0,1);
        panel(1205,28,48,45,7,hover==6?0xD5264B:navy,.8f);
        line(1222,44,1235,57,white); line(1222,57,1235,44,white);
    }
    void streaks(float amount,float clock) {
        if(amount<.015f) return;
        Random random{99};
        for(int sample=0;sample<62;sample++) {
            float angle=random.number(0,TAU),phase=fmodf(clock*random.number(1.1f,2.5f)+random.number(),1.f);
            float horizontal=cosf(angle)*780,vertical=sinf(angle)*435;
            float radius=.62f+.68f*phase,tail=radius-(.051f+phase*.17f)*amount;
            line(640+horizontal*tail,352+vertical*tail,640+horizontal*radius,352+vertical*radius,
                 sample%3==0?cyan:white,random.number(.62f,2.31f),sinf(phase*PI)*.44f*amount);
        }
    }
    void raceHud(const Race &game) {
        const Craft &pilot=game.craft[0];
        float progress=clamp(pilot.dist/game.road.length);
        streaks(pilot.thrust,game.clock);
        shade({0,0},{0,151},.82f,.53f);
        shade({0,720},{0,534},.84f,.5f);
        if(!game.mode) {
            text(number(game.position),38,57,67,61,white,1,1);
            text(L"/ 8",111,65,88,28,cyan,1);
            text(L"名次",113,34,88,15,grey);
        } else {
            text(L"个人计时",48,44,190,24,cyan);
            text(stages[game.road.theme],48,75,174,17,white);
        }
        float left=412,span=456;
        text(L"剩余  "+number(std::max(0,game.road.length-int(pilot.dist)))+L" m",left,35,240,16,white);
        text(number(int(progress*100))+L"%",left+span-126,35,126,18,white,1,2);
        rect(left,57,span,5,grey,.45f); rect(left,57,span*progress,5,cyan);
        for(int index=1;!game.mode && index<Racers;index++) {
            float value=clamp(game.craft[index].dist/game.road.length);
            dotAt(left+span*value,59.5f,4,yellow);
        }
        dotAt(left+span*progress,59.5f,7,navy); dotAt(left+span*progress,59.5f,5.4f,cyan);
        text(game.elapsed>0?timer(game.elapsed):L"00:00.000",951,42,228,31,white,1,2);
        text(L"最佳   "+timer(game.best[game.road.theme][game.mode]),945,76,231,15,grey,0,2);
        panel(1203,29,49,48,7,navy,hover==7?.93f:.59f);
        rect(1219,45,5,17,white); rect(1230,45,5,17,white);
        float speed=pilot.speed*3.6f;
        text(number(int(speed+.5f)),37,618,163,78,white,1,2);
        text(L"KM/H",212,643,102,20,pilot.thrust>.2f?cyan:white,1);
        for(int bar=0;bar<24;bar++) panel(50+bar*10,671,12,13,4,bar>18?yellow:cyan,bar<speed*24/462?1:.21f);
        unsigned energyColor=game.energy<6?0xFF6860:cyan;
        text(L"SHIFT   氮气",965,640,175,18,white);
        text(number(int(game.energy+.5f))+L"%",1100,636,130,26,energyColor,1,2);
        for(int bar=0;bar<16;bar++) panel(961+bar*16.8f,664,21.5f,20,7,energyColor,bar<game.energy*.16f?1:.22f);
        if(game.screen==Screen::Countdown) {
            float opacity=clamp(.6f+.4f*(game.count-floorf(game.count)));
            panel(533,190,214,143,28,navy,.63f);
            text(number(int(ceilf(game.count))),534,255,212,112,white,1,1,opacity);
            panel(362,594,556,87,12,navy,.82f);
            text(L"按住 W 加速    ·    A / D 转向    ·    Shift 氮气",365,620,550,19,white,0,1);
            text(L"蓝色加速带补充氮气，金色跳台起飞后按空格空翻",364,655,550,16,cyan,0,1);
            return;
        }
        if(game.elapsed<1.01f) {
            text(L"GO!",390,246,500,104,navy,1,1,.65f);
            text(L"GO!",390,241,500,104,cyan,1,1);
        }
        wstring notice;
        if(pilot.flying) notice=pilot.spin?L"空中翻滚":L"按空格翻滚   +30 氮气";
        else if(game.toastTime>.01f) notice=game.toast;
        else if(game.overdrive) notice=L"氮气推进";
        else if(game.drifting) notice=game.drift>.42f?L"松开空格 · 漂移增压":L"漂移蓄能";
        else if(game.slip) notice=L"尾流充能";
        if(!notice.empty()) {
            panel(519,94,242,37,10,navy,.73f);
            text(notice,520,112,240,17,pilot.flying || game.drifting?yellow:cyan,0,1);
        }
        if(game.drift>0) {
            panel(554,598,172,7,3,white,.38f);
            panel(554,598,std::max(3.f,172*game.drift/1.7f),7,3,game.drift>.42f?yellow:cyan);
        }
        wstring hint;
        if(pilot.speed<6) hint=L"按住 W 或 ↑ 加速";
        else if(game.elapsed<6) hint=L"A / D 转向    ·    空格漂移    ·    Shift 氮气";
        else if(game.elapsed<10) hint=L"转向时按住空格，松开可获得短暂加速";
        else if(game.elapsed<14 && !game.rolls) hint=L"冲上金色跳台，起飞后按空格翻滚";
        else if(game.road.length-pilot.dist<300) hint=L"终点在即  /  最后冲刺";
        if(!hint.empty()) {
            panel(411,645,458,42,10,navy,.72f);
            text(hint,412,666,456,17,white,0,1);
        }
    }
    void modal(const Race &game) {
        bool paused=game.screen==Screen::Paused;
        rect(-margin,-top,1280+margin*2,720+top*2,navy,.65f);
        panel(370,87,540,551,32,navy,.88f);
        panel(411,87,171,5,2,cyan);
        text(stages[game.road.theme]+wstring(L"    /    ")+(game.mode?L"个人计时":L"八人竞速"),390,134,500,18,cyan,0,1);
        wstring headline=paused?L"比赛暂停":(game.mode?L"挑战完成":(game.position==1?L"冠军！":L"第 "+number(game.position)+L" 名"));
        text(headline,390,193,500,46,white,0,1);
        if(paused) {
            text(L"已行驶  "+number(int(game.craft[0].dist))+L" m      用时  "+timer(game.elapsed),390,250,500,18,grey,0,1);
            text(L"M  声音    /    C  视角    /    F11  全屏",396,553,488,16,grey,0,1);
            text(L"按 Esc 继续比赛",390,589,500,15,grey,3,1);
        } else {
            text(timer(game.elapsed),400,253,480,40,white,1,1);
            text(game.record?L"刷新个人最佳！":L"个人最佳   "+timer(game.best[game.road.theme][game.mode]),400,300,480,17,yellow,0,1);
            text(L"最高时速",435,344,132,15,grey,0,1);
            text(L"加速带",574,344,132,15,grey,0,1);
            text(L"空翻着陆",713,344,132,15,grey,0,1);
            text(number(int(game.peak))+L" km/h",435,374,132,21,white,1,1);
            text(number(game.boosts),574,374,132,21,white,1,1);
            text(number(game.rolls),713,374,132,21,white,1,1);
            text(L"Enter  确认     /     Esc  回到车库",396,591,488,15,grey,0,1);
        }
        const wchar_t *actions[]={L"继续比赛",L"再来一局",L"回到车库"};
        for(int row=0;row<(paused?3:2);row++) {
            bool active=row==game.selection;
            float start=(paused?300.f:416.f)+row*68;
            panel(460,start,360,56,10,active?cyan:0x1B2B43);
            text(actions[row+(paused?0:1)],460,start+27,360,21,active?navy:white,0,1);
        }
    }
    void draw(Renderer &render,const Race &game) {
        renderer=&render; canvas=render.overlay; size(render.width,render.height);
        check(canvas->CreateSolidColorBrush(D2D1::ColorF(0,0,0),brush.out()),"UI brush");
        canvas->BeginDraw();
        canvas->SetTransform(D2D1::Matrix3x2F(scale,0,0,scale,margin*scale,top*scale));
        if(game.screen==Screen::Hangar) hangar(game);
        else if(game.screen==Screen::Running || game.screen==Screen::Countdown) raceHud(game);
        else modal(game);
        HRESULT status=canvas->EndDraw(); brush.clear();
        if(status==HRESULT(D2DERR_RECREATE_TARGET)) render.resize(render.width,render.height);
        else check(status,"HUD output");
    }
};
