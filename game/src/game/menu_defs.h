#pragma once
// The settings an in-game menu can read and change through host::MenuGet / MenuSet / MenuSave (switch/main.cpp).
// Without a menu of its own the port is set up in razor-settings.toml. menu.cpp shows
// how the page was added to the game's own menu.
#include <cstdint>

namespace port_menu {

enum Action : uint32_t {
    kRenderScale = 0x5310,
    kDrawCopy,
    kReuseConstants,
    kGeometryCache,
    kStateTracking,
    kConstantPush,
    kFramerate,
    kGpuBoost,
    kButtonLayout = 0x5320,
    kAspectRatio = 0x5330,
    kFrameGeneration,
};

}  // namespace port_menu
