#include "Game.hpp"

namespace isles {
namespace {
float wave(float t) { return .5f+.5f*std::sin(t); }
float smooth(float z) { return z*z*(3-2*z); }
constexpr float beaconHeight=109.f;
Point sparkCenter(const Layout& layout,int cell,float t) {
    return layout.cell(cell,43+7*std::sin(t*2));
}
Point between(Point a,Point b,float t) { return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t)}; }
Point offset(Point p,float x,float y) { return {p.x+x,p.y+y}; }
constexpr art::Image keeper[2][3]={{art::Keeper00,art::Keeper01,art::Keeper02},{art::Keeper10,art::Keeper11,art::Keeper12}};
constexpr art::Image stones[]={art::Rock0,art::Rock1,art::Rock2};
constexpr art::Image cliff[]={art::Cliff0,art::Cliff1,art::Cliff2,art::Cliff3};
constexpr art::Image tile[]={art::Tile0,art::Tile1,art::Tile2,art::Tile3};
}

Point Game::lampFoot(const Layout& layout,int i) const {
    return between(layout.cell(from.lamps[i]),layout.cell(board.lamps[i]),smooth(moveProgress()));
}

// Hover and click must agree even when a sprite extends beyond its ground diamond.
int Game::pickCell(const Layout& layout,Point mouse) const {
    const auto& l=island();
    const float s=layout.scale;
    auto over=[&](Point foot,float width,float height) {
        return Rect{foot.x,foot.y-height*s*.5f,width*s,height*s}.contains(mouse);
    };
    int tower=int(l.grid.find('E'));
    // The lit beacon is drawn over the lantern behind it on 澄镜. Keep the
    // lantern clickable outside the small bright center of the beacon.
    if(board.lit(l)==board.total()) {
        Point light=layout.cell(tower,beaconHeight);
        if(std::abs(mouse.x-light.x)+std::abs(mouse.y-light.y)<=16*s) return tower;
    }
    for(int i=0;i<board.total();++i)
        if(over(lampFoot(layout,i),72,81)) return board.lamps[i];
    if(!board.star) {
        int star=int(l.grid.find('*'));
        Point center=sparkCenter(layout,star,clock);
        // The four tips of the spark, excluding its much larger glow.
        if(std::abs(mouse.x-center.x)/25+std::abs(mouse.y-center.y)/33<=s) return star;
    }
    if(over(layout.cell(tower),56,145)) return tower;
    return layout.pick(mouse);
}

