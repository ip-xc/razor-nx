#include "app/app.h"

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Need for Speed: Most Wanted",
    .short_title = L"NFSMW",
    .name = L"NFSMW",
    .log = "razor",
    .settings = "razor-settings.toml",
    .splash = L"splash",
    .missing = L"Put the game in the game folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "NFSMW"}},
    .options = {},
    .load = nullptr,
    .save = nullptr,
    .init = nullptr,
    .loaded = nullptr,
    .window = nullptr,
    .message = nullptr,
    .ui = nullptr,
    .pad = nullptr,
    .rumble = nullptr,
};
