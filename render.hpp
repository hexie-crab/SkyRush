#pragma once
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <stdexcept>
#include <cstring>
#include "ships.hpp"

template<class Interface> struct Handle {
    Interface* item=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){ clear(); }
    void clear(){ if(item) item->Release(); item=nullptr; }
    Interface** out(){ clear(); return &item; }
    Interface* operator->() const {return item;}
    operator Interface*() const {return item;}
};
inline void check(HRESULT status,const char* label) {
    if(FAILED(status)) {
        char message[240];
        snprintf(message,sizeof(message),"%s   (0x%08lx)",label,(unsigned long)status);
        throw std::runtime_error(message);
    }
}
struct Resource {
    BYTE *data; DWORD size;
    explicit Resource(int number) {
        HRSRC res=FindResourceW(nullptr,MAKEINTRESOURCEW(number),MAKEINTRESOURCEW(10));
        if(!res) throw std::runtime_error("Game asset missing. Rebuild SkyRush.dev with resources.");
        size=SizeofResource(nullptr,res); data=(BYTE*)LockResource(LoadResource(nullptr,res));
        if(!data || !size) throw std::runtime_error("Resource data unavailable");
    }
};
struct Target {
    Handle<ID3D11Texture2D> image;
    Handle<ID3D11RenderTargetView> view;
    Handle<ID3D11ShaderResourceView> input;
    void clear(){input.clear(); view.clear(); image.clear();}
};
struct Constants {
    Vec eye; float lens;
    Vec side; float aspect;
    Vec up; float clock;
    Vec front; float night;
    float dx,dy,pace,burst,flash,impact,tunnel,idle;
};
struct Renderer {
    static constexpr DXGI_FORMAT hdr=DXGI_FORMAT_R11G11B10_FLOAT;
    int width=0,height=0,wide=0,tall=0,samples=1,stage=-1;
    Handle<ID3D11Device> device;
    Handle<ID3D11DeviceContext> gpu;
    Handle<IDXGISwapChain> chain;
    Handle<ID2D1Factory> factory;
    Handle<IDWriteFactory> writer;
    Handle<ID2D1RenderTarget> overlay;
    Handle<ID3D11VertexShader> projected,screen;
    Handle<ID3D11PixelShader> paint,sky,threshold,blurX,blurY,finalPass;
    Handle<ID3D11InputLayout> layout;
    Handle<ID3D11SamplerState> sampler;
    Handle<ID3D11Buffer> constants,scenery,moving;
    Handle<ID3D11RasterizerState> rasterizer;
    Handle<ID3D11DepthStencilState> zRead,zOff;
    Handle<ID3D11BlendState> transparent;
    Handle<ID3D11DepthStencilView> depth;
    Handle<ID3D11ShaderResourceView> backgrounds[2];
    Target back,scene,msaa,low,blur;
    vector<unsigned> offsets;
    Fleet fleet;
    Camera camera;
    bool software=false;
    void readTexture(int number,Handle<ID3D11ShaderResourceView> &output) {
        Resource source(number);
        Handle<IWICImagingFactory> imaging;
        Handle<IWICStream> stream;
        Handle<IWICBitmapDecoder> decoder;
        Handle<IWICBitmapFrameDecode> frame;
        Handle<IWICFormatConverter> convert;
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,__uuidof(IWICImagingFactory),(void**)imaging.out()),"Windows Imaging Component");
        check(imaging->CreateStream(stream.out()),"Image stream");
        check(stream->InitializeFromMemory(source.data,source.size),"Read PNG");
        check(imaging->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnLoad,decoder.out()),"Decode PNG");
        check(decoder->GetFrame(0,frame.out()),"PNG frame");
        check(imaging->CreateFormatConverter(convert.out()),"Convert image");
        check(convert->Initialize(frame,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"RGBA conversion");
        UINT imageWidth,imageHeight;
        check(convert->GetSize(&imageWidth,&imageHeight),"Background dimensions");
        vector<BYTE> bytes(imageWidth*imageHeight*4);
        check(convert->CopyPixels(nullptr,imageWidth*4,UINT(bytes.size()),bytes.data()),"Read pixels");
        D3D11_TEXTURE2D_DESC desc={};
        desc.Width=imageWidth; desc.Height=imageHeight; desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; desc.Usage=D3D11_USAGE_IMMUTABLE; desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA initial={bytes.data(),imageWidth*4,0};
        Handle<ID3D11Texture2D> texture;
        check(device->CreateTexture2D(&desc,&initial,texture.out()),"Sky texture");
        check(device->CreateShaderResourceView(texture,nullptr,output.out()),"Sky resource");
    }
    void shaders() {
        Resource source(103);
        Handle<ID3DBlob> binary,messages;
        auto compile=[&](const char* name,const char* profile) {
            HRESULT status=D3DCompile(source.data,source.size,"racing.hlsl",nullptr,nullptr,name,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,binary.out(),messages.out());
            if(FAILED(status) && messages) throw std::runtime_error((const char*)messages->GetBufferPointer());
            check(status,name);
        };
        auto pixelShader=[&](const char* name,Handle<ID3D11PixelShader>& shader) {
            compile(name,"ps_4_0");
            check(device->CreatePixelShader(binary->GetBufferPointer(),binary->GetBufferSize(),nullptr,shader.out()),name);
        };
        compile("projected","vs_4_0");
        check(device->CreateVertexShader(binary->GetBufferPointer(),binary->GetBufferSize(),nullptr,projected.out()),"Projection shader");
        D3D11_INPUT_ELEMENT_DESC fields[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",1,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0}
        };
        check(device->CreateInputLayout(fields,5,binary->GetBufferPointer(),binary->GetBufferSize(),layout.out()),"Vertex declaration");
        compile("fullscreen","vs_4_0");
        check(device->CreateVertexShader(binary->GetBufferPointer(),binary->GetBufferSize(),nullptr,screen.out()),"Sky projection");
        pixelShader("paint",paint); pixelShader("atmosphere",sky); pixelShader("luminous",threshold);
        pixelShader("horizontal",blurX); pixelShader("vertical",blurY); pixelShader("resolve",finalPass);
    }
    void init(HWND window,int horizontal,int vertical) {
        DXGI_SWAP_CHAIN_DESC desc={};
        desc.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.BufferDesc.Width=horizontal; desc.BufferDesc.Height=vertical;
        desc.SampleDesc.Count=1; desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; desc.BufferCount=2;
        desc.OutputWindow=window; desc.Windowed=TRUE; desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        auto create=[&](D3D_DRIVER_TYPE driver) {
            return D3D11CreateDeviceAndSwapChain(nullptr,driver,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&desc,chain.out(),device.out(),nullptr,gpu.out());
        };
        if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))) { software=true; check(create(D3D_DRIVER_TYPE_WARP),"Direct3D 11"); }
        Handle<IDXGIFactory> dxgi;
        if(SUCCEEDED(chain->GetParent(__uuidof(IDXGIFactory),(void**)dxgi.out()))) dxgi->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.out()),"Direct2D");
        check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)writer.out()),"DirectWrite");
        UINT quality=0,depthQuality=0;
        device->CheckMultisampleQualityLevels(hdr,2,&quality);
        device->CheckMultisampleQualityLevels(DXGI_FORMAT_D24_UNORM_S8_UINT,2,&depthQuality);
        samples=(!software && quality && depthQuality)?2:1;
        shaders(); readTexture(101,backgrounds[0]); readTexture(102,backgrounds[1]);
        D3D11_BUFFER_DESC buffer={};
        buffer.ByteWidth=sizeof(Constants); buffer.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(device->CreateBuffer(&buffer,nullptr,constants.out()),"Shader constants");
        buffer.ByteWidth=sizeof(Vertex)*120000; buffer.Usage=D3D11_USAGE_DYNAMIC;
        buffer.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE; buffer.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        check(device->CreateBuffer(&buffer,nullptr,moving.out()),"Flight geometry");
        D3D11_RASTERIZER_DESC raster={};
        raster.FillMode=D3D11_FILL_SOLID; raster.CullMode=D3D11_CULL_NONE; raster.DepthClipEnable=TRUE; raster.MultisampleEnable=TRUE;
        check(device->CreateRasterizerState(&raster,rasterizer.out()),"Rasterizer");
        D3D11_SAMPLER_DESC filter={};
        filter.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR; filter.MaxLOD=D3D11_FLOAT32_MAX;
        filter.AddressU=filter.AddressV=filter.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        filter.ComparisonFunc=D3D11_COMPARISON_NEVER;
        check(device->CreateSamplerState(&filter,sampler.out()),"Sampler");
        D3D11_DEPTH_STENCIL_DESC stencil={}; stencil.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        check(device->CreateDepthStencilState(&stencil,zOff.out()),"Overlay depth");
        stencil.DepthEnable=TRUE; stencil.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        check(device->CreateDepthStencilState(&stencil,zRead.out()),"World depth");
        D3D11_BLEND_DESC blendDesc={};
        auto &target=blendDesc.RenderTarget[0]; target.BlendEnable=TRUE;
        target.SrcBlend=D3D11_BLEND_SRC_ALPHA; target.DestBlend=D3D11_BLEND_INV_SRC_ALPHA; target.BlendOp=D3D11_BLEND_OP_ADD;
        target.SrcBlendAlpha=D3D11_BLEND_ONE; target.DestBlendAlpha=D3D11_BLEND_ZERO; target.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        target.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        check(device->CreateBlendState(&blendDesc,transparent.out()),"Engine transparency");
        resize(horizontal,vertical);
    }
    void makeTarget(Target &output,int horizontal,int vertical,int sampling=1) {
        D3D11_TEXTURE2D_DESC desc={};
        desc.Width=horizontal; desc.Height=vertical; desc.ArraySize=1; desc.MipLevels=1; desc.SampleDesc.Count=sampling;
        desc.Format=hdr; desc.BindFlags=D3D11_BIND_RENDER_TARGET|(sampling==1?D3D11_BIND_SHADER_RESOURCE:0);
        check(device->CreateTexture2D(&desc,nullptr,output.image.out()),"HDR target");
        check(device->CreateRenderTargetView(output.image,nullptr,output.view.out()),"HDR view");
        if(sampling==1) check(device->CreateShaderResourceView(output.image,nullptr,output.input.out()),"HDR shader texture");
    }
    void resize(int horizontal,int vertical) {
        if(horizontal<4 || vertical<4 || !device) return;
        gpu->ClearState(); overlay.clear(); back.clear(); scene.clear(); msaa.clear(); low.clear(); blur.clear(); depth.clear();
        width=horizontal; height=vertical;
        check(chain->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0),"Window resize");
        check(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)back.image.out()),"Back buffer");
        check(device->CreateRenderTargetView(back.image,nullptr,back.view.out()),"Display target");
        float ratio=std::min(1.f,(software?768.f:1600.f)/width);
        wide=std::max(8,int(width*ratio)); tall=std::max(8,int(height*ratio));
        makeTarget(scene,wide,tall);
        if(samples>1) makeTarget(msaa,wide,tall,samples);
        makeTarget(low,wide/4,tall/4); makeTarget(blur,wide/4,tall/4);
        D3D11_TEXTURE2D_DESC desc={};
        desc.Width=wide; desc.Height=tall; desc.MipLevels=desc.ArraySize=1; desc.SampleDesc.Count=samples;
        desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT; desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        Handle<ID3D11Texture2D> zBuffer;
        check(device->CreateTexture2D(&desc,nullptr,zBuffer.out()),"Depth buffer");
        check(device->CreateDepthStencilView(zBuffer,nullptr,depth.out()),"Depth view");
        Handle<IDXGISurface> surface;
        check(back.image->QueryInterface(__uuidof(IDXGISurface),(void**)surface.out()),"HUD surface");
        auto properties=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
        check(factory->CreateDxgiSurfaceRenderTarget(surface,&properties,overlay.out()),"HUD graphics");
        overlay->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    void build(const Road &road) {
        City city; city.generate(road); offsets=city.chunks;
        D3D11_BUFFER_DESC desc={}; desc.ByteWidth=UINT(city.verts.size()*sizeof(Vertex));
        desc.BindFlags=D3D11_BIND_VERTEX_BUFFER; desc.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA initial={city.verts.data(),0,0};
        check(device->CreateBuffer(&desc,&initial,scenery.out()),"Track geometry"); stage=road.theme;
    }
    void viewport(int horizontal,int vertical) {
        D3D11_VIEWPORT port={0,0,float(horizontal),float(vertical),0,1}; gpu->RSSetViewports(1,&port);
    }
    void pass(Target &output,ID3D11PixelShader *shader,ID3D11ShaderResourceView *primary,ID3D11ShaderResourceView *secondary=nullptr) {
        ID3D11ShaderResourceView* inputs[]={primary,secondary};
        gpu->OMSetRenderTargets(1,&output.view.item,nullptr);
        gpu->PSSetShaderResources(0,2,inputs); gpu->PSSetShader(shader,nullptr,0);
        gpu->Draw(3,0);
        ID3D11ShaderResourceView* empty[]={nullptr,nullptr}; gpu->PSSetShaderResources(0,2,empty);
    }
    void draw(const Race &game) {
        if(stage!=game.road.theme) build(game.road);
        camera.follow(game); fleet.assemble(game,camera);
        const Craft &pilot=game.craft[0];
        Constants params={camera.pos,camera.lens,camera.side,float(width)/height,camera.up,game.clock,camera.front,float(stage),
            1.f/wide,1.f/tall,pilot.speed/123,pilot.thrust,game.flash,game.red,float(game.road.tunnel(pilot.dist)),float(game.screen==Screen::Hangar)};
        gpu->UpdateSubresource(constants,0,nullptr,&params,0,0);
        gpu->VSSetConstantBuffers(0,1,&constants.item); gpu->PSSetConstantBuffers(0,1,&constants.item);
        gpu->RSSetState(rasterizer); gpu->PSSetSamplers(0,1,&sampler.item);
        gpu->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        gpu->IASetInputLayout(nullptr); gpu->VSSetShader(screen,nullptr,0);
        gpu->OMSetDepthStencilState(zOff,0); gpu->OMSetBlendState(nullptr,nullptr,~0u);
        Target &world=samples==1?scene:msaa;
        viewport(wide,tall); pass(world,sky,backgrounds[stage]);
        gpu->OMSetRenderTargets(1,&world.view.item,depth);
        gpu->ClearDepthStencilView(depth,D3D11_CLEAR_DEPTH,1,0);
        gpu->OMSetDepthStencilState(zRead,0);
        gpu->IASetInputLayout(layout); gpu->VSSetShader(projected,nullptr,0); gpu->PSSetShader(paint,nullptr,0);
        gpu->PSSetShaderResources(0,1,&backgrounds[stage].item);
        UINT stride=sizeof(Vertex),offset=0;
        gpu->IASetVertexBuffers(0,1,&scenery.item,&stride,&offset);
        int begin=std::max(0,int(pilot.dist/50)),end=std::min(int(offsets.size())-1,begin+20);
        gpu->Draw(offsets[end]-offsets[begin],offsets[begin]);
        D3D11_MAPPED_SUBRESOURCE mapped={};
        if(fleet.verts.size()>120000) throw std::runtime_error("Vertex capacity");
        check(gpu->Map(moving,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Flight frame");
        memcpy(mapped.pData,fleet.verts.data(),fleet.verts.size()*sizeof(Vertex)); gpu->Unmap(moving,0);
        gpu->IASetVertexBuffers(0,1,&moving.item,&stride,&offset);
        gpu->OMSetBlendState(transparent,nullptr,~0u); gpu->Draw(UINT(fleet.verts.size()),0);
        gpu->OMSetRenderTargets(0,nullptr,nullptr);
        gpu->OMSetBlendState(nullptr,nullptr,~0u); gpu->OMSetDepthStencilState(zOff,0);
        if(samples>1) gpu->ResolveSubresource(scene.image,0,msaa.image,0,hdr);
        gpu->IASetInputLayout(nullptr); gpu->VSSetShader(screen,nullptr,0);
        viewport(wide/4,tall/4); pass(low,threshold,scene.input); pass(blur,blurX,low.input); pass(low,blurY,blur.input);
        viewport(width,height); pass(back,finalPass,scene.input,low.input);
        gpu->OMSetRenderTargets(0,nullptr,nullptr);
    }
};
