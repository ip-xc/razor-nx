// "Switch Settings" in the game's own options, in the title menu and in the pause menu. The tile stands behind
// "Controls" and opens the options page for category 1, "video": the page is in the code of all versions, but the Xbox has
// neither a tile that leads to it nor a row on it. The rows are ordinary switch rows of the game; what they show and what
// left and right do is decided here, so no value of ours reaches the game's profile. The values live in
// razor-settings.toml (switch/main.cpp).
#ifdef __SWITCH__
#include <cstring>

#include "core/log.h"
#include "cpu/x86_ops.h"
#include "game/menu_defs.h"
#include "host.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

X86_EXTERN_FUNC(__imp__sub_000DC860);
X86_EXTERN_FUNC(__imp__sub_000DCE90);
X86_EXTERN_FUNC(__imp__sub_000E4940);
X86_EXTERN_FUNC(__imp__sub_000E5710);
X86_EXTERN_FUNC(__imp__sub_00124F20);
X86_EXTERN_FUNC(__imp__sub_0012A510);

namespace {

using kernel::R32;
using kernel::W32;

// messages of the menu system (hashes of their names)
constexpr uint32_t kMsgLeft = 0x9120409E, kMsgRight = 0xB5971BF1, kMsgAccept = 0x0C407210;
constexpr uint32_t kCategory = 1;
constexpr uint32_t kTile = 0x4DF98FB2;  // the picture of the "Gameplay" tile

// the texts, by a number the game's own table does not have; the values follow the names
constexpr uint32_t kText = 0x53570000;
const char* const kTexts[] = {
    "Switch Settings", "Resolution, framerate and performance",
    "1x (native)", "1.5x (720p)", "30 FPS", "60 FPS", "Off", "On",
    "Resolution", "Framerate", "GPU Boost", "Fast Vertex Copy", "Reuse Constants", "Geometry Cache *",
    "State Tracking *", "Partial Constants *",
};
enum Text : uint32_t { kTitle, kAbout, kNative, k720p, k30, k60, kOff, kOn, kFirstRow };

struct Row {
    uint32_t action, off, widget;  // off: the text of the first value, the second one's follows
};
Row g_rows[] = {
    {port_menu::kRenderScale, kNative, 0},   {port_menu::kFramerate, k30, 0},
    {port_menu::kGpuBoost, kOff, 0},         {port_menu::kDrawCopy, kOff, 0},
    {port_menu::kReuseConstants, kOff, 0},   {port_menu::kGeometryCache, kOff, 0},
    {port_menu::kStateTracking, kOff, 0},    {port_menu::kConstantPush, kOff, 0},
};
constexpr uint32_t kRows = sizeof(g_rows) / sizeof(g_rows[0]);
static_assert(sizeof(kTexts) / sizeof(kTexts[0]) == kFirstRow + kRows);

uint32_t This(X86Context& ctx, uint32_t self, uint32_t fn, std::initializer_list<uint32_t> args) {
    uint32_t ecx = ctx.ecx;
    ctx.ecx = self;
    uint32_t r = kernel::CallGuest(ctx, fn, args);
    ctx.ecx = ecx;
    return r;
}

uint32_t GuestText(uint32_t n) {
    static const uint32_t at = [] {
        uint32_t p = mem::AllocSystem(64 * (kFirstRow + kRows), 16);
        for (uint32_t i = 0; p && i < kFirstRow + kRows; i++)
            std::memcpy(kernel::HostPtr(p + i * 64), kTexts[i], std::strlen(kTexts[i]) + 1);
        return p;
    }();
    return at ? at + n * 64 : 0;
}

uint32_t* Category() {
    uint32_t game = R32(0x48F114), options = game ? R32(game + 0x10) : 0;
    return options ? reinterpret_cast<uint32_t*>(kernel::HostPtr(options + 0x24)) : nullptr;
}
bool OnOurPage() {
    uint32_t* c = Category();
    return c && *c == kCategory;
}

Row* Find(uint32_t widget) {
    if (!OnOurPage()) return nullptr;
    for (Row& r : g_rows)
        if (r.widget == widget) return &r;
    return nullptr;
}

void Show(X86Context& ctx, const Row& r) {
    uint32_t name = R32(r.widget + 0x2C), value = R32(r.widget + 0x30);
    kernel::CallGuest(ctx, 0xE1470, {name, kText + kFirstRow + uint32_t(&r - g_rows)});
    kernel::CallGuest(ctx, 0xE1470, {value, kText + r.off + (host::MenuGet(r.action) != 0)});
}

}  // namespace

