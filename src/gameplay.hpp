#pragma once
#include "controls.hpp"
#include <vise_game.hpp>
namespace gyro {
struct GameState {
    bool safe = false, aiming = false, first_person = false, firing = false, vehicle = false, phone = false, locked_on = false, raw_target = false;
    float magnification = 1; // against the last view without aiming
    const char* suspension = "Waiting for the game";
};
class Gameplay {
    vise::game::NativeInvoker inv;
    const vise_host_api_v1* host;
    float hip_fov = 0;
public:
    explicit Gameplay(const vise_host_api_v1* h) : inv(h), host(h) {}
    GameState read(bool aim_trigger);
    int phone_lens(); // -1 when the game does not say
    int phone_lenses();
    float camera_pitch(); // against the player, as the game reports it (the unit is not confirmed)
    void block(const std::vector<BlockedAction>&); // for this frame
    // The game's own temporary override, never stored in the player's settings.
    bool set_targeting_mode(int mode);
};
}