void Game::drawWorld(Canvas& g,const Layout& layout) const {
    const auto& l=island();
    float size=layout.scale, t=clock;
    float z=moveProgress();
    float ease=smooth(z);
    bool quiet=journal.data.calm;
    bool home=page==Page::Home;
    bool moving=moveLeft>0 && from.hero!=board.hero;
    int light=board.lit(l);
    bool open=light==board.total();
    float span=std::max(g.view.w/1920,g.view.h/1080)*1.027f;
    Color palette=level<5?white:level<10?0xcfeaff:0xdbb3ff;
    g.quad(g.backdrop,{800+std::sin(.11f*t)*9,450+std::cos(.095f*t)*6,1920*span,1080*span},palette,1);
    if (level>=10) g.dim(.19f);
    for(int i=0;i<8;i++) {
        float x=std::fmod(2500+i*93+t*23,1900.f)-160;
        float y=204+i*7+26*std::sin(i*3.7f+t*.24f);
        g.stretch(art::Bird,{x,y,23.f+i*.7f,5+wave(t*4+i*.8f)*16},0x183c53,.64f);
    }
    for(int i=0;i<8;++i) {
        float x=std::fmod(i*389.f+6*t,2300.f)-380;
        g.stretch(art::Mist,{x,603.f+(i*117)%256,540.f+(i*77)%194,170.f},0xc5f2f5,.23f);
    }
    for(int i=0;i<68;i++) {
        float x=(i*277%1600)+19*std::sin(i+t*.54f), y=float((i*193)%915)-17*std::sin(i*2+t*.79f);
        float f=wave(i*3.45f+t*(1.2f+i%3*.38f));
        g.sprite(art::Shine,{x,y},.05f+.13f*f,gold,.15f+.74f*f,false,true);
    }
    if (level>=10) {
        for(int j=0;j<3;++j) {
            float x=230.f+j*545, y=205.f+51*std::sin(t*.34f+j*2.4f);
            g.stretch(art::Glow,{x,y,1080,340},j==1?0xa486fe:0x5dffcc,.36f,false,true,-.23f);
        }
    }
    for(int p=0;p<100;++p) {
        if(l.at(p)=='_' || l.at(p)=='b') continue;
        if(l.at(p+1)!='_' && l.at(p+10)!='_') continue;
        auto foot=layout.cell(p);
        g.sprite(cliff[(p*7+level)%4],foot,size);
        if ((p+level)%4==1 && l.at(p+10)=='_') {
            Point water=offset(foot,-43*size,28*size);
            g.sprite(art::Fall,water,size*.86f,0x9af3ff,.8f);
            for (int i=0;i<6;i++) {
                float q=std::fmod(i*.19f+t*.67f,1.f);
                g.stretch(art::Round,{water.x+(i*37%28-15)*size,water.y+q*180*size,2*size,23*size},white,.83f*(1-q));
            }
        }
    }
    for (int row=0;row<18;row++) for(int x=0;x<=row;x++) {
        int p=(row-x)*10+x;
        if (x>8 || l.at(p)=='_') continue;
        char cell=l.at(p);
        Point foot=layout.cell(p);
        if (cell=='b') {
            auto shift=light?0.f:7.f;
            if (moving && from.lit(l)==0 && light) shift=70*(1-ease);
            g.sprite(light?art::Bridge1:art::Bridge0,offset(foot,0,shift*size),size);
            if (!light) g.sprite(art::Shine,foot,.25f*size,gold,.6f);
            continue;
        }
        g.sprite(cell=='~'?art::Ice:tile[(p*3+level)%4],foot,size*1.008f,level<5?white:level<10?0xcbeaff:0xffdcf5);
    }
    int hover=usingMouse && page==Page::Playing ? pickCell(layout,pointer) : -1;
    if(l.at(hover)!='_' && l.at(hover)!='#') g.sprite(art::Focus,layout.cell(hover),size,cream,.88f);
    // Render the queued walk including portal destinations without changing the live board.
    Board ghost=board;
    for(char key:path) {
        if(!ghost.step(l,int(keys.find(key)),false)) break;
        g.sprite(art::Round,layout.cell(ghost.hero),size*.25f,cream,.9f);
    }
    for(int p=0;p<100;++p) {
        auto foot=layout.cell(p); char c=l.at(p);
        if(c=='_') continue;
        if(c=='+' || c=='p') {
            bool purple=c=='p', live=board.occupied(p);
            auto color=purple?0xcc84ff:live?mint:gold;
            g.sprite(purple?art::Portal:live?art::Live:art::Socket,foot,size);
            g.haze(foot,166*size,color,.26f+.22f*wave(3*t+p));
            if (purple) for (int i=0;i<8;i++) {
                float a=t*2+i*.785f;
                g.sprite(art::Shine,offset(foot,37*size*std::cos(a),size*(14*std::sin(a)-std::fmod(22*t+7*i,44.f))),.143f*size,color,.94f,false,true);
            }
        }
        if((c=='.' || c=='@') && (l.at(p+10)=='_' || l.at(p-1)=='_') && p%3!=1) {
            bool left=l.at(p-1)=='_';
            g.sprite(art::Tuft,offset(foot,-41*size,(left?-11:17)*size),size*(.61f+.05f*wave(t+p)));
        }
        if(c=='*' && !board.star) {
            g.sprite(art::Shadow,foot,.51f*size,ink,.48f);
            auto top=sparkCenter(layout,p,t);
            g.haze(top,176*size,gold,.56f);
            g.sprite(art::Spark,top,.67f*size);
        }
    }
    struct Item { Point point; int cell, type; };
    std::array<Item,103> items{};
    int n=0;
    for(int p=0;p<100;++p) if(l.at(p)=='#' || l.at(p)=='E') items[n++]={layout.cell(p),p,0};
    for(int i=0;i<board.total();i++) {
        items[n++]={lampFoot(layout,i),board.lamps[i],1};
    }
    bool warp=moving && from.hero+delta[facing]!=board.hero;
    auto player=warp ? layout.cell(z<.5f?from.hero:board.hero) : between(layout.cell(from.hero),layout.cell(board.hero),ease);
    items[n++]={player,board.hero,2};
    std::stable_sort(items.begin(),items.begin()+n,[](auto a,auto b){ return a.point.y<b.point.y; });
    for(int i=0;i<n;i++) {
        const auto [foot,p,type]=items[i];
        float x=foot.x,y=foot.y;
        auto starPos=layout.cell(int(l.grid.find('*')));
        bool blocking=!board.star && starPos.y<y && starPos.y>y-156*size && std::abs(starPos.x-x)<72*size;
        for(int j=0;j<n;j++) if(items[j].type!=0 && items[j].point.y<y && items[j].point.y>y-156*size &&
            std::abs(items[j].point.x-x)<72*size) blocking=true;
        float alpha=blocking?.43f:1;
        if (type==0 && l.at(p)=='#') {
            int kind=(p*13+level)%3;
            g.sprite(art::Shadow,foot,size,ink,.69f);
            g.sprite(stones[kind],foot,(kind==0?.95f:.80f)*size,white,alpha);
        } else if (type==0) {
            g.sprite(art::Shadow,foot,1.24f*size,ink,.69f);
            g.sprite(open?art::Tower1:art::Tower0,foot,.9f*size,white,alpha);
            if(open) {
                Point lightPos=layout.cell(p,beaconHeight);
                g.haze(lightPos,248*size,gold,.8f);
                g.sprite(art::Shine,lightPos,size*.65f,cream,.8f,false,true);
                if(!board.won(l)) g.sprite(art::Arrow,{x,y-size*(196+6*std::sin(4*t))},.48f*size);
            }
        } else if(type==1) {
            bool live=l.at(p)=='+';
            g.sprite(art::Shadow,foot,.84f*size,ink,.7f);
            g.sprite(live?art::Lamp1:art::Lamp0,offset(foot,0,-3*size),size*.92f,white,alpha);
            g.haze({x,y-40*size},163*size,live?mint:0xff8228,.34f+.1f*std::sin(4*t+p));
        } else {
            float jump=(moving && !quiet)?std::sin(3.14159f*z)*14:0;
            int frame=(moving || (home && wave(t*2)>.9f)) ? 1+(int(history.size())%2) : 0;
            float shrink=warp?std::abs(1-2*z):1;
            g.sprite(art::Shadow,foot,.63f*size,ink,.62f);
            if (shrink>.01f) g.sprite(keeper[facing==0 || facing==3][frame],
                {x,y-(jump+2+std::sin(2.9f*t)*1.9f)*size},size*.82f*shrink,white,1,facing>=2);
        }
    }
    if (page==Page::Playing && guide.direction>=0) {
        Point q=layout.cell(board.hero+delta[guide.direction]);
        g.sprite(art::Focus,q,size,mint); g.haze(q,size*170,mint,.4f);
        g.sprite(art::Arrow,offset(q,0,-size*(113+10*std::sin(t*5))),size*.84f);
    }
    if (!quiet) {
        drawEffects(g,layout);
        for(int i=0;i<48;i++) {
            float x=std::fmod(1800+i*241.f+19*t+27*std::sin(t+i),1800.f)-100;
            float y=std::fmod(i*173.f+(level<5?44:26)*t,1050.f)-90;
            if (level<5) {
                g.stretch(art::Round,{x,y,4+3*wave(t+i),11},i%2?0xffbc58:0xff8255,.65f,false,false,i+t);
            } else if (level<10) g.sprite(art::Round,{x,y},.065f+.08f*wave(i*8.f),white,.63f);
            else { g.sprite(art::Shine,{x,900-y},.14f,mint,.68f,false,true,t+i); g.haze({x,900-y},32,mint,.36f); }
        }
    }
}

