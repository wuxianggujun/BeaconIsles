#pragma once
#include "Game.hpp"

namespace isles {
inline void configureInput(Tina::EngineConfig& config, bool gamepads) {
    using Key=Tina::Platform::Key;
    using Pad=Tina::Platform::GamepadButton;
    auto& map=config.inputActions.bindings;
    map.clear();
    auto bind=[&](Tina::ActionBindingPattern pattern,Act act) {
        map.push_back({.input=pattern,.action=Tina::InputActionId{unsigned(act)},.domain=Tina::InputActionDomain::Frame});
    };
    auto keysFor=[&](Act act,std::initializer_list<Key> codes) {
        for(auto key:codes) bind(Tina::PrimaryWindowKeyBinding{key},act);
    };
    keysFor(Act::North,{Key::W,Key::Up}); keysFor(Act::East,{Key::D,Key::Right});
    keysFor(Act::South,{Key::S,Key::Down}); keysFor(Act::West,{Key::A,Key::Left});
    keysFor(Act::Confirm,{Key::Enter,Key::Space,Key::KeypadEnter}); keysFor(Act::Escape,{Key::Escape});
    keysFor(Act::Undo,{Key::Z,Key::Backspace}); keysFor(Act::Reset,{Key::R}); keysFor(Act::Hint,{Key::H});
    keysFor(Act::Music,{Key::M}); keysFor(Act::Calm,{Key::F2}); keysFor(Act::Stats,{Key::F3});
    bind(Tina::PointerButtonBinding{},Act::Click);
    bind(Tina::PointerButtonBinding{.button=Tina::Platform::PointerButton::Secondary},Act::Undo);
    if (!gamepads) return;
    auto pad=[&](Pad button,Act act){bind(Tina::StandardGamepadButtonBinding{button},act);};
    pad(Pad::DpadUp,Act::North); pad(Pad::DpadDown,Act::South);
    pad(Pad::DpadLeft,Act::West); pad(Pad::DpadRight,Act::East);
    pad(Pad::South,Act::Confirm); pad(Pad::East,Act::Escape);
    pad(Pad::Start,Act::Escape); pad(Pad::North,Act::Hint); pad(Pad::West,Act::Undo);
    pad(Pad::LeftBumper,Act::Reset); pad(Pad::RightBumper,Act::Music);
}
} // namespace isles
