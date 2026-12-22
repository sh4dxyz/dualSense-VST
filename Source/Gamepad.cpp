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
    const char* nm = SDL_GameControllerName (pad);
    connectedName = nm != nullptr ? juce::String (nm) : juce::String ("Controller");
    lastLed = 0xffffffffu;
    recentreRequested = true;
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

    if (hasAccel)
    {
        float a[3] = { 0, 0, 0 };
        if (SDL_GameControllerGetSensorData (pad, SDL_SENSOR_ACCEL, a, 3) == 0)
        {
            rawRoll  = juce::jlimit (-1.0f, 1.0f, a[0] / 9.81f);
            rawPitch = juce::jlimit (-1.0f, 1.0f, a[2] / 9.81f);
            smRoll  += 0.18f * (rawRoll - smRoll);
            smPitch += 0.18f * (rawPitch - smPitch);
        }
        if (recentreRequested.exchange (false)) { offRoll = smRoll; offPitch = smPitch; }
        state.tiltRoll  = juce::jlimit (-1.0f, 1.0f, (smRoll - offRoll) * 1.5f);
        state.tiltPitch = juce::jlimit (-1.0f, 1.0f, (smPitch - offPitch) * 1.5f);
    }
}
} // namespace ds
