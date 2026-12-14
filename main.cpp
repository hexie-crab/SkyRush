#include "hud.hpp"
#include "audio.hpp"
#include <windowsx.h>
#include <imm.h>
#include <xinput.h>
#include <chrono>

struct Game {
    HWND window=nullptr;
    WINDOWPLACEMENT placement={};
    Race race;
    Hud hud;
    Audio audio;
    Renderer render;
    std::array<bool,256> keys={};
    bool active=false,fullscreen=false,resizePending=false,closing=false;
    int width=0,height=0;
    XINPUT_GAMEPAD pad={};
    ULONGLONG scanTime=0;
    wstring savePath;
    using Clock=std::chrono::steady_clock;
    void settings(bool save) {
        if(savePath.empty()) {
            wchar_t buffer[MAX_PATH]={};
            DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",buffer,MAX_PATH);
            if(!length || length>=MAX_PATH-32) return;
            savePath=wstring(buffer)+L"\\SkyRush";
        }
        if(save) CreateDirectoryW(savePath.c_str(),nullptr);
        wstring file=savePath+L"\\profile.ini";
        auto setting=[&](const wchar_t* key,int value) {
            if(save) {
                WritePrivateProfileStringW(L"SkyRush",key,number(value).c_str(),file.c_str());
                return value;
            }
            return int(GetPrivateProfileIntW(L"SkyRush",key,0,file.c_str()));
        };
        race.muted=setting(L"mute",race.muted)==1;
        race.cam=setting(L"view",race.cam)==1;
        for(int stage=0;stage<2;++stage) for(int mode=0;mode<2;++mode) {
            wstring key=L"record_"+number(stage)+number(mode);
            float &best=race.best[stage][mode];
            best=clamp(setting(key.c_str(),int(best*1000+.5f))*.001f,0,86400);
        }
    }
    void toggleScreen() {
        if(!fullscreen) {
            placement.length=sizeof(placement); GetWindowPlacement(window,&placement);
            MONITORINFO monitor={}; monitor.cbSize=sizeof(monitor);
            if(!GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)) return;
            RECT area=monitor.rcMonitor;
            SetWindowLongPtrW(window,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(window,HWND_TOP,area.left,area.top,area.right-area.left,area.bottom-area.top,SWP_FRAMECHANGED);
        } else {
            SetWindowLongPtrW(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            SetWindowPlacement(window,&placement);
            SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
        }
        fullscreen=!fullscreen;
    }
    void choose(int row,int direction) {
        if(row==0) race.road.build(1-race.road.theme);
        if(row==1) race.model=(race.model+3+direction)%3;
        if(row==2) race.mode=1-race.mode;
        race.cue=Cue::Menu;
    }
    void confirm() {
        hud.hover=-1;
        if(race.screen==Screen::Hangar) race.start();
        else if(race.screen==Screen::Paused || race.screen==Screen::Result) {
            int command=race.selection+(race.screen==Screen::Result?1:0);
            if(command==0) race.pause();
            else if(command==1) race.start();
            else race.home();
        }
    }
    void action(int key) {
        Screen state=race.screen;
        if(key==VK_F11) { toggleScreen(); return; }
        if(key=='M') { race.muted=!race.muted; race.cue=Cue::Menu; settings(true); return; }
        if(key=='C') { race.cam=1-race.cam; settings(true); return; }
        if(key=='R' && state!=Screen::Hangar) { race.start(); return; }
        if(key==VK_ESCAPE || key=='P') {
            if(state==Screen::Hangar) { if(key==VK_ESCAPE) closing=true; }
            else if(state==Screen::Result) race.home();
            else race.pause();
            return;
        }
        if(state==Screen::Running || state==Screen::Countdown) {
            if(key==VK_SPACE) race.flip();
            return;
        }
        if(key==VK_RETURN || key==VK_SPACE) { confirm(); return; }
        int rows=state==Screen::Result?2:(state==Screen::Paused?3:4);
        int change=0;
        if(key=='W' || key==VK_UP) change=-1;
        if(key=='S' || key==VK_DOWN || key==VK_TAB) change=1;
        if(change) {
            race.selection=(race.selection+rows+change)%rows; race.cue=Cue::Menu; hud.hover=-1;
        }
        if(state==Screen::Hangar) {
            if(key=='A' || key==VK_LEFT) choose(race.selection,-1);
            if(key=='D' || key==VK_RIGHT) choose(race.selection,1);
        }
    }
    void mouse(int horizontal,int vertical,bool pressed) {
        auto point=hud.local(float(horizontal),float(vertical));
        int target=hud.hit(race,point);
        int previous=hud.hover;
        hud.hover=target;
        if(target<0) return;
        if(target<4 && (previous!=target || pressed)) race.selection=target;
        if(!pressed) return;
        if(target==4) action('M');
        else if(target==5) action(VK_F11);
        else if(target==6) closing=true;
        else if(target==7) race.pause();
        else if(race.screen==Screen::Hangar && target<3) choose(target,point.x<215?-1:1);
        else confirm();
    }
    void pollPad() {
        ULONGLONG now=GetTickCount64();
        if(now<scanTime) return;
        XINPUT_STATE state={};
        if(XInputGetState(0,&state)!=ERROR_SUCCESS) { pad={}; scanTime=now+2000; return; }
        WORD pressed=state.Gamepad.wButtons & ~pad.wButtons;
        pad=state.Gamepad;
        if(pressed & XINPUT_GAMEPAD_DPAD_UP) action(VK_UP);
        if(pressed & XINPUT_GAMEPAD_DPAD_DOWN) action(VK_DOWN);
        if(pressed & XINPUT_GAMEPAD_DPAD_LEFT) action(VK_LEFT);
        if(pressed & XINPUT_GAMEPAD_DPAD_RIGHT) action(VK_RIGHT);
        if(pressed & XINPUT_GAMEPAD_Y) action('C');
        if((pressed & XINPUT_GAMEPAD_B) && race.screen!=Screen::Hangar) action(VK_ESCAPE);
        if(pressed & XINPUT_GAMEPAD_START) action(race.screen==Screen::Hangar?VK_RETURN:'P');
        if((pressed & XINPUT_GAMEPAD_A) && race.screen!=Screen::Running) action(VK_RETURN);
        if((pressed & XINPUT_GAMEPAD_X) && race.screen==Screen::Running) race.flip();
    }
    Control controls() const {
        float analog=pad.sThumbLX/32768.f;
        float steering=copysignf(clamp((fabsf(analog)-.16f)/.84f),analog);
        if(keys['A'] || keys[VK_LEFT] || (pad.wButtons&XINPUT_GAMEPAD_DPAD_LEFT)) steering=-1;
        if(keys['D'] || keys[VK_RIGHT] || (pad.wButtons&XINPUT_GAMEPAD_DPAD_RIGHT)) steering=1;
        return {steering,keys['W']||keys[VK_UP]||pad.bRightTrigger>36,keys['S']||keys[VK_DOWN]||pad.bLeftTrigger>36,
                keys[VK_SPACE]||bool(pad.wButtons&XINPUT_GAMEPAD_X),keys[VK_SHIFT]||bool(pad.wButtons&XINPUT_GAMEPAD_A)};
    }
    static LRESULT CALLBACK dispatch(HWND handle,UINT message,WPARAM key,LPARAM data) {
        Game *game=reinterpret_cast<Game*>(GetWindowLongPtrW(handle,GWLP_USERDATA));
        if(message==WM_NCCREATE) {
            game=static_cast<Game*>(reinterpret_cast<CREATESTRUCTW*>(data)->lpCreateParams);
            game->window=handle; SetWindowLongPtrW(handle,GWLP_USERDATA,(LONG_PTR)game);
        }
        if(!game) return DefWindowProcW(handle,message,key,data);
        switch(message) {
            case WM_CLOSE: game->closing=true; return 0;
            case WM_DESTROY: PostQuitMessage(0); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(data)->ptMinTrackSize={800,484}; return 0;
            case WM_SIZE:
                game->width=LOWORD(data); game->height=HIWORD(data); game->resizePending=true;
                return 0;
            case WM_ACTIVATEAPP:
                game->active=key!=0;
                if(!game->active) {
                    game->keys.fill(false); game->pad={};
                    if(game->race.screen==Screen::Running || game->race.screen==Screen::Countdown) game->race.pause();
                }
                return 0;
            case WM_KEYUP: if(key<256) game->keys[key]=false; return 0;
            case WM_KEYDOWN:
                if(key<256) game->keys[key]=true;
                if(!(data&(1L<<30))) game->action(int(key));
                return 0;
            case WM_SYSKEYDOWN:
                if(key==VK_RETURN && !(data&(1L<<30))) { game->toggleScreen(); return 0; }
                break;
            case WM_LBUTTONDOWN: case WM_MOUSEMOVE:
                game->mouse(GET_X_LPARAM(data),GET_Y_LPARAM(data),message==WM_LBUTTONDOWN);
                return 0;
            case WM_SETCURSOR:
                if(LOWORD(data)==HTCLIENT) {
                    bool driving=game->race.screen==Screen::Running || game->race.screen==Screen::Countdown;
                    SetCursor(game->hud.hover>=0?LoadCursor(nullptr,IDC_HAND):(driving?nullptr:LoadCursor(nullptr,IDC_ARROW)));
                    return TRUE;
                }
                break;
        }
        return DefWindowProcW(handle,message,key,data);
    }
    void run(HINSTANCE instance) {
        WNDCLASSW type={};
        type.lpfnWndProc=dispatch; type.hInstance=instance; type.lpszClassName=L"SkyRush.Native.Racing";
        type.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
        if(!type.hIcon) type.hIcon=LoadIcon(nullptr,IDI_APPLICATION);
        if(!RegisterClassW(&type)) throw std::runtime_error("Could not register window");
        RECT available={}; SystemParametersInfoW(SPI_GETWORKAREA,0,&available,0);
        int desktopWidth=available.right-available.left,desktopHeight=available.bottom-available.top;
        int unitSize=std::max(49,std::min({90,(desktopWidth-60)/16,(desktopHeight-90)/9}));
        RECT rect={0,0,unitSize*16,unitSize*9};
        AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
        int outerWidth=rect.right-rect.left,outerHeight=rect.bottom-rect.top;
        if(!CreateWindowExW(0,type.lpszClassName,L"SKYRUSH  |  裂空飞驰",WS_OVERLAPPEDWINDOW,
                available.left+(desktopWidth-outerWidth)/2,available.top+(desktopHeight-outerHeight)/2,
                outerWidth,outerHeight,nullptr,nullptr,instance,this)) throw std::runtime_error("CreateWindow");
        ImmAssociateContext(window,nullptr);
        GetClientRect(window,&rect); width=rect.right; height=rect.bottom;
        settings(false); race.road.build(0);
        render.init(window,width,height); hud.size(width,height); resizePending=false;
        render.draw(race); hud.draw(render,race); render.chain->Present(0,0);
        ShowWindow(window,SW_SHOWNORMAL); UpdateWindow(window);
        audio.init();
        auto previous=Clock::now();
        double remainder=0;
        constexpr double step=1.0/120;
        while(!closing) {
            MSG message;
            while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
                if(message.message==WM_QUIT) closing=true;
                TranslateMessage(&message); DispatchMessageW(&message);
            }
            if(closing) break;
            auto now=Clock::now();
            double delta=std::min(.1,std::chrono::duration<double>(now-previous).count()); previous=now;
            if(!width || !height || IsIconic(window)) { audio.pump(race,false); Sleep(36); continue; }
            if(resizePending) { render.resize(width,height); hud.size(width,height); resizePending=false; }
            if(active) pollPad();
            Control input=controls();
            remainder+=delta;
            while(remainder>=step) {
                Screen before=race.screen;
                race.tick(input,float(step)); remainder-=step;
                if(before==Screen::Running && race.screen==Screen::Result && race.record) settings(true);
            }
            audio.pump(race,active);
            render.draw(race); hud.draw(render,race);
            HRESULT result=render.chain->Present(1,0);
            check(result,"Direct3D present");
            if(!active || result==DXGI_STATUS_OCCLUDED) Sleep(45);
            else if(race.screen==Screen::Paused || race.screen==Screen::Result) Sleep(25);
            else if(race.screen==Screen::Hangar) Sleep(17);
        }
        audio.close(); DestroyWindow(window);
    }
};

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int) {
    SetProcessDPIAware();
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=0;
    try {
        Game game;
        game.run(instance);
    } catch(const std::exception &error) {
        MessageBoxA(nullptr,error.what(),"SkyRush - Startup / graphics error",MB_OK|MB_ICONERROR);
        result=1;
    }
    if(SUCCEEDED(com)) CoUninitialize();
    return result;
}
