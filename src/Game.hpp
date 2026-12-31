#pragma once
#include "Canvas.hpp"
#include "Journal.hpp"
#include "Sound.hpp"
#include <deque>

namespace isles {
enum class Act : int { North=1, East, South, West, Confirm, Escape, Undo, Reset, Hint, Music, Calm, Click, Stats };
enum class Page { Home, Map, Help, Playing, Pause, Clear, End };
struct Button { Rect box; Text label; int id; };
struct Buttons {
    std::array<Button,18> data{};
    int size=0;
    void add(Rect box,Text label) { data[size]={box,label,size}; ++size; }
    int hit(Point p) const {
        for(int i=0;i<size;i++) if(data[i].box.contains(p)) return i;
        return -1;
    }
};
struct Burst { int cell; float life; Color color; };
struct UndoFrame { Board before; int facing; };

class Game final : public Tina::IGameState {
    friend struct SaveTests;
    friend struct PickingTests;
    friend struct TouchTests;
    ArtBook artbook;
    Sound sound;
    Journal journal;
    Guide guide;
    Page page=Page::Home, previous=Page::Home;
    int level=0, focus=0, facing=1, held=-1;
    Board board{levels[0]}, from{board};
    std::string trail, path;
    std::vector<UndoFrame> history;
    std::vector<Burst> effects;
    std::deque<int> buffered;
    Point pointer{-10000,-10000};
    const bool touch=false;
    bool suspended=false;
    // Normalized SurfaceView taps, consumed on the game thread at frame boundaries.
    std::deque<std::optional<Point>> taps;
    bool usingMouse=false, showStats=false, quit=false;
    bool dirty=false; // The live board has newer moves than the journal snapshot.
    float clock=0, pageAge=0, moveLeft=0, duration=.15f, repeat=0, noteTime=0, delaySave=0;
    float fps=0, frameTime=0;
    int frames=0;
    Text note;
    const Level& island() const { return levels[level]; }
    int rank() const { return 1+int(board.star)+int(board.star && trail.size()<=island().route.size()+2); }
    void notify(Text msg,float seconds=2.3f) { note=msg; noteTime=seconds; }
    void save();
    void savePending();
    void change(Page p,int choice=0);
    void start(int index,bool resume=false);
    void choose(int button);
    void act(Act action);
    void click(int target);
    void move(int d);
    void undo();
    void clearLevel();
    void toggleHint();
    void stopWalking();
    void animate(float dt);
    void dispatchTap(const View& view);
    Rect pad(int direction) const;
    Buttons buttons() const;
    float moveProgress() const { return std::clamp(1-moveLeft/duration,0.f,1.f); }
    Point lampFoot(const Layout& layout,int i) const;
    int pickCell(const Layout& layout,Point mouse) const;
    void drawWorld(Canvas& g, const Layout& layout) const;
    void drawMenu(Canvas& g) const;
    void drawHud(Canvas& g) const;
    void drawEffects(Canvas& g,const Layout& layout) const;
public:
    explicit Game(bool touchscreen=false):touch(touchscreen) {}
    void enqueueTap(std::optional<Point> tap) { if(taps.size()<8) taps.push_back(tap); }
    void suspend();
    C::Status onEnter(Tina::GameStateEnterContext& ctx) override;
    void onExit(Tina::GameStateExitContext&) noexcept override;
    C::Status updateFrame(Tina::FrameUpdateContext& ctx) override;
    C::Status extractRenderScene(Tina::RenderSceneExtractionContext& ctx) const override;
};
} // namespace isles
