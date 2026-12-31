#include "Game.hpp"

namespace isles {
namespace {
std::wstring two(int n) { return (n<10?L"0":L"")+std::to_wstring(n); }
void panel(Canvas& g,Rect r) {
    auto [x,y,w,h]=r;
    g.slab({x,y+8,w+8,h+4},0x041124,.54f);
    g.slab(r,0x9c865d);
    g.slab({x,y,w-4,h-4},navy);
    g.slab({x,y,w-20,h-20},ink);
    for(float sign:{-1.f,1.f}) g.sprite(art::Shine,{x+sign*(w*.5f-25),y-h*.5f+23},.29f,gold);
}
void button(Canvas& g,Button b,bool active,bool tiny=false) {
    auto [x,y,w,h]=b.box;
    g.slab({x,y+4,w,h},0x081c30,.72f);
    g.slab(b.box,active?cream:0x648086);
    g.slab({x,y,w-3,h-3},active?gold:0x16354b);
    if(active && !tiny) {
        g.sprite(art::Shine,{x-w*.5f+26,y},.29f,ink);
        g.sprite(art::Shine,{x+w*.5f-26,y},.29f,ink);
    }
    float size=tiny ? 20.f : 24.f;
    g.text(b.label,x,y,size,active?navy:cream,tiny?0.f:2.f);
}
void medals(Canvas& g,int earned,float x,float y,float space,float scale) {
    for(int i=0;i<3;i++) {
        Point p{x+(i-1)*space,y};
        if(i<earned) { g.haze(p,scale*165,gold,.33f); g.sprite(art::Spark,p,scale); }
        else g.sprite(art::Shine,p,scale*.88f,0x52778b);
    }
}
void subtitle(Canvas& g,Text txt,float x,float y) {
    auto span=g.width(txt,16,4)*.5f+22;
    for (float s:{-1.f,1.f}) {
        g.fill({x+s*(span+31),y,62,1.5f},gold,.55f);
        g.sprite(art::Shine,{x+s*span,y},.19f,gold);
    }
    g.text(txt,x,y,16,gold,4);
}
}
void Game::drawMenu(Canvas& g) const {
    auto b=buttons(); auto& p=journal.data;
    if (page==Page::Home) {
        g.stretch(art::Shade,{516,450,1032,g.view.h},0x06182f,.95f);
        if (g.view.w>1600) g.fill({-(g.view.w-1600)*.25f,450,(g.view.w-1600)*.5f,g.view.h},0x06182f,.95f);
        float x=363;
        g.sprite(art::Crest,{x,143},.78f);
        g.sprite(art::Title,{x,273},.87f,navy,.94f);
        g.sprite(art::Title,{x,266},.87f);
        g.sprite(art::Seal,{x+300,265},.65f);
        subtitle(g,L"BEACON  ISLES",x,365);
        if(p.records[0].best || !p.trail.empty()) {
            g.text(two(p.current+1)+L"   /   "+std::wstring(levels[p.current].name)+L"      "+std::to_wstring(p.medals())+L" / 45",x,415,18,white,1);
        }
#ifdef __EMSCRIPTEN__
        g.text(touch?L"点击按钮选择":L"方向键选择     Enter 确认     鼠标点击",x,782,19,pale,1);
#else
        g.text(touch?L"点击按钮选择     返回键退出":L"方向键选择     Enter 确认     鼠标点击",x,782,19,pale,1);
#endif
        g.text(L"POWERED BY  TINA   /   0.6.0",x,849,14,0x91bac6,3);
    } else {
        g.dim(.62f);
        if (page==Page::Map) {
            panel(g,{800,451,1152,761});
            subtitle(g,L"ISLAND  CHART",800,120);
            g.text(L"群岛航图",800,171,38,cream,6);
            for(int i=0;i<count;i++) {
                Rect box=b.data[i].box;
                auto [x,y,w,h]=box;
                bool access=i<=p.unlocked(), selected=i==focus;
                g.slab(box,selected?gold:access?0x457480:0x28435a);
                g.slab({x,y,w-5,h-5},selected?0x30546a:access?0x16394e:0x132e44);
                g.text(two(i+1),x,y-39,18,access?gold:0x728694,3);
                g.text(b.data[i].label,x,y-1,24,access?cream:0x7894a3,2);
                if(access) medals(g,p.records[i].medals(i),x,y+38,31,.31f);
                else g.text(L"未解锁",x,y+37,15,0x728694,3);
            }
            if (noteTime>0) g.text(note,800,708,20,gold);
            else if (focus<count && p.records[focus].best) {
                auto rec=p.records[focus];
                g.text(L"最佳  "+std::to_wstring(rec.best)+L" 步      收星最佳  "+
                    (rec.withStar?std::to_wstring(rec.withStar):L"--")+L" 步      三星目标  "+std::to_wstring(levels[focus].route.size()+2)+L" 步",800,708,19,mint);
            } else g.text(L"已获星章  "+std::to_wstring(p.medals())+L" / 45",800,708,21,gold);
            button(g,b.data[count],focus==count);
            return;
        }
        if (page==Page::Help) {
            panel(g,{800,450,975,792});
            subtitle(g,L"FIELD  NOTES",800,113);
            g.text(L"守灯手册",800,161,39,cream,6);
            const Text labels[]={L"护送浮灯",L"穿越群岛",L"霜面与云桥",L"星门",L"三星挑战",L"操作"};
            const Text lines[]={L"把每盏灯笼推上金色灯座，再走进亮起的灯塔。",
                L"点击空地行走，紧邻灯笼时点击它即可推一格。",
                L"冰会让灯滑行。点亮任意灯座，断桥就会升起。",
                L"走进紫色星门抵达另一端，灯笼无法穿越。",
                L"过关得一星，收集星芒再得一星，达标再得一星。",
                touch?L"点击左下方向键走一步，点击提示查看路线。":L"WASD 移动   Z 撤销   R 重来   H 提示   M 静音"};
            const art::Image icons[]={art::Lamp0,art::Keeper00,art::Ice,art::Portal,art::Spark,art::Crest};
            for(int i=0;i<6;i++) {
                float y=240+i*77.f;
                g.sprite(icons[i],{409,y+(i==0?21.f:i==1?26.f:0.f)},i==0?.46f:i==1?.39f:i==4?.56f:.36f);
                g.text(labels[i],482,y,22,gold,1,0); g.text(lines[i],647,y,21,cream,0,0);
                g.fill({800,y+39,825,1},0x517082,.46f);
            }
#ifdef __EMSCRIPTEN__
            g.text(touch?L"点击暂停可关闭声音和动态效果":L"方向键移动   鼠标右键撤销   Esc 暂停或继续游戏",800,693,18,pale);
#else
            g.text(touch?L"返回键暂停或继续游戏，暂停时可关闭声音和动态效果":L"手柄   十字键移动   下键确认   右键返回   左键撤销   上键提示",800,693,18,pale);
#endif
        } else if (page==Page::Pause) {
            panel(g,{800,450,590,658});
            subtitle(g,L"INTERMISSION",800,194);
            g.text(L"航行暂停",800,255,38,cream,5);
            g.text(journal.warning?L"本次进度仅保留在内存中":L"已保存当前步数与位置",800,732,17,pale,1);
        } else if(page==Page::Clear) {
            panel(g,{800,450,665,639});
            subtitle(g,L"BEACON  LIT",800,191);
            g.text(std::wstring(island().name)+L"  已点亮",800,252,38,cream,3);
            medals(g,rank(),800,344,98,.92f);
            g.text(L"本次  "+std::to_wstring(trail.size())+L" 步      最佳  "+std::to_wstring(p.records[level].best)+
                L" 步      目标  "+std::to_wstring(island().route.size()+2)+L" 步",800,428,22,cream);
            g.text(rank()==3?L"完美航行":!board.star?L"再来一次，沿途收集星芒":L"试试用更少的步数收集星芒",800,470,18,mint,2);
        } else if(page==Page::End) {
            panel(g,{800,450,798,676});
            g.sprite(art::Crest,{800,213},1.07f);
            g.text(p.medals()==count*3?L"群星归位":L"十五盏长明灯",800,332,52,cream,5);
            g.text(L"云海的另一端，最后一艘夜船也找到了归途。",800,415,24,pale);
            g.text(L"收获星章    "+std::to_wstring(p.medals())+L"  /  45",800,494,27,gold,3);
        }
    }
    for (int i=0;i<b.size;i++) button(g,b.data[i],i==focus,page==Page::Home && i==4);
}
void Game::drawHud(Canvas& g) const {
    const auto& l=island();
    auto b=buttons();
    g.slab({233,62,385,71},navy,.96f);
    g.text(two(level+1)+L"  /  15",123,62,19,gold,2);
    g.fill({196,62,2,35},gold,.43f);
    g.text(l.name,223,61,28,cream,4,0);
    g.slab({686,62,474,71},navy,.94f);
    g.sprite(art::Lamp1,{490,81},.47f);
    g.text(std::to_wstring(board.lit(l))+L" / "+std::to_wstring(board.total()),555,62,22,mint);
    g.sprite(board.star?art::Spark:art::Shine,{635,61},.48f,board.star?white:0x536e80);
    g.fill({677,62,2,35},pale,.32f);
    g.text(std::to_wstring(trail.size())+L" 步",748,62,trail.size()<1000?22.f:17.f,cream);
    g.text(L"目标 "+std::to_wstring(l.route.size()+2),854,62,18,gold);
    for(int i=0;i<b.size;i++) button(g,b.data[i],b.data[i].box.contains(pointer) && usingMouse,!touch);
    g.slab({800,819,875,72},navy,.94f);
    if (noteTime>0) g.text(note,800,819,23,gold,1);
    else if (guide.active) g.text(L"正在寻找路线",800,819,22,mint,3);
    else if (guide.direction>=0) {
        const Text direction[]={L"右上",L"右下",L"左下",L"左上"};
        g.text(std::wstring(guide.fallback?L"仅可通关    ":L"收星路线    ")+std::wstring(direction[guide.direction])+
               (touch?L"      再点提示可收起":L"      再按 H 可收起"),800,819,22,mint);
    } else if (guide.fallback) g.text(touch?L"这条路走不通了，点击撤销或重来":L"这条路走不通了，按 Z 撤销或按 R 重来",800,819,22,gold);
    else if(board.lit(l)==board.total()) g.text(L"灯塔已点亮，走进入口完成本关",800,819,22,mint,1);
    else g.text(touch && level==4?L"推错方向可以撤销，点击提示查看下一步":l.clue,800,819,22,cream,1);
    // Direction legend is also usable as a mouse D-pad.
    g.slab(touch?Rect{166,746,274,230}:Rect{157,772,206,150},navy,.86f);
    for(int i=0;i<4;i++) {
        auto box=pad(i);
        float x=box.x, y=box.y;
        if(touch) {
            bool hint=i==guide.direction;
            g.slab(box,hint?mint:0x22445b);
            g.text(std::array<Text,4>{L"右上",L"右下",L"左下",L"左上"}[i],x,y,27,hint?navy:cream,2);
            continue;
        }
        bool hot=box.contains(pointer) && usingMouse;
        if(hot) g.slab({x,y,86,54},0x346172);
        g.text(std::array<Text,4>{L"W",L"D",L"S",L"A"}[i],x,y,24,i==guide.direction?mint:cream);
    }
    g.sprite(art::Shine,touch?Point{166,746}:Point{157,772},.46f,gold);
    g.text(L"点击地面自动行走",1439,805,19,pale,1);
    g.text(touch?L"紧邻时点击推灯":L"右键撤销一步",1439,836,18,cream,1);
}
} // namespace isles
