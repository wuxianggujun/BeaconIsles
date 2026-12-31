#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace isles {
using Text = std::wstring_view;
struct Level {
    Text name, clue;
    std::string_view grid, route;
    int direct;
    constexpr char at(int p) const { return p >= 0 && p < 100 ? grid[p] : '_'; }
};
inline constexpr std::array levels{
#include "Levels.inc"
};
inline constexpr int count = int(levels.size());
inline constexpr std::string_view keys = "WDSA";
inline constexpr int delta[] = {-10, 1, 10, -1};

struct Board {
    int hero = -1;
    std::array<int, 2> lamps{-1, -1};
    bool star = false;
    constexpr explicit Board(const Level& l) {
        hero = int(l.grid.find('@'));
        lamps[0] = int(l.grid.find('o'));
        auto second = l.grid.rfind('o');
        if (second != size_t(lamps[0])) lamps[1] = int(second);
    }
    constexpr int total() const { return 1 + (lamps[1] >= 0); }
    constexpr bool occupied(int p) const { return p >= 0 && (lamps[0] == p || lamps[1] == p); }
    constexpr int lit(const Level& l) const { return (l.at(lamps[0]) == '+') + (l.at(lamps[1]) == '+'); }
    constexpr bool won(const Level& l) const { return l.at(hero) == 'E'; }
    constexpr bool pass(const Level& l, int p, bool pushing) const {
        switch (l.at(p)) {
            case '_': case '#': return false;
            case 'b': return lit(l) != 0;
            case 'p': return !pushing;
            case 'E': return !pushing && lit(l) == total();
            default: return true;
        }
    }
    // A move is a transaction. Invalid pushes leave star, position and both lamps untouched.
    constexpr bool step(const Level& l, int dir, bool mayPush = true) {
        if (dir < 0 || dir >= 4 || won(l)) return false;
        int d = delta[dir], p = hero + d;
        if (!pass(l, p, false)) return false;
        if (occupied(p)) {
            auto free = [&](int q) { return pass(l, q, true) && !occupied(q); };
            if (!mayPush || !free(p+d)) return false;
            int q = p + d;
            while (l.at(q) == '~' && free(q+d)) q += d;
            auto next=lamps;
            next[lamps[1] == p] = q;
            // Lowering the last bridge cannot strand either lantern over open sky.
            if ((l.at(next[0])=='b' || l.at(next[1])=='b') &&
                l.at(next[0])!='+' && l.at(next[1])!='+') return false;
            lamps=next;
        } else if (l.at(p) == 'p') {
            p = int(l.grid.find('p') + l.grid.rfind('p')) - p;
        }
        hero = p;
        star |= l.at(p) == '*';
        return true;
    }
    // Index suppresses copies that differ only in which lantern got here first.
    int index() const {
        int a = std::min(lamps[0], lamps[1]) + 1, b = std::max(lamps[0], lamps[1]);
        return ((a * 100 + b) * 100 + hero) * 2 + star;
    }
};

consteval bool chartIsNavigable() {
    for (const auto& l : levels) {
        if (l.grid.size()!=100 || l.route.empty() || l.direct < 1 || l.direct > int(l.route.size())) return false;
        Board b(l);
        for (char dir : l.route)
            if (!b.step(l, int(keys.find(dir)))) return false;
        if (!b.star || !b.won(l) || b.lit(l)!=b.total()) return false;
    }
    return true;
}
static_assert(chartIsNavigable(), "Invalid star route in the campaign chart");

// Mouse travel never pushes a lamp implicitly, nor can a path continue past the exit.
inline std::string walk(const Level& l, Board start, int goal) {
    std::array<int, 100> prev{}, via{}, todo{};
    prev.fill(-1);
    int end = 1;
    todo[0] = start.hero;
    prev[start.hero] = start.hero;
    for (int i=0; i<end; ++i) {
        if (todo[i]==goal) {
            std::string path;
            for (int p=goal; p!=start.hero; p=prev[p]) path.push_back(keys[via[p]]);
            std::reverse(path.begin(), path.end());
            return path;
        }
        for (int d=0; d<4; ++d) {
            auto b = start;
            b.hero = todo[i];
            if (!b.step(l,d,false) || prev[b.hero] >= 0) continue;
            prev[b.hero]=todo[i]; via[b.hero]=d; todo[end++]=b.hero;
        }
    }
    return {};
}

struct Guide {
    struct Node { Board board; int first; };
    std::vector<Node> queue;
    std::vector<bool> used;
    size_t cursor = 0;
    int simple = -1, direction = -1;
    bool active = false, fallback = false;
    void clear() { active=false; direction=-1; fallback=false; queue.clear(); }
    void begin(Board b) {
        clear(); cursor=0; simple=-1; active=true;
        used.assign(2'000'000, false);
        queue.push_back({b,-1}); used[b.index()] = true;
    }
    // Spread a forward BFS over frames. Prefer a route with the collectible, then any exit.
    void advance(const Level& l) {
        if (!active) return;
        for (int budget=1800; budget && cursor<queue.size(); --budget) {
            auto [parent, first] = queue[cursor++];
            for (int d=0; d<4; ++d) {
                Board b=parent;
                if (!b.step(l,d) || used[b.index()]) continue;
                used[b.index()]=true;
                int heading = first<0 ? d : first;
                if (b.won(l)) {
                    if (b.star) { active=false; direction=heading; return; }
                    if (simple<0) simple=heading;
                } else queue.push_back({b,heading});
            }
        }
        if (cursor==queue.size()) { active=false; direction=simple; fallback=true; }
    }
};
} // namespace isles
