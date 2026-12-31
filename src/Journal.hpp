#pragma once
#include "Puzzle.hpp"
#include <tina/save/SaveStore.hpp>
#include <sstream>

namespace isles {
struct Record {
    int best=0, withStar=0;
    int medals(int i) const {
        return (best!=0) + (withStar!=0) + (withStar>0 && withStar<=int(levels[i].route.size())+2);
    }
};
struct Progress {
    std::array<Record,count> records{};
    int current=0;
    bool muted=false, calm=false;
    std::string trail;
    int unlocked() const {
        for (int i=0; i<count; ++i) if (!records[i].best) return i;
        return count-1;
    }
    int medals() const {
        int n=0;
        for (int i=0;i<count;++i) n+=records[i].medals(i);
        return n;
    }
    void record(int index, int turns, bool star) {
        auto& rec=records[index];
        if (!rec.best || turns<rec.best) rec.best=turns;
        if (star && (!rec.withStar || turns<rec.withStar)) rec.withStar=turns;
    }
};

// Store commands, not native object layouts. Validate and replay a whole candidate before accepting it.
class Journal {
    std::unique_ptr<Tina::Save::SaveStore> store;
    static constexpr Tina::Save::SaveSlotId slot{1};
    static bool parse(const Tina::Save::SaveLoadResult& save, Progress& p) {
        if (save.metadata.dataVersion!=1 || save.payload.empty()) return false;
        std::string bytes(reinterpret_cast<const char*>(save.payload.data()),save.payload.size());
        std::istringstream in(bytes);
        if (!(in>>p.current>>p.muted>>p.calm) || p.current<0 || p.current>=count) return false;
        bool gap=false;
        for (auto& v:p.records) {
            if (!(in>>v.best>>v.withStar) || v.best<0 || v.withStar<0) return false;
            if ((gap && v.best) || (v.withStar && (!v.best || v.withStar<v.best))) return false;
            gap |= v.best==0;
        }
        if (p.current>p.unlocked() || !(in>>p.trail)) return false;
        if (p.trail=="-") p.trail.clear();
        const Level& l=levels[p.current];
        Board b(l);
        for (char key:p.trail) if (!b.step(l,int(keys.find(key)))) return false;
        return !b.won(l) && (in>>std::ws).eof();
    }
public:
    Progress data;
    bool warning=false, recovered=false;
    void open(Tina::Core::Result<std::string> path=Tina::Save::defaultSaveRootPath("BeaconIsles")) {
        store.reset();
        data={};
        recovered=false;
        warning=true;
        if (!path) return;
        auto created=Tina::Save::SaveStore::Create({.rootDirectoryUtf8=*path,.gameId="beacon-isles",.maxPayloadBytes=1024*1024});
        if (!created) return;
        auto slots=(*created)->listSlots();
        if (!slots) return;
        for (auto& s:*slots) if (s.slot==slot) {
            auto result=(*created)->loadSlot(slot);
            Progress candidate;
            if (!result || !parse(*result,candidate)) return;
            data=std::move(candidate);
            recovered=result->source==Tina::Save::SaveStorageCopy::Backup;
        }
        store=std::move(*created); warning=false;
    }
    // A failed open (including an unknown data version) never grants write access.
    bool needsRetry() const { return store && warning; }
    void flush() {
        if (!store) return;
        std::ostringstream text;
        text<<data.current<<' '<<data.muted<<' '<<data.calm<<'\n';
        for (auto& rec:data.records) text<<rec.best<<' '<<rec.withStar<<'\n';
        text<<(data.trail.empty()?"-":data.trail);
        const auto view=text.str();
        warning=!store->saveSlot({.slot=slot,.dataVersion=1,.displayName="浮灯群岛",
            .payload=std::as_bytes(std::span(view.data(),view.size()))});
        if (!warning) recovered=false;
    }
};
} // namespace isles
