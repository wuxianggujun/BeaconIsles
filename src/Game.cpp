#include "Game.hpp"
#include <variant>
#ifdef __EMSCRIPTEN__
#include <emscripten/em_asm.h>
#endif

namespace isles {
C::Status Game::onEnter(Tina::GameStateEnterContext& ctx) {
    if (auto result=artbook.load(ctx); !result) { artbook.close(); return result; }
#ifdef __EMSCRIPTEN__
    journal.open(ctx.engineConfig().contentRoot.resolve("saves"));
#else
    if (touch) journal.open(ctx.engineConfig().contentRoot.resolve("saves"));
    else journal.open();
#endif
    sound.start(journal.data.muted);
    level=journal.data.current;
    board=from=Board(island());
    return {};
}
void Game::onExit(Tina::GameStateExitContext&) noexcept {
    try { savePending(); } catch (...) { journal.warning=true; }
    sound.stop();
    artbook.close();
}
void Game::savePending() {
    // A win may still be animating at exit. Once clearLevel runs, retry its
    // next-island snapshot without recording the winning move a second time.
    if (dirty && board.won(island())) clearLevel();
    else if (dirty || journal.needsRetry()) save();
}
void Game::save() {
    if (dirty) {
        journal.data.current=level;
        journal.data.trail=trail;
        dirty=false;
    }
    journal.flush();
#ifdef __EMSCRIPTEN__
    if (!journal.warning) EM_ASM({ Module['persistProgress'](); });
#endif
    if (journal.needsRetry()) delaySave=3.f;
}
void Game::stopWalking() {
    path.clear(); buffered.clear(); held=-1; repeat=0;
}
void Game::suspend() {
    if (suspended) return;
    suspended=true;
    taps.clear(); stopWalking();
    sound.suspend();
    if (page==Page::Playing && board.won(island())) { moveLeft=0; clearLevel(); }
    if (page==Page::Playing) change(Page::Pause);
    else savePending();
}
void Game::dispatchTap(const View& view) {
    if (taps.empty()) return;
    const auto tap=taps.front(); taps.pop_front();
    if (!tap) {
        if (page==Page::Home) quit=true;
        else act(Act::Escape);
        return;
    }
    // Commit a complete tap exactly once, even when down/up fall between two frames.
    pointer=view.toCanvas(tap->x,tap->y);
    int hot=buttons().hit(pointer);
    if(hot>=0) focus=hot;
    if(page!=Page::Clear || pageAge>.32f) act(Act::Click);
    pointer={-10000,-10000}; usingMouse=false;
}
Rect Game::pad(int d) const {
    const float x=d<2?1.f:-1.f, y=(d==0 || d==3)?-1.f:1.f;
    if(touch) return {166+x*65,746+y*54,126,104};
    return {157+x*49,772+y*31,91,58};
}
void Game::change(Page p,int choice) {
    stopWalking();
    guide.clear(); noteTime=0; pageAge=0; focus=choice; page=p;
    usingMouse=false;
    if (page==Page::Pause || page==Page::Home) savePending();
}
void Game::start(int index,bool resume) {
    auto steps=resume ? journal.data.trail : std::string{};
    level=index;
    history.clear(); effects.clear();
    board=Board(island()); facing=1;
    for (char ch:steps) {
        history.push_back({board,facing}); facing=int(keys.find(ch));
        (void)board.step(island(),facing);
    }
    trail=std::move(steps); from=board; moveLeft=0;
    change(Page::Playing);
    dirty=true; delaySave=.65f;
}
void Game::clearLevel() {
    auto& p=journal.data;
    p.record(level,int(trail.size()),board.star);
    p.current=std::min(level+1,count-1);
    p.trail.clear(); dirty=false;
    save(); change(Page::Clear); sound.play(Finish);
}

Buttons Game::buttons() const {
    Buttons list;
    auto column=[&](float x,float y,float width,float pitch,std::initializer_list<Text> labels) {
        for(auto s:labels) { list.add({x,y,width,pitch-12},s); y+=pitch; }
    };
    switch(page) {
        case Page::Home:
            column(363,477,348,74,{journal.data.trail.empty() && !journal.data.records[0].best ? L"启程" : L"继续旅途",L"群岛航图",L"守灯手册",L"退出游戏"});
            if(touch) list.add({1448,78,204,84},journal.data.muted?L"声音关":L"声音开");
            else list.add({1455,60,192,48},journal.data.muted?L"M  声音关":L"M  声音开");
            break;
        case Page::Map:
            for(int i=0;i<count;++i) list.add({380.f+210*(i%5),294.f+155*(i/5),185,130},levels[i].name);
            list.add({800,771,224,54},L"返回"); break;
        case Page::Pause:
            column(800,340,370,67,{L"继续游戏",L"重新开始",L"守灯手册",journal.data.muted?L"声音  关":L"声音  开",
                journal.data.calm?L"动态效果  关":L"动态效果  开",L"保存并返回首页"}); break;
        case Page::Help: list.add({800,755,280,58},L"知道了"); break;
        case Page::Playing:
            if(touch) {
                list.add({1015,65,139,86},L"撤销"); list.add({1166,65,139,86},L"重来");
                list.add({1317,65,139,86},L"提示"); list.add({1468,65,139,86},L"暂停"); break;
            }
            list.add({1024,62,130,53},L"Z  撤销"); list.add({1170,62,130,53},L"R  重来");
            list.add({1316,62,130,53},L"H  提示"); list.add({1470,62,149,53},L"Esc  暂停"); break;
        case Page::Clear:
            column(800,539,355,72,{level==count-1 ? L"抵达终点" : L"下一座岛",L"再玩一次",L"群岛航图"}); break;
        case Page::End: column(800,602,328,74,{L"回访群岛",L"返回首页"}); break;
    }
    return list;
}
void Game::choose(int button) {
    if(button<0 || button>=buttons().size) return;
    sound.play(Select);
    switch(page) {
        case Page::Home:
            if (!button) start(journal.data.current,true);
            else if (button==1) change(Page::Map,journal.data.current);
            else if (button==2) { previous=page; change(Page::Help); }
            else if (button==3) quit=true;
            else act(Act::Music);
            break;
        case Page::Map:
            if (button==count) change(Page::Home,1);
            else if (button<=journal.data.unlocked()) start(button,button==journal.data.current);
            else { notify(L"先点亮前一座岛的灯塔"); sound.play(Deny); }
            break;
        case Page::Help: change(previous,2); break;
        case Page::Playing:
            act(std::array{Act::Undo,Act::Reset,Act::Hint,Act::Escape}[button]); break;
        case Page::Pause:
            if (!button) change(Page::Playing);
            else if (button==1) start(level);
            else if (button==2) { previous=page; change(Page::Help); }
            else if (button==3) act(Act::Music);
            else if (button==4) act(Act::Calm);
            else change(Page::Home);
            break;
        case Page::Clear:
            if (!button) {
                if (level+1<count) start(level+1);
                else change(Page::End);
            } else if (button==1) start(level);
            else change(Page::Map,journal.data.current);
            break;
        case Page::End:
            if (button) change(Page::Home);
            else change(Page::Map,0);
            break;
    }
}
void Game::act(Act action) {
    auto& prefs=journal.data;
    if (action==Act::Stats) { showStats=!showStats; return; }
    if (action==Act::Calm || action==Act::Music) {
        if (action==Act::Calm) { prefs.calm=!prefs.calm; effects.clear(); }
        else { prefs.muted=!prefs.muted; sound.mute(prefs.muted); sound.play(Select); }
        if (!board.won(island()) || !dirty) save();
        return;
    }
    if (action==Act::Click) {
        usingMouse=true;
        int target=buttons().hit(pointer);
        if (target>=0) { choose(target); return; }
        if (page==Page::Playing && !board.won(island())) {
            for (int d=0;d<4;d++) {
                if (pad(d).contains(pointer)) { stopWalking(); buffered.push_back(d); return; }
            }
            click(pickCell(Layout(island(),false),pointer));
        }
        return;
    }
    usingMouse=false;
    if (action==Act::Escape) {
        switch(page) {
            case Page::Playing: if (!board.won(island())) change(Page::Pause); break;
            case Page::Pause: change(Page::Playing); break;
            case Page::Help: change(previous,2); break;
            case Page::Home: focus=3; break;
            case Page::Map: change(Page::Home,1); break;
            default: change(Page::Home); break;
        }
        return;
    }
    int d=int(action)-1;
    if (page!=Page::Playing) {
        if (action==Act::Confirm) {
            if (page!=Page::Clear || pageAge>.32f) choose(focus);
        } else if (d>=0 && d<4) {
            int n=buttons().size;
            if (page==Page::Map && (d==0 || d==2)) {
                if (focus==count) focus=(d==0?count-3:2);
                else if ((d==0 && focus<5) || (d==2 && focus>=count-5)) focus=count;
                else focus+=d==0?-5:5;
            } else focus=(focus+(d==0 || d==3 ? -1 : 1)+n)%n;
            sound.play(Select);
        }
        return;
    }
    if (board.won(island())) return;
    if (d>=0 && d<4) {
        path.clear(); held=d; repeat=.33f;
        if (buffered.size()<3) buffered.push_back(d);
    } else if (action==Act::Hint) toggleHint();
    else if (action==Act::Undo) undo();
    else if (action==Act::Reset) { start(level); sound.play(Back); }
}
void Game::click(int target) {
    if (target<0 || board.won(island())) return;
    stopWalking();
    if (board.occupied(target)) {
        for(int d=0;d<4;d++) if (board.hero+delta[d]==target) { buffered.push_back(d); return; }
        notify(L"先走到灯笼旁，再点击灯笼推一下"); return;
    }
    if(target==board.hero || island().at(target)=='_') return;
    int dest=target;
    if (island().at(target)=='p') {
        dest=int(island().grid.find('p')+island().grid.rfind('p'))-target;
        if(dest==board.hero) return;
    }
    path=walk(island(),board,dest);
    if (path.empty()) {
        if (island().at(target)=='E' && board.lit(island())<board.total()) notify(L"点亮全部灯座后才能进入灯塔");
        else if (island().at(target)=='b' && !board.lit(island())) notify(L"点亮任意一盏灯来架桥");
        else notify(L"无法直接走到这里");
        sound.play(Deny);
    }
}
void Game::move(int d) {
    const auto& l=island();
    from=board;
    if (!board.step(l,d)) {
        sound.play(Deny); stopWalking();
        if (l.at(board.hero+delta[d])=='E') notify(L"点亮全部灯座后才能进入灯塔");
        else if (board.occupied(board.hero+delta[d])) notify(L"这边推不动，试试换个方向");
        return;
    }
    history.push_back({from,facing}); facing=d;
    trail.push_back(keys[d]); dirty=true; delaySave=1.25f;
    noteTime=0; guide.clear();
    bool pushed=from.lamps!=board.lamps;
    bool teleport=from.hero+delta[d]!=board.hero;
    int target=board.hero;
    if(pushed) target=board.lamps[board.lamps[1]!=from.lamps[1]];
    duration=journal.data.calm ? .08f : (teleport?.26f:pushed?.205f:.15f);
    moveLeft=duration;
    sound.play(teleport?Portal:pushed?Push:Step);
    if (board.lit(l)>from.lit(l)) {
        sound.play(Light); effects.push_back({target,1,mint});
        if (board.lit(l)==board.total()) notify(L"灯塔已亮，走进塔门完成航行",3);
    }
    if (teleport) effects.push_back({board.hero,1,0xd79aff});
    if (board.star && !from.star) { sound.play(Star); effects.push_back({board.hero,1,gold}); }
    if (board.won(l)) { stopWalking(); effects.push_back({board.hero,1,gold}); }
}
void Game::undo() {
    stopWalking(); guide.clear(); effects.clear(); noteTime=0;
    if (history.empty()) { notify(L"已回到起点"); return; }
    auto last=history.back(); history.pop_back();
    board=from=last.before; facing=last.facing; trail.pop_back(); moveLeft=0;
    dirty=true; delaySave=1; sound.play(Back);
}
void Game::toggleHint() {
    stopWalking(); noteTime=0;
    if (guide.active || guide.direction!=-1 || guide.fallback) { guide.clear(); return; }
    guide.begin(board);
}
void Game::animate(float dt) {
    if (page!=Page::Pause && page!=Page::Help && !journal.data.calm) clock+=dt;
    pageAge+=dt; noteTime-=dt;
    if (!dirty && journal.needsRetry() && (delaySave-=dt)<=0) save();
    if (page!=Page::Playing && page!=Page::Clear && page!=Page::End) return;
    for(auto& e:effects) e.life-=dt*1.24f;
    std::erase_if(effects,[](auto e){ return e.life<=0; });
    if (page!=Page::Playing) return;
    guide.advance(island());
    moveLeft=std::max(0.f,moveLeft-dt);
    if (moveLeft<=0) {
        if (board.won(island())) { clearLevel(); return; }
        if (!buffered.empty()) {
            int dir=buffered.front(); buffered.pop_front(); move(dir);
        } else if (!path.empty()) {
            int dir=int(keys.find(path.front())); path.erase(0,1); move(dir);
        } else if (held>=0 && repeat<=0) { move(held); repeat=.125f; }
    }
    if (dirty && (delaySave-=dt)<=0 && !board.won(island())) save();
}
C::Status Game::updateFrame(Tina::FrameUpdateContext& ctx) {
    float raw=float(ctx.frameTiming().updateDelta.count()), dt=std::clamp(raw,0.f,.075f);
    frameTime+=raw; ++frames;
    if (frameTime>=.4f) { fps=frames/frameTime; frames=0; frameTime=0; }
    const auto window=ctx.primaryWindowMetrics();
    const auto& input=ctx.frameActions();
    if (window && (!window->focused || window->minimized)) {
        if (page==Page::Playing && board.won(island())) { moveLeft=0; clearLevel(); }
        if (page==Page::Playing && !board.won(island())) change(Page::Pause);
        sound.mute(true); sound.pump(); return {};
    }
    if(suspended) { sound.resume(); suspended=false; }
    sound.mute(journal.data.muted);
    if(touch && window) dispatchTap(View(window));
    // HTML5 can deliver an entire tap within one frame. Its slot still carries
    // the release position even though it is no longer marked present.
    const auto* p=input.pointerState(Tina::Platform::PrimaryPointerId);
    const bool tapped=p && !p->present && std::any_of(input.transitions.begin(),input.transitions.end(),[](const auto& event){
        auto action=std::get_if<Tina::InputActionTransition>(&event);
        return action && action->kind==Tina::InputActionTransitionKind::Started && action->action.value()==unsigned(Act::Click);
    });
    if (p && (p->present || tapped) && window &&
            window->logicalExtent.width && window->logicalExtent.height) {
        auto next=View(window).toCanvas(float(p->logicalX/window->logicalExtent.width),float(p->logicalY/window->logicalExtent.height));
        if (std::abs(p->deltaX)+std::abs(p->deltaY)>.01) usingMouse=true;
        pointer=next;
        if (usingMouse) { int hot=buttons().hit(pointer); if(hot>=0) focus=hot; }
    } else pointer={-10000,-10000};
    for(auto& changeEvent:input.transitions) {
        auto action=std::get_if<Tina::InputActionTransition>(&changeEvent);
        if (!action) { stopWalking(); continue; }
        if (action->kind==Tina::InputActionTransitionKind::Started) act(Act(action->action.value()));
    }
    if (tapped) { pointer={-10000,-10000}; usingMouse=false; }
    if (held>=0 && !input.isActive(Tina::InputActionId{unsigned(held+1)})) held=-1;
    repeat-=dt; animate(dt); sound.pump();
    if (quit) ctx.requestExitAfterFrame();
    return {};
}
} // namespace isles
