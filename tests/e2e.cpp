// The real plugin in a mock VISE host, hooked into the real game image mapped from disk, fed by
// the real controller. The body of look_pull is stubbed; no game code runs.
// e2e.exe <gyro-aim.asi> <game image> [seconds]
#include <vise.h>
#include <vise_natives.hpp>
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
namespace {
std::set<uint32_t> held_back; int held_calls;
constexpr uint64_t ped_a = vise::natives::PLAYER::GET_PLAYER_PED, ped_b = vise::natives::PLAYER::PLAYER_PED_ID;
char* image;
vise_tick_fn tick_fn; void* tick_user;
vise_hud_fn hud_fn; void* hud_user;
vise_key_fn key_fn; void* key_user;
int texts; bool show, aiming, scoped; int set_calls;
void poke(uintptr_t rva, const void* d, size_t n);
int mode() { int m; std::memcpy(&m, image + 0x06d31898, 4); if (m == -1) std::memcpy(&m, image + 0x0876688c, 4); return m; } std::string first_texts;
void VISE_CALL log(void*, vise_log_level_t, vise_str_view_t s) { std::printf("  %.*s\n", int(s.len), s.data); std::fflush(stdout); }
vise_status_t VISE_CALL reg_tick(void*, vise_tick_fn f, void* u, vise_handle_t* h) { tick_fn = f; tick_user = u; *h = {1, 1}; return VISE_OK; }
vise_status_t VISE_CALL reg_hud(void*, vise_hud_fn f, void* u, vise_handle_t* h) { hud_fn = f; hud_user = u; *h = {2, 1}; return VISE_OK; }
vise_status_t VISE_CALL reg_key(void*, vise_key_fn f, void* u, vise_handle_t* h) { key_fn = f; key_user = u; *h = {3, 1}; return VISE_OK; }
vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
vise_status_t VISE_CALL cap(void*, vise_str_view_t, int32_t* v) { *v = 1; return VISE_OK; }
vise_status_t VISE_CALL menu(void*, int32_t* v) { *v = 0; return VISE_OK; }
vise_status_t VISE_CALL target(void*, vise_target_image_info_v1* o) {
    auto* n = reinterpret_cast<IMAGE_NT_HEADERS64*>(image + reinterpret_cast<IMAGE_DOS_HEADER*>(image)->e_lfanew);
    o->base_address = reinterpret_cast<uintptr_t>(image); o->image_size = n->OptionalHeader.SizeOfImage; o->coff_timestamp = n->FileHeader.TimeDateStamp;
    return VISE_OK;
}
// Every bool native says false, except player control; handles are valid.
vise_status_t VISE_CALL native(void*, uint64_t hash, vise_native_ctx_v1* c) {
    namespace N = vise::natives;
    if (hash == N::PAD::DISABLE_CONTROL_ACTION) { held_back.insert(uint32_t(c->args[1])); held_calls++; return VISE_OK; }
    if (hash == N::PLAYER::SET_PLAYER_TARGETING_MODE) { const int m = int(c->args[0]); set_calls++; std::printf("  game: targeting override <- %d (restrict %d)\n", m, int(c->args[1])); poke(0x06d31898, &m, 4); return VISE_OK; }
    if (hash == N::CAMERA::GET_GAMEPLAY_CAM_FOV) { const float f = scoped ? 10.f : aiming ? 45.f : 60.f; c->return_count = 1; c->returns[0] = 0; std::memcpy(&c->returns[0], &f, 4); return VISE_OK; }
    const bool b = (hash == N::CAMERA::IS_AIM_CAM_ACTIVE && aiming) || (hash == N::PLAYER::IS_PLAYER_TARGETTING_ANYTHING && aiming && !scoped && mode() < 2);
    c->return_count = 2; c->returns[0] = b; c->returns[1] = 0;

    if (hash == ped_a || hash == ped_b) { c->returns[0] = 0x1234; c->returns[1] = 0x5678; }
    return VISE_OK;
}
void VISE_CALL rect(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL text(void*, float, float, vise_str_view_t s, float, float, float, float, float, int32_t) { texts++; if (show) std::printf("  | %.*s\n", int(s.len), s.data); }
void poke(uintptr_t rva, const void* d, size_t n) { //
    DWORD old{}; if (!VirtualProtect(image + rva, n, PAGE_EXECUTE_READWRITE, &old)) { std::puts("protect failed"); std::exit(9); }
    std::memcpy(image + rva, d, n); VirtualProtect(image + rva, n, old, &old);
}
}
int wmain(int argc, wchar_t** argv) {
    if (argc < 3) return 2;
    const int seconds = argc > 3 ? _wtoi(argv[3]) : 8;
    image = reinterpret_cast<char*>(LoadLibraryExW(argv[2], nullptr, DONT_RESOLVE_DLL_REFERENCES));
    if (!image) { std::printf("image not mapped: %lu\n", GetLastError()); return 2; }
    DWORD old{}; VirtualProtect(image + 0xe4e000, 0x1000, PAGE_EXECUTE_READ, &old);
    auto dll = LoadLibraryW(argv[1]); if (!dll) return 3;
    auto init = reinterpret_cast<vise_plugin_entry_fn>(GetProcAddress(dll, "vise_plugin_init"));
    auto stop = reinterpret_cast<vise_plugin_shutdown_fn>(GetProcAddress(dll, "vise_plugin_shutdown"));
    if (!init || !stop) return 4;
    HWND w = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"Gyro test: hold LT and tilt the controller", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 520, 120, nullptr, nullptr, nullptr, nullptr);
    SetForegroundWindow(w);
    vise_host_api_v1 h{}; h.size = sizeof(h); h.abi_major = 1; h.abi_minor = 5; h.log = log; h.query_capability = cap; h.register_tick = reg_tick; h.unregister_tick = unreg;
    h.register_hud = reg_hud; h.unregister_hud = unreg; h.register_key = reg_key; h.unregister_key = unreg; h.is_menu_open = menu; h.target_image = target; h.invoke_native = native;
    vise_plugin_info_v1 info{};
    if (const auto rc = init(&h, &info); rc != VISE_OK) { std::printf("init failed %d\n", int(rc)); return 6; }
    // push r15; push r14; push rsi now live in the trampoline; undo them and return.
    const uint8_t stub[]{0x5e, 0x41, 0x5e, 0x41, 0x5f, 0xc3};
    poke(0xe4e3d0 + 5, stub, sizeof(stub));
    alignas(16) static uint8_t player[64]; const void* pp = player; poke(0x0ab56e38, &pp, 8);
    auto look = reinterpret_cast<void (*)(void*, int)>(image + 0xe4e3d0);
    alignas(16) uint8_t block[0x200]{}; float one = 1; std::memcpy(block + 0x30, &one, 4); std::memcpy(block + 0x34, &one, 4);
    vise_draw_api_v1 d{}; d.size = sizeof(d); d.viewport_width = 1920; d.viewport_height = 1080; d.draw_rect = rect; d.draw_text = text;
    const int lock = 0; poke(0x0876688c, &lock, 4);
    { int o; std::memcpy(&o, image + 0x06d31898, 4); std::printf("  game: targeting override in the untouched image = %d\n", o); }
    double part = 0; int phase = 0;
    double yaw = 0, pitch = 0; int moved = 0, frames = 0, stick = 0;
    for (; frames < seconds * 60; frames++) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        uint32_t ms = GetTickCount(); poke(0x0abbef40, &ms, 4);
        if (frames == 30) { key_fn(key_user, VK_F3, 1, 0); key_fn(key_user, VK_F3, 0, 0); }
        if (frames == seconds * 60 / 2) { std::printf("menu open: %zu actions held back, %d calls\n", held_back.size(), held_calls);
            const auto* table = reinterpret_cast<const uint32_t*>(image + 0x6191240);
            for (int i : {6, 7, 8, 9, 10, 11, 51, 52, 65, 66, 67, 68, 69, 70, 87, 95, 99, 110, 151, 152, 394, 395}) if (held_back.count(table[i])) std::printf("  WRONG: action %d held back\n", i);
            for (int i : {56, 71, 49, 48, 50, 74, 86, 89, 380, 381, 382, 383}) if (!held_back.count(table[i])) std::printf("  WRONG: action %d leaks\n", i);
            key_fn(key_user, VK_F3, 1, 0); key_fn(key_user, VK_F3, 0, 0); }
        if (frames == seconds * 60 / 2 + 30) held_calls = 0;
        // hip, lock-on aim, hip, lock-on aim, hip, scope
        const int now_phase = frames * 6 / (seconds * 60);
        if (now_phase != phase) { std::printf("phase %d (%s): camera turned %.2f deg\n", phase, phase == 5 ? "scope 6.6x" : phase % 2 ? "LT on a target" : "hip", part); part = 0; phase = now_phase; }
        aiming = phase % 2; scoped = phase == 5;
        tick_fn(tick_user, 1. / 60);
        std::memset(block, 0, 8); block[0x94] = 0;
        look(block, 0);
        float a[2]; std::memcpy(a, block, 8); yaw += a[0] * 57.29578; part += a[0] * 57.29578; pitch += a[1] * 57.29578; moved += a[0] != 0 || a[1] != 0;
        float s{}; std::memcpy(&s, block + 0x8c, 4); stick += s != 0;
        show = frames == seconds * 60 - 2; hud_fn(hud_user, &d);
        Sleep(16);
    }
    std::printf("phase %d (scope 6.6x): camera turned %.2f deg\n", phase, part);
    std::printf("menu closed: %d calls\n", held_calls);
    stop(&h);
    std::printf("frames=%d frames_with_camera_motion=%d yaw=%.1f pitch=%.1f deg, stick value touched=%d, menu text draws=%d\n", frames, moved, yaw, pitch, stick, texts);
    return 0;
}
