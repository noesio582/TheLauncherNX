#pragma once

#include <switch.h>

#include <atomic>
#include <cstdint>
#include <string>

namespace cards {

enum class ControllerGlyphProfile {
    Switch = 0,
    PlayStation,
    Xbox,
    WiiRemote,
    WiiNunchuk,
    WiiClassic,
    WiiClassicPro,
    WiiUPro
};

enum class GlyphOverride {
    Auto = 0,
    Switch,
    PlayStation,
    Xbox,
    WiiRemote,
    WiiNunchuk,
    WiiClassic,
    WiiClassicPro,
    WiiUPro
};

enum class ActiveControllerKind {
    JoyConPair = 0,       // Handheld rails or Dual Joy-Con pair
    JoyConSingleHoriz,    // Single Joy-Con (Left or Right) held horizontally
    JoyConSingleVert,     // Single Joy-Con (Left or Right) held vertically
    ProController,        // Switch Pro Controller / generic Switch fullkey
    Xbox,                 // Xbox Wireless Controller
    PlayStation,          // PlayStation DualShock / DualSense
    WiiRemote             // Bare horizontal Wii Remote (no accessories)
};

enum class SingleJoyConSide {
    None = 0,
    Left,
    Right
};

// Thread-safe Bluetooth controller detector living purely inside the launcher.
// Uses hidsys + set:sys (unspoofed Bluetooth device names/VID/PID) with btm
// fallback, avoiding btdrv's shared-memory HID report buffer so it coexists
// safely with hid-sysmodule and official MissionControl.
class ControllerDetector {
public:
    static ControllerDetector& instance();

    void init();
    void exit();

    ControllerGlyphProfile activeProfile() const;
    ControllerGlyphProfile detectedProfile() const;
    ActiveControllerKind activeKind() const;
    SingleJoyConSide singleJoyConSide() const;
    bool isSingleJoyCon() const;
    std::string detectedDeviceName() const;

    void setOverride(GlyphOverride ov);
    GlyphOverride getOverride() const;

    static const char* profileName(ControllerGlyphProfile p);
    static const char* overrideName(GlyphOverride o);

private:
    ControllerDetector() = default;
    ~ControllerDetector();
    ControllerDetector(const ControllerDetector&) = delete;
    ControllerDetector& operator=(const ControllerDetector&) = delete;

    static void threadEntry(void* arg);
    void threadLoop();
    void refreshActiveController(bool hasHidsys, bool hasSetsys, bool hasBtm);

    mutable Mutex m_mutex{};
    Thread m_thread{};
    UEvent m_stopEvent{};
    bool m_initialized = false;
    bool m_threadCreated = false;
    std::atomic<bool> m_stopping{false};

    ControllerGlyphProfile m_detected = ControllerGlyphProfile::Switch;
    ActiveControllerKind m_kind = ActiveControllerKind::JoyConPair;
    SingleJoyConSide m_singleSide = SingleJoyConSide::None;
    std::string m_detectedName;
    GlyphOverride m_override = GlyphOverride::Auto;
};

} // namespace cards
