// stuck.exe: lets go of controller key codes that Windows believes are still held.
#include "stuck_keys.hpp"
#include <cstdio>
static int held() { int n = 0; for (int vk = 0xC3; vk <= 0xDA; ++vk) if (GetAsyncKeyState(vk) < 0) { std::printf("held: 0x%X\n", vk); n++; } return n; }
int main() { std::printf("before %d\n", held()); const int r = gyro::release_stuck_pad_keys(); Sleep(50); const int after = held(); std::printf("released %d, after %d\n", r, after); return after; }
