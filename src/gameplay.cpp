#include "gameplay.hpp"
#include "native_look.hpp"
#include <algorithm>
#include <cmath>
namespace gyro {
// Only a confirmed reason stops the gyro. A native that is missing or fails in this build counts
// as "nothing special", because the camera hook checks pause, shop and weapon wheel by itself.
GameState Gameplay::read(bool aim_trigger) {
    using namespace vise::natives;
    GameState s;
    auto is = [&](uint64_t hash, auto... args) { return inv.try_call<bool>(hash, args...).value_or(false); };
    const auto ped = vise::game::Player(host).ped_handle();
    const bool first_person_aim = is(CAMERA::IS_FIRST_PERSON_AIM_CAM_ACTIVE);
    s.first_person = first_person_aim || is(CAMERA::IS_FIRST_PERSON_CAMERA_ACTIVE, false, false, true);
    s.aiming = first_person_aim || is(CAMERA::IS_AIM_CAM_ACTIVE) || is(PLAYER::IS_PLAYER_FREE_AIMING, 0);
    s.vehicle = ped.valid() && is(PED::IS_PED_IN_ANY_VEHICLE, ped, false, false, false);
    s.phone = ped.valid() && is(MOBILE::_IS_CELL_CAM_ACTIVE_FOR_PED, ped);
    s.firing = ped.valid() && is(PED::IS_PED_SHOOTING, ped);
    // In free aim the same native reports whatever is under the reticle, which is not a lock.
    s.raw_target = is(PLAYER::IS_PLAYER_TARGETTING_ANYTHING, 0);
    const int mode = native_look::targeting_mode(false);
    s.locked_on = s.raw_target && (mode == 0 || mode == 1);
    const float fov = inv.try_call<float>(CAMERA::GET_GAMEPLAY_CAM_FOV).value_or(0.f);
    if (fov > 1 && fov < 130) {
        constexpr float half = 3.14159265f / 360;
        if (!s.aiming && !aim_trigger && !s.phone) hip_fov = fov;
        if (hip_fov > 0) s.magnification = std::clamp(std::tan(hip_fov * half) / std::tan(fov * half), 0.5f, 40.f);
    }
    // PLAYER::IS_PLAYER_CONTROL_ON answers false all the time in 1.0.2.1: never gate on it.
    int32_t menu = 0;
    if (host->is_menu_open && host->is_menu_open(host->ctx, &menu) == VISE_OK && menu) { s.suspension = "A menu is open"; return s; }
    if (is(DLC::GET_IS_LOADING_SCREEN_ACTIVE)) { s.suspension = "Loading"; return s; }
    if (is(ANIMSCENE::_IS_CUTSCENE_PLAYING)) { s.suspension = "Cutscene"; return s; }
    s.safe = true;
    s.suspension = "Ready";
    return s;
}
int Gameplay::phone_lens() { return inv.try_call<int32_t>(vise::natives::MOBILE::_GET_CELL_CAM_LENS_INDEX, vise::game::Player(host).ped_handle()).value_or(-1); }
int Gameplay::phone_lenses() { return inv.try_call<int32_t>(vise::natives::MOBILE::_GET_CELL_CAM_NUM_LENSES, vise::game::Player(host).ped_handle()).value_or(-1); }
float Gameplay::camera_pitch() { return inv.try_call<float>(vise::natives::CAMERA::GET_GAMEPLAY_CAM_RELATIVE_PITCH).value_or(0.f); }
void Gameplay::block(const std::vector<BlockedAction>& actions) {
    for (auto& a : actions) inv.invoke_void(vise::natives::PAD::DISABLE_CONTROL_ACTION, int32_t(0), a.hash, a.related);
}
bool Gameplay::set_targeting_mode(int mode) { return inv.invoke_void(vise::natives::PLAYER::SET_PLAYER_TARGETING_MODE, int32_t(mode), false); }
}
