// preview.exe <folder>: opens the real menu with controller presses and saves pictures of it.
#include "ui.hpp"
#include <windows.h>
#include <cstdio>
#include <cstdlib>
using namespace gyro;
extern "C" __declspec(dllimport) void canvas(int, int);
extern "C" __declspec(dllimport) void save(const wchar_t*);
extern "C" __declspec(dllimport) int VISE_CALL vise_core_get_ui_bridge(void*, uint32_t);
namespace {
vise_hud_fn hud; void* user; vise_key_fn keys; void* keys_user;
vise_status_t VISE_CALL reg_hud(void*, vise_hud_fn f, void* u, vise_handle_t* h) { hud = f; user = u; *h = {1, 1}; return VISE_OK; }
vise_status_t VISE_CALL reg_key(void*, vise_key_fn f, void* u, vise_handle_t* h) { keys = f; keys_user = u; *h = {2, 1}; return VISE_OK; }
vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
int failed = 0; void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
}
int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    char probe[256]; vise_core_get_ui_bridge(probe, sizeof(probe));
    vise_host_api_v1 h{}; h.size = sizeof(h); h.register_hud = reg_hud; h.unregister_hud = unreg; h.register_key = reg_key; h.unregister_key = unreg;
    Ui ui; std::printf("%s\n", ui.start(&h).c_str()); Settings cfg; int actions = 0, closed = 0;
    auto tick = [&](const Controls& c) { Readout r{"AIMING", true, true, -55, 20, .8f, {"Camera 27 fps     Zoom 1.2x     Third person"}}; ui.tick(c, cfg, r, [&](Action a) { actions++; closed += a == Action::closed; }); };
    auto press = [&](bool Controls::* b) { Controls c; c.*b = true; tick(c); tick({}); };
    auto shot = [&](const wchar_t* name, int w, int hh) { canvas(w, hh); vise_draw_api_v1 d{}; d.size = sizeof(d); d.viewport_width = float(w); d.viewport_height = float(hh);
        d.draw_rect = [](void*, float, float, float, float, float, float, float, float, float) {}; d.draw_text = [](void*, float, float, vise_str_view_t, float, float, float, float, float, int32_t) {}; hud(user, &d); save((std::wstring(argv[1]) + L"\\" + name).c_str()); };
    press(&Controls::down); check(!ui.open() && !ui.owns_buttons(), "closed menu ignores the controller and leaves the game alone");
    keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); tick({}); check(ui.open() && ui.owns_buttons(), "F3 opens");
    press(&Controls::down); const float before = cfg[Overall]; press(&Controls::right); check(cfg[Overall] > before, "d-pad changes a value");
    shot(L"speed.png", 1920, 1080);
    press(&Controls::accept); check(cfg[Overall] == specs[Overall].initial, "A puts a value back");
    press(&Controls::rb); shot(L"motion.png", 1920, 1080); press(&Controls::accept); check(cfg[Sideways] == 1, "motion page: left/right motion"); press(&Controls::left);
    press(&Controls::rb); shot(L"smooth.png", 1920, 1080); press(&Controls::rb); shot(L"lock.png", 1920, 1080); press(&Controls::rb); shot(L"setup.png", 2560, 1440); press(&Controls::rb); press(&Controls::lb); press(&Controls::lb);
    Controls b; b.back = true; tick(b); check(!ui.open() && closed == 1, "B closes"); for (int i = 0; i < 5; i++) { Sleep(60); tick(b); } check(ui.owns_buttons(), "a held B stays away from the game"); tick({}); Sleep(200); tick({}); check(!ui.owns_buttons(), "then the game has its buttons back");
    for (auto b : {&Controls::accept, &Controls::back, &Controls::lb, &Controls::rb, &Controls::up, &Controls::calibrate, &Controls::defaults}) { Controls c; c.*b = true; tick(c); const bool taken = ui.owns_buttons(); tick({}); Sleep(5); check(!taken, "after the menu was used, a button press belongs to the game"); }
    keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); tick({}); keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); tick({}); Sleep(200); { Controls c; c.accept = true; tick(c); check(!ui.owns_buttons(), "the same after closing with F3"); tick({}); }
    keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); tick({}); keys(keys_user, 'E', 1, 0); tick({}); keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); tick({}); for (int i = 0; i < 30; i++) { Sleep(50); tick({}); } check(!ui.owns_buttons(), "a key whose release was lost cannot hold the buttons"); 
    { // Quick Setup takes A and B for itself and shows what to do.
        int began = 0, next = 0, cancelled = 0; std::string prompt; float progress = 0;
        auto t = [&](const Controls& c) { Readout r{prompt.empty() ? "Ready: hold LT" : "Quick Setup", true, false, -30, 10, 0, {"DualSense", "Camera 27 fps     Zoom 1.0x     Third person"}}; r.prompt = prompt; r.progress = progress; ui.tick(c, cfg, r, [&](Action a) { began += a == Action::setup; next += a == Action::setup_next; cancelled += a == Action::setup_cancel; }); };
        auto p = [&](bool Controls::* b) { Controls c; c.*b = true; t(c); t({}); };
        keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); t({}); while (!began) { p(&Controls::accept); if (!began) p(&Controls::rb); if (cfg[Mode] < 0) break; }
        prompt = "3 of 3: Now move it the way you want to LOOK RIGHT. Roll it, turn it, or both."; progress = .6f; t({}); shot(L"quick.png", 1920, 1080);
        const auto before = cfg.value; p(&Controls::right); p(&Controls::down); check(cfg.value == before, "Quick Setup: other buttons change nothing");
        p(&Controls::accept); check(next == 1 && began == 1, "Quick Setup: A goes on"); p(&Controls::back); check(cancelled == 1 && ui.open(), "Quick Setup: B cancels, the menu stays"); prompt.clear(); t({}); p(&Controls::back); check(!ui.open(), "then B closes");
        Sleep(20); Controls c; c.accept = true; t(c); check(!ui.owns_buttons(), "and the game has its buttons");
        t({}); keys(keys_user, VK_F3, 1, 0); keys(keys_user, VK_F3, 0, 0); t({}); ui.force_close(); check(!ui.open() && !ui.owns_buttons(), "the game's pause menu closes ours at once");
    }
    ui.stop(); return failed;
}
