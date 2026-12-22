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
    std::string m_detectedName;
    GlyphOverride m_override = GlyphOverride::Auto;
};

} // namespace cards
