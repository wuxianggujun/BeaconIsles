#pragma once
#include "Puzzle.hpp"
#include "Atlas.inc"
#include <tina/asset/AssetSystem.hpp>
#include <tina/asset/AssetTypedViews.hpp>
#include <tina/asset/Sprite2DBindingRegistry.hpp>
#include <tina/runtime/GameState.hpp>
#include <tina/runtime/PhaseContexts.hpp>
#include <tina/runtime/EngineConfig.hpp>
#include <tina/render/RenderScene.hpp>
#include <cmath>

namespace isles {
namespace R=Tina::Render;
namespace A=Tina::Asset;
namespace C=Tina::Core;
using Color=unsigned;
constexpr Color white=0xffffff, cream=0xfff1c7, gold=0xffcb70, mint=0x82f9d6,
                ink=0x10283e, navy=0x0b1e33, pale=0xc5dfe3;
struct Point { float x=0,y=0; };
struct Rect {
    float x,y,w,h;
    bool contains(Point p) const { return std::abs(p.x-x)<=w/2 && std::abs(p.y-y)<=h/2; }
};
struct View {
    float w=1600,h=900, ppm=1;
    explicit View(const std::optional<Tina::Platform::WindowMetricsSnapshot>& window) {
        if (!window) return;
        auto fb=window->framebufferExtent;
        if (!fb.width || !fb.height) return;
        ppm=std::min(fb.width/1600.f,fb.height/900.f);
        w=fb.width/ppm; h=fb.height/ppm;
    }
    Point toCanvas(float u, float v) const { return {800+(u-.5f)*w,450+(v-.5f)*h}; }
};

struct Layout {
    R::IsometricProjection2D iso;
    float scale;
    Point origin;
    Layout(const Level& l,bool title) {
        float xmin=1e5f,xmax=-1e5f,ymin=1e5f,ymax=-1e5f;
        for(int p=0;p<100;p++) if (l.at(p)!='_') {
            float x=float(p%10-p/10)*90, y=float(p%10+p/10)*45;
            xmin=std::min(xmin,x-90); xmax=std::max(xmax,x+90);
            ymin=std::min(ymin,y-(l.at(p)=='E'?172.f:l.at(p)=='#'?135.f:89.f));
            ymax=std::max(ymax,y+113);
        }
        scale=std::min({1.10f,(title?830.f:1140.f)/(xmax-xmin),(title?610.f:640.f)/(ymax-ymin)});
        origin={(title?1110.f:800.f)-(xmax+xmin)*.5f*scale,(title?485.f:445.f)-(ymax+ymin)*.5f*scale};
        iso={180*scale,90*scale,scale,900};
    }
    Point cell(int p,float z=0) const {
        auto q=iso.project({-float(p/10),-float(p%10),z});
        return {origin.x+q.x, origin.y-q.y};
    }
    int pick(Point mouse) const {
        auto q=iso.unproject({mouse.x-origin.x,origin.y-mouse.y});
        int col=int(std::round(-q.y)), row=int(std::round(-q.x));
        return row<0 || row>=10 || col<0 || col>=10 ? -1 : 10*row+col;
    }
};

class ArtBook {
    std::optional<A::AssetSystem> assets;
    mutable std::optional<A::Sprite2DBindingRegistry> bindings;
    A::AssetHandle sheet{}, sky{};
public:
    C::Status load(Tina::GameStateEnterContext& ctx) {
        auto path=ctx.engineConfig().contentRoot.resolve("content");
        if (!path) return C::failure(path.error());
        auto a=A::AssetSystem::Create({.initialAssetReserve=2,.memoryResource=std::pmr::get_default_resource(),.requireTypedPayloads=true});
        if (!a) return C::failure(a.error());
        assets.emplace(std::move(*a));
        if (auto bind=assets->openAndBindCatalog(*path); !bind) return bind;
        auto all=assets->load({});
        if (!all) return C::failure(all.error());
        auto& device=ctx.renderDevice();
        auto registry=A::Sprite2DBindingRegistry::Create(*assets,device,{.initialTextureReserve=2});
        if (!registry) return C::failure(registry.error());
        bindings.emplace(std::move(*registry));
        for (auto handle:*all) {
            auto file=assets->tryGet(handle);
            if (!file) return C::failure(C::CoreErrorCode::Internal,"Missing published texture");
            auto tex=A::parseTexture2DFromCooked(*file);
            if (!tex) return C::failure(tex.error());
            if (tex->pixelFormat!=Tina::AssetFormat::Texture2DPixelFormat::Rgba8Unorm)
                return C::failure(C::CoreErrorCode::InvalidArgument,"Expected RGBA8 artwork");
            if (tex->width==2048 && tex->height==2048) sheet=handle;
            else if (tex->width==1920 && tex->height==1080) sky=handle;
            else return C::failure(C::CoreErrorCode::InvalidArgument,"Unexpected artwork dimensions");
            // The Sprite2D pass writes display bytes directly. Use level zero to prevent atlas bleed.
            const R::Texture2DUploadLevel base{tex->width,tex->height,tex->basePixels()};
            auto gpu=device.createTexture2D({.colorSpace=R::GpuTextureColorSpace::Linear,
                .sampler={.wrapU=R::GpuTextureWrapMode::Clamp,.wrapV=R::GpuTextureWrapMode::Clamp},
                .levels=std::span(&base,1)});
            if (!gpu) return C::failure(gpu.error());
            auto key=bindings->registerTextureBinding(handle,*gpu);
            if (!key) { R::FramePin pin; (void)device.retireTexture2D(*gpu,pin); return C::failure(key.error()); }
        }
        if (!sky || !sheet || all->size()!=2) return C::failure(C::CoreErrorCode::InvalidArgument,"Incomplete art catalog");
        return {};
    }
    void close() noexcept {
        if (bindings) { (void)bindings->retireAllTextureBindings(); bindings.reset(); }
        if (assets) { (void)assets->drainGpuRetirements(); assets.reset(); }
    }
    C::Result<R::FrameResourceRef> acquire(R::FrameResourceSink& sink,bool horizon) const {
        return bindings->internSpriteFrameResource(horizon?sky:sheet,sink);
    }
};

// Top-left positive Y on the design canvas, positive Y up in the Tina camera.
struct Canvas {
    R::RenderSceneWriter& writer;
    R::FrameResourceRef atlas, backdrop;
    View view;
    C::Status status{};
    int order=0;
    void quad(R::FrameResourceRef texture,Rect box, Color rgb,float opacity,
              float u0=0,float v0=0,float u1=1,float v1=1,bool mirror=false,bool glow=false,float angle=0) {
        if (!status || opacity<=0 || box.w<=0 || box.h<=0) return;
        auto c=C::ColorRgba::fromBytes((rgb>>16)&255,(rgb>>8)&255,rgb&255);
        c.alpha=std::min(opacity,1.f);
        ++order;
        status=writer.addSprite2D({.texture=texture,.stableEntityKey=C::u64(order),
            .quad=R::makeSprite2DQuad({.positionX=box.x-800,.positionY=450-box.y,
                .rotationRadians=-angle,.widthMeters=box.w,.heightMeters=box.h}),
            .u0=u0,.v0=v0,.u1=u1,.v1=v1,.orderInLayer=order,.colorTransform={.multiply=c},
            .blendMode=glow?C::BlendMode::Additive:C::BlendMode::PremultipliedAlpha,.flipX=mirror});
    }
    void stretch(art::Image a,Rect box,Color c=white,float opacity=1,bool mirror=false,bool glow=false,float angle=0) {
        constexpr float k=1.f/2048;
        quad(atlas,box,c,opacity,(a.x+.5f)*k,(a.y+.5f)*k,(a.x+a.w-.5f)*k,(a.y+a.h-.5f)*k,mirror,glow,angle);
    }
    void sprite(art::Image a,Point p,float scale=1,Color c=white,float opacity=1,bool mirror=false,bool glow=false,float angle=0) {
        stretch(a,{p.x+(a.w*.5f-a.ax)*scale,p.y+(a.h*.5f-a.ay)*scale,a.w*scale,a.h*scale},c,opacity,mirror,glow,angle);
    }
    void fill(Rect box,Color c,float opacity=1) { stretch(art::Square,box,c,opacity); }
    void dim(float opacity) { fill({800,450,view.w,view.h},navy,opacity); }
    void haze(Point p,float diameter,Color c,float opacity) { stretch(art::Glow,{p.x,p.y,diameter,diameter},c,opacity,false,true); }
    void slab(Rect box,Color color,float opacity=1) {
        auto [x,y,w,h]=box;
        float n=std::min(12.f,h*.16f);
        fill({x,y,w-2*n,h},color,opacity);
        for (float s:{-1.f,1.f}) fill({x+s*(w-n)*.5f,y,n,h-2*n},color,opacity);
    }
    static const art::Glyph& glyph(wchar_t code) {
        auto i=std::lower_bound(std::begin(art::glyphs),std::end(art::glyphs),int(code),
            [](auto& a,int k) {return a.code<k;});
        return i!=std::end(art::glyphs) && i->code==code ? *i : art::glyphs[0];
    }
    static float width(Text s,float size,float tracking=0) {
        float w=0;
        for(auto c:s) w+=glyph(c).advance*size/44.f+tracking;
        return w-tracking;
    }
    void text(Text s,float x,float y,float size,Color color=cream,float tracking=0,float align=.5f,float opacity=1) {
        x-=width(s,size,tracking)*align;
        for(auto c:s) {
            auto& g=glyph(c);
            float advance=g.advance*size/44.f;
            if(c!=L' ') sprite(g.img,{x+advance*.5f,y},size/44.f,color,opacity);
            x+=advance+tracking;
        }
    }
};
} // namespace isles
