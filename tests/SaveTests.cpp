#include "Game.hpp"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs=std::filesystem;
namespace save=Tina::Save;

// Keep assertions active in the installed SDK's Release configuration.
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(\
    std::string("line ")+std::to_string(__LINE__)+" failed " #expr); } while (false)

namespace isles {
struct SaveTests {
    static constexpr save::SaveSlotId slot{1};
    std::string root;
    save::SaveStore& disk;
    fs::path primary;

    // Deny access to the real primary file for exactly one save attempt.
    struct Lock {
        HANDLE file;
        explicit Lock(const fs::path& path):file(CreateFileW(path.c_str(),GENERIC_READ,0,nullptr,
                OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)) { CHECK(file!=INVALID_HANDLE_VALUE); }
        ~Lock() { CloseHandle(file); }
        Lock(const Lock&)=delete;
        Lock& operator=(const Lock&)=delete;
    };
    void resume(Game& game) const {
        game.journal.open(root);
        CHECK(!game.journal.warning);
        game.act(Act::Confirm);
        CHECK(game.page==Page::Playing);
    }
    static void frames(Game& game,int n) {
        for (int i=0;i<n;i++) game.animate(.05f);
    }
    static void play(Game& game,std::string_view moves) {
        for (char key:moves) {
            const auto before=game.trail.size();
            game.move(int(keys.find(key)));
            CHECK(game.trail.size()==before+1);
            frames(game,6);
        }
    }
    void campaign() const {
        for (int i=0;i<count;i++) {
            Game first;
            resume(first);
            CHECK(first.level==i && first.trail.empty());
            CHECK(first.journal.data.medals()==3*i);
            if (i==0) { first.act(Act::Music); first.act(Act::Calm); }
            const auto route=levels[i].route;
            const auto split=route.size()/2;
            play(first,route.substr(0,split));
            first.act(Act::Escape);
            CHECK(first.page==Page::Pause && !first.journal.warning);

            Game next;
            resume(next);
            CHECK(next.level==i && next.trail==route.substr(0,split));
            CHECK(next.board.index()==first.board.index() && next.facing==first.facing);
            CHECK(next.journal.data.muted && next.journal.data.calm);
            next.act(Act::Undo);
            CHECK(next.trail.size()==split-1);
            play(next,route.substr(split-1));
            CHECK(next.page==Page::Clear && !next.journal.warning);
        }
        Journal finalSave;
        finalSave.open(root);
        CHECK(!finalSave.warning && finalSave.data.medals()==3*count);
        CHECK(finalSave.data.current==count-1 && finalSave.data.trail.empty());
        std::cout<<"PASS save, resume, undo and finish on "<<count<<" islands, "
                 <<finalSave.data.medals()<<" medals\n";
    }
    void retry() const {
        Game game;
        resume(game);
        game.act(Act::Music); // Publish the initial snapshot.
        CHECK(!game.journal.warning);
        auto failAutosave=[&](std::string_view move) {
            Lock unavailable(primary);
            play(game,move);
            frames(game,22);
            CHECK(!game.dirty && game.journal.needsRetry());
        };
        Journal read;
        failAutosave("W");
        frames(game,45);
        read.open(root);
        CHECK(game.journal.needsRetry() && !read.warning && read.data.trail.empty());
        frames(game,16);
        read.open(root);
        CHECK(!game.journal.warning && !read.warning && read.data.trail=="W");
        failAutosave("S");
        game.act(Act::Escape);
        read.open(root);
        CHECK(game.page==Page::Pause && !read.warning && read.data.trail=="WS");
        game.act(Act::Escape);
        failAutosave("A");
        game.savePending(); // Same checkpoint used by onExit, without a desktop host.
        read.open(root);
        CHECK(!read.warning && read.data.trail=="WSA");
        {
            Lock unavailable(primary);
            play(game,levels[0].route.substr(3));
            CHECK(game.page==Page::Clear && game.journal.needsRetry());
        }
        game.savePending();
        read.open(root);
        CHECK(!read.warning && read.data.current==1 && read.data.trail.empty());
        CHECK(read.data.medals()==3 && !game.journal.needsRetry());
        std::cout<<"PASS timed, pause, exit and completed-level retries after file locks\n";
    }
    void recovery() const {
        Journal writer;
        writer.open(root);
        writer.data.trail="W";
        writer.flush();
        writer.data.trail="WS";
        writer.flush();
        CHECK(!writer.warning);
        CHECK(std::ofstream(primary,std::ios::binary|std::ios::trunc)<<"damaged");
        Game recovered;
        resume(recovered);
        CHECK(recovered.journal.recovered && recovered.trail=="W");
        play(recovered,"S");
        recovered.savePending();
        CHECK(!recovered.journal.warning && !recovered.journal.recovered);
        auto saved=disk.loadSlot(slot,{.allowBackupFallback=false});
        CHECK(saved && saved->source==save::SaveStorageCopy::Primary);
        writer.open(root);
        CHECK(!writer.warning && !writer.recovered && writer.data.trail=="WS");
        std::cout<<"PASS damaged primary, backup recovery and new primary\n";

        for (unsigned version:{2u,1u}) {
            if (version==1) saved->payload.back()=std::byte{'!'}; // Invalid move, valid envelope.
            auto published=disk.saveSlot({.slot=slot,.dataVersion=version,.payload=saved->payload});
            CHECK(published);
            Game blocked;
            blocked.journal.open(root);
            CHECK(blocked.journal.warning && !blocked.journal.needsRetry());
            blocked.act(Act::Music);
            frames(blocked,80);
            blocked.savePending();
            auto original=disk.loadSlot(slot);
            CHECK(original && original->metadata==published->metadata && original->payload==saved->payload);
        }
        std::cout<<"PASS unknown version and invalid replay preserved without writes\n";
    }
    static void run(const fs::path& folder) {
        const auto bytes=folder.u8string();
        const std::string path(bytes.begin(),bytes.end());
        auto store=save::SaveStore::Create({.rootDirectoryUtf8=path,.gameId="beacon-isles"});
        CHECK(store);
        auto paths=(*store)->pathsFor(slot);
        CHECK(paths);
        auto& utf8=paths->primaryPathUtf8;
        SaveTests test{path,**store,fs::path(std::u8string(utf8.begin(),utf8.end()))};
        CHECK(test.primary.parent_path()==folder);
        test.campaign();
        CHECK(test.disk.deleteSlot(slot));
        test.retry();
        CHECK(test.disk.deleteSlot(slot));
        test.recovery();
        CHECK(test.disk.deleteSlot(slot));
    }
};
} // namespace isles

int main() try {
    const auto folder=fs::canonical(fs::current_path())/(L"浮灯群岛-"+std::to_wstring(GetCurrentProcessId()));
    CHECK(fs::create_directory(folder));
    isles::SaveTests::run(folder);
    CHECK(fs::remove(folder)); // Empty, exclusively created directory only.
    return 0;
} catch (const std::exception& e) {
    std::cerr<<"Save tests failed at "<<e.what()<<'\n';
    return 1;
}
