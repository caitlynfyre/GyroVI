#pragma once
#include "settings.hpp"
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4100)
#endif
#include <GamepadMotion.hpp>
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include <array>
#include <cstdint>
namespace gyro {
struct MotionSample { uint64_t timestamp_ns = 0; double gyro[3]{}, accel[3]{}; bool accel_valid = false; };
struct Angles { double yaw = 0, pitch = 0; };
// Sensor rates to camera angles. Works from the first samples: drift is learned in the background
// whenever the controller lies still, never demanded up front.
class Motion {
    GamepadMotion fusion;
    uint64_t previous = 0;
    double smoothX = 0, smoothY = 0, calmX = 0, calmY = 0;
    double up[2]{1, 0}; // gravity seen from the side of the controller: y, z
    std::array<float, 3> bias_{};
    struct Window { double low[3]{}, high[3]{}, sum[3]{}, accelLow = 0, accelHigh = 0, seconds = 0; int n = 0; } still;
    bool forced = false, learned_ = false;
    double yawRate = 0, pitchRate = 0, turnRate = 0, rollRate = 0;
    void learn(const double (&dps)[3], double g, double dt, bool allowed);
public:
    Motion();
    void reset(); // new connection: keeps the learned drift
    void calibrate() { forced = true; still = {}; }
    void cancel_calibration() { forced = false; still = {}; }
    void forget() { bias_ = {}; learned_ = false; } // another controller
    bool calibrating() const { return forced; }
    bool learned() const { return learned_; }
    const std::array<float, 3>& bias() const { return bias_; }
    void set_bias(const std::array<float, 3>& b) { bias_ = b; }
    double yaw_rate() const { return yawRate; }     // last sideways rate, roll and turn together, in deg/s, for the menu
    double pitch_rate() const { return pitchRate; }
    double turn_rate() const { return turnRate; } // the two parts, before strength and inversion
    double roll_rate() const { return rollRate; }
    Angles process(const MotionSample&, const Settings&, bool allow_drift = true);
};
bool mode_active(const Settings&, bool safe, bool aiming, bool ratcheting);
}
