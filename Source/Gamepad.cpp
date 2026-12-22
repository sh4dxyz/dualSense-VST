#define SDL_MAIN_HANDLED
#include "Gamepad.h"
#include <SDL.h>
#include <cmath>

namespace ds
{
static float stick (float x, float y, float& ox, float& oy)
{
    const float dz = 0.14f;
    float m = std::sqrt (x * x + y * y);
    if (m < dz) { ox = oy = 0; return 0; }
    float s = juce::jmin (1.0f, (m - dz) / (1.0f - dz)) / m;
    ox = x * s; oy = y * s;
    return m;
}

GamepadHub::GamepadHub() { startTimer (8); }

GamepadHub::~GamepadHub()
{
    stopTimer();
    if (pad != nullptr && hasLed)
        SDL_GameControllerSetLED (pad, 0, 40, 255);
    closePad();
    if (sdlReady)
        SDL_QuitSubSystem (SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS | SDL_INIT_SENSOR);
}

void GamepadHub::ensureInit()
{
    if (sdlReady) return;
    SDL_SetHint (SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint (SDL_HINT_JOYSTICK_HIDAPI_PS5, "1");
    SDL_SetHint (SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    sdlReady = SDL_InitSubSystem (SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS | SDL_INIT_SENSOR) == 0;
    if (sdlReady) rescan();
}

void GamepadHub::rescan()
{
    if (! sdlReady) return;
    devices.clear();
    const int n = SDL_NumJoysticks();
    for (int i = 0; i < n; ++i)
        if (SDL_IsGameController (i))
        {
            const char* nm = SDL_GameControllerNameForIndex (i);
            devices.add ({ nm != nullptr ? juce::String (nm) : juce::String ("Controller"), i });
        }
    ++devicesVersion;
    if (pad == nullptr) openPreferred();
}

void GamepadHub::openPreferred()
{
    if (! sdlReady || pad != nullptr || devices.isEmpty()) return;
    int idx = -1;
    if (preferred.isNotEmpty())
        for (auto& d : devices)
            if (d.name == preferred) { idx = d.deviceIndex; break; }
    if (idx < 0)
    {
        if (preferred.isNotEmpty()) return; // the chosen controller is absent: don't silently grab another one
        idx = devices.getReference (0).deviceIndex;
    }
    pad = SDL_GameControllerOpen (idx);
    if (pad == nullptr) return;
    hasLed = SDL_GameControllerHasLED (pad) == SDL_TRUE;
    hasAccel = SDL_GameControllerHasSensor (pad, SDL_SENSOR_ACCEL) == SDL_TRUE;
    if (hasAccel) SDL_GameControllerSetSensorEnabled (pad, SDL_SENSOR_ACCEL, SDL_TRUE);
    hasGyro = SDL_GameControllerHasSensor (pad, SDL_SENSOR_GYRO) == SDL_TRUE;
    if (hasGyro) SDL_GameControllerSetSensorEnabled (pad, SDL_SENSOR_GYRO, SDL_TRUE);
    angleValid = false;
    settleTicks = 60; // recentre only once the sensor readings have settled (~0.5 s)
    offRoll = offPitch = 0;
    const char* nm = SDL_GameControllerName (pad);
    connectedName = nm != nullptr ? juce::String (nm) : juce::String ("Controller");
    lastLed = 0xffffffffu;
    state.connected = true;
}

void GamepadHub::closePad()
{
    if (pad != nullptr) SDL_GameControllerClose (pad);
    pad = nullptr;
    connectedName = {};
    state.connected = false;
    state.buttons = 0;
    state.lt = state.rt = state.lx = state.ly = state.rx = state.ry = 0;
    state.tiltRoll = state.tiltPitch = 0;
    state.rollDeg = state.pitchDeg = 0;
    state.shake = state.tx = state.ty = 0;
}

void GamepadHub::selectDevice (const juce::String& name)
{
    preferred = name;
    closePad();
    rescan();
}

void GamepadHub::reconnect()
{
    closePad();
    if (sdlReady)
    {
        SDL_QuitSubSystem (SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS | SDL_INIT_SENSOR);
        sdlReady = false;
    }
    ensureInit();
}

juce::String GamepadHub::getBatteryText() const
{
    if (pad == nullptr) return {};
    switch (SDL_JoystickCurrentPowerLevel (SDL_GameControllerGetJoystick (pad)))
    {
        case SDL_JOYSTICK_POWER_EMPTY:  return "Battery empty";
        case SDL_JOYSTICK_POWER_LOW:    return "Battery low";
        case SDL_JOYSTICK_POWER_MEDIUM: return "Battery medium";
        case SDL_JOYSTICK_POWER_FULL:   return "Battery full";
        case SDL_JOYSTICK_POWER_WIRED:  return "USB cable";
        default:                        return "Battery ?";
    }
}

void GamepadHub::timerCallback()
{
    ensureInit();
    if (! sdlReady) return;

    SDL_Event e;
    while (SDL_PollEvent (&e))
    {
        if (e.type == SDL_CONTROLLERDEVICEREMOVED)
        {
            if (pad != nullptr && e.cdevice.which == SDL_JoystickInstanceID (SDL_GameControllerGetJoystick (pad)))
                closePad();
            rescan();
        }
        else if (e.type == SDL_CONTROLLERDEVICEADDED)
            rescan();
    }

    if (pad == nullptr) return;
    readState();

    // LED (rate limited: Bluetooth bandwidth is precious)
    if (hasLed && state.ledEnabled.load())
    {
        const auto now = juce::Time::currentTimeMillis();
        const uint32_t rgb = state.ledRgb.load();
        if (rgb != lastLed && now - lastLedMs >= 33)
        {
            SDL_GameControllerSetLED (pad, (Uint8) (rgb >> 16), (Uint8) (rgb >> 8), (Uint8) rgb);
            lastLed = rgb;
            lastLedMs = now;
        }
    }
}

void GamepadHub::readState()
{
    auto b = [this] (SDL_GameControllerButton x) { return SDL_GameControllerGetButton (pad, x) != 0; };
    uint32_t m = 0;
    auto set = [&] (SDL_GameControllerButton x, uint32_t bit) { if (b (x)) m |= bit; };
    set (SDL_CONTROLLER_BUTTON_A, Cross);      set (SDL_CONTROLLER_BUTTON_B, Circle);
    set (SDL_CONTROLLER_BUTTON_X, Square);     set (SDL_CONTROLLER_BUTTON_Y, Triangle);
    set (SDL_CONTROLLER_BUTTON_BACK, Create);  set (SDL_CONTROLLER_BUTTON_GUIDE, PSButton);
    set (SDL_CONTROLLER_BUTTON_START, Options);
    set (SDL_CONTROLLER_BUTTON_LEFTSTICK, L3); set (SDL_CONTROLLER_BUTTON_RIGHTSTICK, R3);
    set (SDL_CONTROLLER_BUTTON_LEFTSHOULDER, L1); set (SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, R1);
    set (SDL_CONTROLLER_BUTTON_DPAD_UP, DUp);     set (SDL_CONTROLLER_BUTTON_DPAD_DOWN, DDown);
    set (SDL_CONTROLLER_BUTTON_DPAD_LEFT, DLeft); set (SDL_CONTROLLER_BUTTON_DPAD_RIGHT, DRight);
    set (SDL_CONTROLLER_BUTTON_TOUCHPAD, Touchpad);
    state.buttons = m;

    auto ax = [this] (SDL_GameControllerAxis a) { return juce::jlimit (-1.0f, 1.0f, (float) SDL_GameControllerGetAxis (pad, a) / 32767.0f); };
    state.lt = juce::jmax (0.0f, ax (SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    state.rt = juce::jmax (0.0f, ax (SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
    float ox, oy;
    stick (ax (SDL_CONTROLLER_AXIS_LEFTX), ax (SDL_CONTROLLER_AXIS_LEFTY), ox, oy);
    state.lx = ox; state.ly = oy;
    stick (ax (SDL_CONTROLLER_AXIS_RIGHTX), ax (SDL_CONTROLLER_AXIS_RIGHTY), ox, oy);
    state.rx = ox; state.ry = oy;

    // ---- orientation: gyroscope (fast, precise) corrected by the accelerometer (no drift)
    if (hasAccel)
    {
        float a[3] = { 0, 0, 0 }, w[3] = { 0, 0, 0 };
        const bool gotA = SDL_GameControllerGetSensorData (pad, SDL_SENSOR_ACCEL, a, 3) == 0;
        const bool gotW = hasGyro && SDL_GameControllerGetSensorData (pad, SDL_SENSOR_GYRO, w, 3) == 0;
        const float g = std::sqrt (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
        if (gotA && g > 1.0f)
        {
            constexpr float toDeg = 57.29578f;
            const float accRoll  = std::atan2 (-a[0], std::sqrt (a[1] * a[1] + a[2] * a[2])) * toDeg;
            const float accPitch = std::atan2 (-a[2], std::sqrt (a[0] * a[0] + a[1] * a[1])) * toDeg;
            const double now = juce::Time::getMillisecondCounterHiRes();
            const float dt = juce::jlimit (0.001f, 0.05f, (float) (now - lastSensorMs) * 0.001f);
            lastSensorMs = now;
            if (! angleValid) { angRoll = accRoll; angPitch = accPitch; angleValid = true; }
            else
            {
                const float k = gotW ? std::exp (-dt / 0.25f) : 0.0f;
                const float predRoll  = gotW ? angRoll  - w[2] * toDeg * dt : angRoll;
                const float predPitch = gotW ? angPitch + w[0] * toDeg * dt : angPitch;
                angRoll  = k * predRoll  + (1.0f - k) * accRoll;
                angPitch = k * predPitch + (1.0f - k) * accPitch;
            }
        }
        if (gotW)
            state.shake = juce::jlimit (0.0f, 1.0f, (std::sqrt (w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) - 0.6f) / 7.0f);

        if (settleTicks > 0 && --settleTicks == 0) recentreRequested = true;
        if (recentreRequested.exchange (false)) { offRoll = angRoll; offPitch = angPitch; }

        const float range = juce::jmax (5.0f, state.tiltRange.load());
        const float dead = state.tiltDead.load();
        const float smooth = juce::jlimit (0.0f, 1.0f, state.tiltSmooth.load());
        const float coef = 1.0f - 0.95f * smooth;
        auto shape = [&] (float deg)
        {
            const float m = std::abs (deg);
            if (m <= dead) return 0.0f;
            return std::copysign (juce::jmin (1.0f, (m - dead) / juce::jmax (1.0f, range - dead)), deg);
        };
        const float r = settleTicks > 0 ? 0.0f : angRoll - offRoll;
        const float p = settleTicks > 0 ? 0.0f : angPitch - offPitch;
        outRoll  += coef * (r - outRoll);
        outPitch += coef * (p - outPitch);
        state.rollDeg = outRoll; state.pitchDeg = outPitch;
        state.tiltRoll = shape (outRoll);
        state.tiltPitch = shape (outPitch);
    }

    // ---- touchpad finger
    if (SDL_GameControllerGetNumTouchpads (pad) > 0)
    {
        Uint8 down = 0; float x = 0, y = 0, pressure = 0;
        if (SDL_GameControllerGetTouchpadFinger (pad, 0, 0, &down, &x, &y, &pressure) == 0 && down)
        {
            state.tx = x * 2.0f - 1.0f;
            state.ty = 1.0f - y * 2.0f;
        }
        else state.tx = state.ty = 0;
    }
}
} // namespace ds