void Game::drawEffects(Canvas& g,const Layout& layout) const {
    for (auto& e:effects) {
        Point center=layout.cell(e.cell,34);
        for(int i=0;i<24;i++) {
            float a=i*2.4f, u=1-e.life, r=(64+(i%5)*21)*u;
            auto p=offset(center,std::sin(a)*r,std::cos(a)*r-150*u+108*u*u);
            g.sprite(art::Shine,p,(.10f+i%4*.058f)*e.life,e.color,e.life,false,true,a+u);
        }
    }
}

C::Status Game::extractRenderScene(Tina::RenderSceneExtractionContext& ctx) const {
    auto& writer=ctx.renderSceneWriter();
    View view(ctx.primaryWindowMetrics());
    Layout layout(island(),page==Page::Home);
    if (auto r=writer.setCamera2D({.stableCameraKey=1,.worldWidth=view.w,.worldHeight=view.h,
            .actualPixelsPerMeter=view.ppm,.isometricProjection=layout.iso}); !r) return r;
    std::array<R::Sprite2DPointLight,3> lights{};
    int n=0;
    if (page==Page::Playing || page==Page::Home) {
        for(int p:board.lamps) if (p>=0) {
            auto pos=layout.cell(p,39);
            bool on=island().at(p)=='+';
            float k=.23f+.04f*std::sin(clock*4+p);
            lights[n++]={pos.x-800,450-pos.y,155*layout.scale,0.f,on?.035f:k,on?k:k*.52f,on?k*.77f:.028f};
        }
        if(board.lit(island())==board.total()) {
            auto b=layout.cell(int(island().grid.find('E')),95);
            lights[n++]={b.x-800,450-b.y,190*layout.scale,0.f,.33f,.26f,.08f};
        }
    }
    if(auto r=writer.setSprite2DLighting({.pointLights=std::span(lights).first(n),.ambientScale=1.f}); !r) return r;
    auto atlas=artbook.acquire(ctx.frameResourceSink(),false);
    if (!atlas) return C::failure(atlas.error());
    auto sky=artbook.acquire(ctx.frameResourceSink(),true);
    if (!sky) return C::failure(sky.error());
    Canvas canvas{writer,*atlas,*sky,view};
    drawWorld(canvas,layout);
    if (page==Page::Playing) drawHud(canvas);
    else drawMenu(canvas);
    if(journal.warning || journal.recovered || !sound.available()) {
        canvas.slab({800,881,560,33},ink,.93f);
        canvas.text(journal.warning?L"写入不可用，现有存档将被保留":journal.recovered?L"已从备份恢复进度":L"音频设备不可用，已进入静音模式",800,881,17,cream);
    }
    if(showStats) {
        auto msg=L"TINA  0.6.0    /    "+std::to_wstring(int(fps+.5f))+L"  FPS    /    "+std::to_wstring(canvas.order)+L"  SPRITES    /    "+std::to_wstring(n)+L"  LIGHTS";
        canvas.slab({800,17,590,32},navy,.94f); canvas.text(msg,800,17,16,mint,1);
    }
    return std::move(canvas.status);
}
} // namespace isles
