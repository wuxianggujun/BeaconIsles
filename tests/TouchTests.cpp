#include "Game.hpp"
#include <iostream>
#include <stdexcept>

namespace isles {
struct TouchTests {
    static void check(bool ok, const char* why) { if(!ok) throw std::runtime_error(why); }
    static void run(unsigned width,unsigned height) {
        Game game(true);
        Tina::Platform::WindowMetricsSnapshot metrics{};
        metrics.framebufferExtent={width,height};
        View view(metrics);
        auto click=[&](Point p) {
            Point tap{std::round((p.x-800)*view.ppm+width*.5f)/width,
                      std::round((p.y-450)*view.ppm+height*.5f)/height};
            check(tap.x>=0 && tap.x<=1 && tap.y>=0 && tap.y<=1,"target off screen");
            game.enqueueTap(tap); game.dispatchTap(view);
        };
        auto button=[&](int n) {
            auto b=game.buttons(); check(n>=0 && n<b.size,"missing button");
            click({b.data[n].box.x,b.data[n].box.y});
        };
        auto back=[&] { game.enqueueTap(std::nullopt); game.dispatchTap(view); };
        auto wait=[&] { for(int n=0;n<16;++n) game.animate(.05f); };
        button(0);
        check(game.page==Page::Playing,"home");
        click(Layout(game.island(),false).cell(game.board.lamps[0],55)); wait();
        check(game.trail=="W","direct tap push");
        button(0); check(game.trail.empty(),"undo");
        button(2); wait(); check(game.guide.direction>=0,"hint");
        button(1); check(game.guide.direction<0,"reset");
        back(); check(game.page==Page::Pause,"system back");
        button(2); check(game.page==Page::Help,"help");
        back(); button(0); check(game.page==Page::Playing,"resume");
        game.enqueueTap(Point{.5f,.5f}); game.suspend();
        check(game.taps.empty() && game.page==Page::Pause,"background cancels queued tap");
        game.suspended=false; button(0);
        for(int i=0;i<count;++i) {
            check(game.level==i && game.page==Page::Playing,"level index");
            for(char key:levels[i].route) {
                Rect pad=game.pad(int(keys.find(key)));
                click({pad.x,pad.y}); wait();
            }
            check(game.page==Page::Clear && game.rank()==3,"touch route");
            button(0);
        }
        check(game.page==Page::End && game.journal.data.medals()==45,"full campaign");
        button(1); back(); check(game.quit,"exit");
        std::cout<<width<<"x"<<height<<" touch, lifecycle, 15 islands and 45 medals OK\n";
    }
};
}
int main() {
    try {
        isles::TouchTests::run(2400,1080);
        isles::TouchTests::run(1280,720);
        isles::TouchTests::run(2048,1536);
    } catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n'; return 1; }
}
