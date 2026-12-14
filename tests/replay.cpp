// replay.exe <game image> <recorded csv>: a recording of the real controller, played in real time
// through motion, the frame matching and the hook in the real game image, at uneven 21-29 fps.
#include "flow.hpp"
#include "motion.hpp"
#include "native_look.hpp"
#include <windows.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>
#include <thread>
#include <vector>
using namespace gyro;
static uint64_t now() { return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
int wmain(int argc, wchar_t** argv) {
    if (argc < 3) return 2;
    auto* image = reinterpret_cast<char*>(LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES)); if (!image) return 3;
    auto poke = [&](uintptr_t rva, const void* d, size_t n) { DWORD old{}; VirtualProtect(image + rva, n, PAGE_EXECUTE_READWRITE, &old); std::memcpy(image + rva, d, n); VirtualProtect(image + rva, n, old, &old); };
    DWORD old{}; VirtualProtect(image + 0xe4e000, 0x1000, PAGE_EXECUTE_READ, &old);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(image + reinterpret_cast<IMAGE_DOS_HEADER*>(image)->e_lfanew);
    std::string why; if (!native_look::install(uintptr_t(image), nt->OptionalHeader.SizeOfImage, nt->FileHeader.TimeDateStamp, why)) { std::puts(why.c_str()); return 4; }
    const uint8_t stub[]{0x5e, 0x41, 0x5e, 0x41, 0x5f, 0xc3}; poke(0xe4e3d0 + 5, stub, sizeof(stub));
    alignas(16) static uint8_t player[64]; const void* pp = player; poke(0x0ab56e38, &pp, 8);
    HWND w = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"Gyro replay", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 420, 100, nullptr, nullptr, nullptr, nullptr); SetForegroundWindow(w);
    std::vector<MotionSample> rec; { std::ifstream f(argv[2]); std::string l; while (std::getline(f, l)) { for (auto& c : l) if (c == ',') c = ' '; std::istringstream in(l); MotionSample s; double lt; in >> s.timestamp_ns; for (double& v : s.gyro) in >> v; for (double& v : s.accel) in >> v; in >> lt; s.accel_valid = true; rec.push_back(s); } }
    const size_t n = std::min<size_t>(rec.size(), 900);
    native_look::set_enabled(true); native_look::set_zoom_limit(10); native_look::set_delay(26);
    std::atomic<bool> done{false}; double sent_yaw = 0, sent_pitch = 0, path = 0; const uint64_t start = now(), first = rec[0].timestamp_ns;
    std::thread sensor([&] { Motion m; Settings c; c.set(Overall, 1); SensorClock clock;
        for (size_t i = 0; i < n; i++) { const uint64_t due = start + (rec[i].timestamp_ns - first); while (now() < due) std::this_thread::sleep_for(std::chrono::microseconds(300));
            auto s = rec[i]; s.timestamp_ns = clock.stamp(now()); const auto a = m.process(s, c, false); sent_yaw += a.yaw; sent_pitch += a.pitch; path += std::hypot(a.yaw, a.pitch); native_look::submit(a.yaw, a.pitch, s.timestamp_ns); }
        done = true; });
    auto look = reinterpret_cast<void (*)(void*, int)>(image + 0xe4e3d0); alignas(16) uint8_t block[0x200]{}; float one = 1; std::memcpy(block + 0x30, &one, 4); std::memcpy(block + 0x34, &one, 4);
    std::mt19937 g(3); std::normal_distribution<double> ms(38, 9); double yaw = 0, pitch = 0; int frames = 0, after = 0;
    while (after < 4) { MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        uint32_t e = uint32_t(now() / 1000000); poke(0x0abbef40, &e, 4); std::memset(block, 0, 8); look(block, 0); float a[2]; std::memcpy(a, block, 8); yaw += a[0]; pitch += a[1]; frames++; after += done;
        std::this_thread::sleep_for(std::chrono::microseconds(int(std::clamp(ms(g), 17., 75.) * 1000))); }
    sensor.join(); const auto st = native_look::frame_stats(); constexpr double d = 57.29578;
    std::printf("%zu reports, %d frames, hand path %.1f deg\nsent   yaw %+.3f pitch %+.3f deg\ncamera yaw %+.3f pitch %+.3f deg, withheld %llu (%s), frame %.1f ms avg %.0f ms longest, game clock used %llu/%llu\n", n, frames, path * d, sent_yaw * d, sent_pitch * d, yaw * d, pitch * d,
        (unsigned long long)native_look::rejected_count(), native_look::last_rejection(), st.sum_ms / double(st.frames), st.longest_ms, (unsigned long long)st.game_clock, (unsigned long long)st.frames);
    native_look::shutdown(); std::fflush(stdout); const bool ok = std::abs(yaw - sent_yaw) * d < .05 && std::abs(pitch - sent_pitch) * d < .05; TerminateProcess(GetCurrentProcess(), ok ? 0 : 1);
}
