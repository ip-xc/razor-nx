// Need for Speed: Most Wanted: hooks for default.xbe. A strong definition replaces the recompiled function at that address:
//
// #include "xdk/hle.h"
//
// X86_EXTERN_FUNC(__imp__sub_00012345);
// X86_FUNC(sub_00012345) {
//     __imp__sub_00012345(ctx, base);  // the original
// }
//
// [[hook]] entries in config/game.toml call the functions below (void name(X86Context&, uint8_t*)).
#include <atomic>
#include <cstdint>

#include "cpu/x86_context.h"
#include "kernel/kernel.h"
#ifdef __SWITCH__
#include "host.h"
#endif

// The title menu and the pause menu, set by the hooks of the functions that open and close them. Not in the game, in
// loading pictures or in videos: a menu left through a loading picture is cleared by the action that leaves it.
// TODO: find these functions for this game
std::atomic<bool> g_title_menu{false}, g_pause_menu{false};
#ifdef __SWITCH__
bool host::MenuShown() { return g_title_menu || g_pause_menu; }
#endif

// The D3D lock functions hand out the write combined view of a surface at 0xF0000000. The Switch does not map it, so
// each such pointer is folded onto the same memory at 0x80000000. tools/analysis/wcsearch.py lists the instructions
// ("or <reg>, 0xF0000000"); add one [[hook]] with after = true for each one in the D3D section and name the function
// of its register.
#ifdef __SWITCH__
#define PORT_FOLD(name, reg) \
    void name(X86Context& ctx, uint8_t*) { if (ctx.reg >= 0xF0000000u) ctx.reg -= 0x70000000u; }
#else
#define PORT_FOLD(name, reg) \
    void name(X86Context&, uint8_t*) {}
#endif
PORT_FOLD(PortFoldWriteCombinedEax, eax)
PORT_FOLD(PortFoldWriteCombinedEcx, ecx)
PORT_FOLD(PortFoldWriteCombinedEdx, edx)
PORT_FOLD(PortFoldWriteCombinedEbx, ebx)
PORT_FOLD(PortFoldWriteCombinedEsi, esi)
PORT_FOLD(PortFoldWriteCombinedEdi, edi)

// [[hook]] at 0x2BCA68, the idle function of the EA library: its polling loops never sleep, the console's scheduler gave the
// loading threads their time anyway. Here they need the guest lock, so whoever waits for it takes it now: with the 20 ms
// quantum of Preempt a thread that needs it hundreds of times to load a movie took seconds.
void RazorIdlePoll(X86Context&, uint8_t*) {
    kernel::g_io_stat.yields++;
    kernel::gil::Yield();
}
