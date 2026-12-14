// Live reader check outside the game: live.exe [seconds]. Opens a small window because Windows
// gives controller telemetry to the foreground program only.
#include "hardware.hpp"
#include "motion.hpp"
#include <windows.h>
#include <xinput.h>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
using namespace gyro;
int main(int argc, char** argv) {
    const int seconds = argc > 1 ? std::atoi(argv[1]) : 10;
    HWND w = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"Gyro test: tilt and turn the controller", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 520, 120, nullptr, nullptr, nullptr, nullptr);
    SetForegroundWindow(w);
    std::mutex m; Motion motion; Settings cfg; Hardware hw; double yaw = 0, pitch = 0; Sample last; uint64_t first = 0, n = 0; double biggest_gap = 0;
    double dot = 0, nn = 0, aa = 0; // handedness: da/dt against a x w
    FILE* csv = argc > 2 ? std::fopen(argv[2], "w") : nullptr;
    const auto t0 = GetTickCount64();
    hw.start([&](const Sample& s) {
        std::lock_guard l(m);
        if (!n++) { first = GetTickCount64() - t0; }
        else {
            const double dt = (s.timestamp_ns - last.timestamp_ns) * 1e-9; biggest_gap = std::max(biggest_gap, dt);
            const double* a = last.accel; const double* g = s.gyro;
            const double pr[3]{a[1]*g[2]-a[2]*g[1], a[2]*g[0]-a[0]*g[2], a[0]*g[1]-a[1]*g[0]};
            for (int i = 0; i < 3; i++) { const double d = (s.accel[i]-a[i])/dt; dot += d*pr[i]; nn += pr[i]*pr[i]; aa += d*d; }
        }
        if (csv) std::fprintf(csv, "%llu,%f,%f,%f,%f,%f,%f,%f\n", (unsigned long long)s.timestamp_ns, s.gyro[0], s.gyro[1], s.gyro[2], s.accel[0], s.accel[1], s.accel[2], s.controls.left_trigger);
        last = s; auto t = motion.process({s.timestamp_ns, {s.gyro[0], s.gyro[1], s.gyro[2]}, {s.accel[0], s.accel[1], s.accel[2]}, true}, cfg, true);
        yaw += t.yaw * 57.29578; pitch += t.pitch * 57.29578;
    });
    std::string said;
    for (int i = 0; i < seconds * 4; i++) {
        if (const auto x = hw.status().message; x != said) { said = x; DWORD q{}; GetWindowThreadProcessId(GetForegroundWindow(), &q); std::printf("  [%.1fs front=%d] %s\n", (GetTickCount64() - t0) / 1000., q == GetCurrentProcessId(), x.c_str()); }
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(250);
        if (argc > 3 && i == 40) ShowWindow(w, SW_MINIMIZE);                              // alt-tab away at 10 s
        if (argc > 3 && i == 80) { ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); }   // and back at 20 s
        int pads = 0; WORD buttons = 0; BYTE lt = 0; for (DWORD k = 0; k < 4; k++) { XINPUT_STATE x{}; if (!XInputGetState(k, &x)) { pads++; buttons |= x.Gamepad.wButtons; lt |= x.Gamepad.bLeftTrigger; } }
        if (i % 4 == 3) { std::lock_guard l(m); const auto st = hw.status(); DWORD pid{}; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            std::printf("xinput pads=%d LT=%d  %2ds front=%d %04x n=%llu yaw=%+.1f pitch=%+.1f accel=%.2f,%.2f,%.2f LT=%.2f  %s\n", pads, lt, i/4+1, pid == GetCurrentProcessId(), st.product, (unsigned long long)st.samples, yaw, pitch, last.accel[0], last.accel[1], last.accel[2], last.controls.left_trigger, st.message.c_str()); std::fflush(stdout); }
    }
    hw.stop(); if (csv) std::fclose(csv);
    std::printf("first report after %llu ms, %llu reports, biggest gap %.0f ms, drift %.2f %.2f %.2f learned=%d, handedness slope %.2f corr %.2f\n", (unsigned long long)first, (unsigned long long)n, biggest_gap*1000, motion.bias()[0], motion.bias()[1], motion.bias()[2], motion.learned(), nn ? dot/nn : 0, nn && aa ? dot/std::sqrt(nn*aa) : 0);
}
