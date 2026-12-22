#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <atomic>
#include <cstdint>

struct _SDL_GameController;

namespace ds
{
enum Btn : uint32_t
{
    Cross = 1u << 0, Circle = 1u << 1, Square = 1u << 2, Triangle = 1u << 3,
    Create = 1u << 4, PSButton = 1u << 5, Options = 1u << 6, L3 = 1u << 7, R3 = 1u << 8,
    L1 = 1u << 9, R1 = 1u << 10, DUp = 1u << 11, DDown = 1u << 12, DLeft = 1u << 13,
    DRight = 1u << 14, Touchpad = 1u << 15
};

// Lock-free snapshot shared between the (message-thread) poller and the audio threads.
struct PadState
{
    std::atomic<uint32_t> buttons { 0 };
    std::atomic<uint32_t> virtualButtons { 0 }; // clicks on the on-screen controller
    std::atomic<float> lt { 0 }, rt { 0 };
    std::atomic<float> lx { 0 }, ly { 0 }, rx { 0 }, ry { 0 }; // SDL orientation: up = negative y
    std::atomic<float> vrx { 0 }, vry { 0 };                    // virtual right stick
    std::atomic<float> tiltRoll { 0 }, tiltPitch { 0 };         // -1..1, recentred
    std::atomic<bool> connected { false };
    std::atomic<uint32_t> ledRgb { 0 };
    std::atomic<bool> ledEnabled { true };
};

struct PadInfo
{
    juce::String name;
    int deviceIndex = 0;
};

// One hub per process, shared by every plugin instance (juce::SharedResourcePointer).
class GamepadHub : private juce::Timer
{
public:
    GamepadHub();
    ~GamepadHub() override;

    PadState state;

    const juce::Array<PadInfo>& getDevices() const { return devices; }
    int getDevicesVersion() const { return devicesVersion; }
    juce::String getConnectedName() const { return connectedName; }
    juce::String getBatteryText() const;
    juce::String getPreferred() const { return preferred; }

    void selectDevice (const juce::String& name); // "" = automatic
    void rescan();
    void reconnect();           // full restart of the controller subsystem (use after a Bluetooth glitch)
    void requestRecentre() { recentreRequested = true; }

private:
    void timerCallback() override;
    void ensureInit();
    void openPreferred();
    void closePad();
    void readState();

    _SDL_GameController* pad = nullptr;
    bool sdlReady = false;
    bool hasLed = false;
    bool hasAccel = false;
    juce::Array<PadInfo> devices;
    int devicesVersion = 0;
    juce::String preferred, connectedName;
    std::atomic<bool> recentreRequested { false };
    float rawRoll = 0, rawPitch = 0, offRoll = 0, offPitch = 0, smRoll = 0, smPitch = 0;
    uint32_t lastLed = 0xffffffffu;
    juce::int64 lastLedMs = 0;
};
} // namespace ds