// 0x124F20 (the number in edx): the text for a number
X86_FUNC(sub_00124F20) {
    uint32_t n = ctx.edx - kText;
    if (n >= kFirstRow + kRows || !GuestText(n)) {
        __imp__sub_00124F20(ctx, base);
        return;
    }
    ctx.eax = GuestText(n);
    ctx.esp += 4;
}

// 0x12A510 (thiscall, one argument): a menu page gets a tile. After "Controls" (the class at 0x3D4F98, made only by the
// options menu) comes ours, of the class that opens "Gameplay".
X86_FUNC(sub_0012A510) {
    uint32_t page = ctx.ecx, tile = R32(ctx.esp + 4);
    __imp__sub_0012A510(ctx, base);
    if (!tile || R32(tile) != 0x3D4F98) return;
    uint32_t eax = ctx.eax, ours = kernel::CallGuest(ctx, 0x1BEAD0, {0x4C});
    if (ours) {
        This(ctx, ours, 0x138F90, {kTile, kText + kTitle, kText + kAbout});
        W32(ours, 0x3D4F88);
        This(ctx, page, 0x12A510, {ours});
    }
    ctx.eax = eax;
}

// 0xDC860 (thiscall, five arguments): a tile of that class was chosen
X86_FUNC(sub_000DC860) {
    if (R32(ctx.ecx + 0x2C) != kText + kTitle) {
        __imp__sub_000DC860(ctx, base);
        return;
    }
    if (uint32_t* c = Category(); c && R32(ctx.esp + 8) == kMsgAccept) *c = kCategory;
    ctx.esp += 0x18;
}

// 0xEDF50 (thiscall): the options page is set up for "video". The game's own version also shows a test picture for the
// brightness over the rows, so this does its other steps: the page's title and the copy of the profile's values, which
// the page compares when it closes (nothing changes them here, so it never asks to save).
X86_FUNC(sub_000EDF50) {
    uint32_t page = ctx.ecx, values = kernel::CallGuest(ctx, 0x1BEAD0, {0x10});
    kernel::CallGuest(ctx, 0xEAEB0, {R32(page + 0x10), 0x42ADB44C, kText + kTitle});
    if (values) {
        This(ctx, values, 0x125F40, {});
        std::memcpy(kernel::HostPtr(values), kernel::HostPtr(R32(R32(0x48F114) + 0x10) + 0x28), 0x10);
    }
    W32(page + 0x130, values);
    for (Row& r : g_rows) {
        r.widget = kernel::CallGuest(ctx, 0x1BEAD0, {0x5C});
        if (!r.widget) break;
        This(ctx, r.widget, 0x13ABD0, {1});
        W32(r.widget, 0x3D5178);
        This(ctx, page, 0x13A110, {r.widget, 1});
    }
    LOGR("menu: Switch Settings open");
    ctx.esp += 4;
}

// 0xE4940 (thiscall): a switch row shows its name and value
X86_FUNC(sub_000E4940) {
    if (Row* r = Find(ctx.ecx)) {
        Show(ctx, *r);
        ctx.esp += 4;
        return;
    }
    __imp__sub_000E4940(ctx, base);
}

// 0xDCE90 (thiscall, two arguments): a key on it
X86_FUNC(sub_000DCE90) {
    Row* r = Find(ctx.ecx);
    if (!r) {
        __imp__sub_000DCE90(ctx, base);
        return;
    }
    uint32_t widget = ctx.ecx, key = R32(ctx.esp + 8);
    if (key == kMsgLeft || key == kMsgRight) {
        uint32_t value = host::MenuGet(r->action) == 0;
        // 1.5x is the third step of the setting, behind 2x
        host::MenuSet(r->action, value && r->action == port_menu::kRenderScale ? 2 : value);
        host::MenuSave();
        LOGR("menu: %s = %s", kTexts[kFirstRow + (r - g_rows)], kTexts[r->off + value]);
        *static_cast<uint8_t*>(kernel::HostPtr(widget + 0x2A)) = 1;  // it changed: the game plays its sound
        This(ctx, widget, R32(R32(widget) + 0x38), {key});  // the arrows
        Show(ctx, *r);
    }
    ctx.esp += 12;
}

// 0xE5710 (thiscall): the page's values go back to the defaults
X86_FUNC(sub_000E5710) {
    if (!OnOurPage()) {
        __imp__sub_000E5710(ctx, base);
        return;
    }
    for (Row& r : g_rows) {
        host::MenuReset(r.action);
        if (r.widget) Show(ctx, r);
    }
    host::MenuSave();
    LOGR("menu: performance settings reset");
    ctx.esp += 4;
}
#endif
