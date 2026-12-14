#pragma once
#include <cmath>
namespace gyro {
// Lock-on stays the game's. While a target is locked the gyro waits; a deliberate turn of the
// controller asks the plugin to switch the game to free aim until aiming ends.
class LockBreak {
    double x = 0, y = 0, held = 0;
    bool wanted = false;
public:
    static constexpr double grace = 0.2;  // s after the lock; raising the controller is not aiming
    static constexpr double memory = 0.6; // s; slow sway fades instead of adding up
    void reset() { x = y = held = 0; wanted = false; }
    bool wants_free_aim() const { return wanted; }
    // Returns true while the gyro has to wait for the lock to open.
    bool update(bool aiming, bool locked, bool free_aim_set, double yaw_dps, double pitch_dps, double dt, double needed) {
        if (!aiming || (!locked && !free_aim_set)) { reset(); return false; }
        if (free_aim_set) { wanted = false; return false; }
        held += dt;
        if (held > grace) {
            const double keep = std::exp(-dt / memory);
            x = x * keep + yaw_dps * dt;
            y = y * keep + pitch_dps * dt;
            if (std::hypot(x, y) >= needed) wanted = true;
        }
        return true;
    }
};
}
