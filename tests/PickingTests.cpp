#include "Game.hpp"
#include <iostream>
#include <stdexcept>

namespace isles {
struct PickingTests {
    static void check(bool ok,const Game& game,const char* what) {
        if(!ok) throw std::runtime_error("island "+std::to_string(game.level+1)+
            " after "+game.trail+" / "+what);
    }

    // Round to a whole logical mouse pixel before converting to the game's canvas.
    struct Window {
        unsigned width,height,ratio;
        Point sample(Point screen) const {
            const float scale=std::min(width/1600.f,height/900.f);
            float x=std::round(width*.5f+(screen.x-800)*scale);
            float y=std::round(height*.5f+(screen.y-450)*scale);
            Tina::Platform::WindowMetricsSnapshot metrics{};
            metrics.logicalExtent={width,height};
            metrics.framebufferExtent={width*ratio,height*ratio};
            return View(metrics).toCanvas(x/width,y/height);
        }
    };

    static int campaign(Window window) {
        int moves=0;
        for(int i=0;i<count;++i) {
            Game game; // No Desktop host, save store or audio device.
            game.start(i);
            const Level& l=game.island();
            const Layout map(l,false);
            int star=int(l.grid.find('*'));
            for(auto [time,height]:{std::pair{0.f,43.f},std::pair{.7853982f,50.f},std::pair{2.3561945f,36.f}}) {
                game.clock=time;
                Point center=window.sample(map.cell(star,height));
                if(height==50) check(map.pick(center)!=star,game,"peak must cross diamond edge");
                check(game.pickCell(map,center)==star,game,"floating star");
                check(game.pickCell(map,window.sample(map.cell(star,height+25)))==star,game,"star tip");
            }
            for(int p=0;p<100;++p) if(l.at(p)!='_') {
                check(map.pick(window.sample(map.cell(p)))==p,game,"isometric ground projection");
            }
            // Supply clicks only. Compare the live movement queue with each authored step.
            Board expected(l);
            size_t step=0;
            for(char key:l.route) {
                int d=int(keys.find(key)), target=expected.hero+delta[d];
                game.clock=.7853982f;
                float height=expected.occupied(target)?60.f:l.at(target)=='E'?110.f:
                    l.at(target)=='*' && !expected.star?50.f:0.f;
                if(l.at(target)=='E') {
                    for(int lamp:expected.lamps) if(lamp>=0) {
                        check(game.pickCell(map,window.sample(map.cell(lamp,60)))==lamp,game,"exposed lantern at exit");
                    }
                }
                game.pointer=window.sample(map.cell(target,height));
                check(game.pickCell(map,game.pointer)==target,game,"click target");
                game.act(Act::Click);
                check(expected.step(l,d),game,"authored step");
                for(int frame=0;frame<8;++frame) game.animate(.05f);
                ++step;
                check(game.board.hero==expected.hero && game.board.lamps==expected.lamps &&
                    game.board.star==expected.star && game.trail==l.route.substr(0,step),game,"movement from click");
                ++moves;
            }
            check(game.page==Page::Clear && game.trail==l.route && game.rank()==3,game,"three-star finish");
        }
        return moves;
    }

    static void motion() {
        Game game;
        game.start(0);
        Layout map(game.island(),false);
        int star=int(game.island().grid.find('*'));
        game.clock=.7853982f;
        game.pointer=map.cell(star,50);
        auto lamps=game.board.lamps;
        game.act(Act::Click);
        check(game.path.size()>1,game,"multi-step walk to star");
        for(int i=0;i<40;++i) game.animate(.05f);
        check(game.board.star && game.board.hero==star && game.board.lamps==lamps,game,"collect without pushing");
        check(game.pickCell(map,game.pointer)==map.pick(game.pointer),game,"collected star no longer intercepts clicks");

        game.start(5);
        Layout ice(game.island(),false);
        Point before=ice.cell(game.board.lamps[0],45);
        game.pointer=before;
        game.act(Act::Click);
        game.animate(.01f);
        int lamp=game.board.lamps[0];
        Point after=ice.cell(lamp,45);
        check(lamp==15,game,"slide along the ice");
        game.moveLeft=game.duration*.5f;
        Point midway{(before.x+after.x)*.5f,(before.y+after.y)*.5f};
        check(game.pickCell(ice,midway)==lamp,game,"moving lantern");
        check(game.pickCell(ice,before)!=lamp,game,"old lantern position released");
    }
};
} // namespace isles

int main() try {
    using Test=isles::PickingTests;
    for(auto w:{Test::Window{1280,720,1},Test::Window{1024,768,1},Test::Window{2560,1080,1},Test::Window{1440,900,2}}) {
        auto moves=Test::campaign(w);
        std::cout<<"PASS "<<w.width<<"x"<<w.height<<" @"<<w.ratio<<"x, "<<isles::count
                 <<" islands, "<<moves<<" clicks, "<<3*isles::count<<" medals\n";
    }
    Test::motion();
    std::cout<<"PASS multi-step collection, disappearing target and sliding lantern\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Picking tests failed on "<<error.what()<<'\n';
    return 1;
}
