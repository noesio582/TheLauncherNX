#include "controller_detector.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace cards {
namespace {

std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    for (char& ch : out)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return out;
}

bool macEqual(const BtdrvAddress& a, const BtdrvAddress& b) {
    return std::memcmp(a.address, b.address, sizeof(a.address)) == 0;
}

bool macZero(const BtdrvAddress& a) {
    for (u8 b : a.address)
        if (b != 0) return false;
    return true;
}

std::string boundedString(const char* buf, size_t maxLen) {
    if (!buf || maxLen == 0) return {};
    const void* end = std::memchr(buf, '\0', maxLen);
    const size_t n = end ? static_cast<size_t>(static_cast<const char*>(end) - buf) : maxLen;
    return std::string(buf, n);
}

ControllerGlyphProfile classifyController(const std::string& name, u16 vid, u16 pid) {
    const std::string low = toLowerCopy(name);

    // Check Xbox BEFORE PlayStation because Bluetooth Xbox One/Series controllers
    // report the name "Xbox Wireless Controller", which contains "wireless controller".
    if (vid == 0x045E
        || low.find("xbox") != std::string::npos
        || low.find("xinput") != std::string::npos) {
        return ControllerGlyphProfile::Xbox;
    }

    // PlayStation (DualShock 3/4, DualSense, PS controllers)
    if (vid == 0x054C
        || low == "wireless controller"
        || low.find("dualsense") != std::string::npos
        || low.find("dualshock") != std::string::npos
        || low.find("playstation") != std::string::npos
        || low.find("sony") != std::string::npos
        || low.find("ps3") != std::string::npos
        || low.find("ps4") != std::string::npos
        || low.find("ps5") != std::string::npos) {
        return ControllerGlyphProfile::PlayStation;
    }

    // Wii U Pro Controller (check before generic RVL-CNT-01 match)
    if (low.find("rvl-cnt-01-uc") != std::string::npos || (vid == 0x057E && pid == 0x0330)) {
        return ControllerGlyphProfile::WiiUPro;
    }

    // Wii Remote / Wii Remote Plus / Balance Board (assumed without accessories)
    if (low.find("rvl-cnt-01") != std::string::npos
        || low.find("rvl-wbc-01") != std::string::npos
        || (vid == 0x057E && (pid == 0x0306 || pid == 0x0337))) {
        return ControllerGlyphProfile::WiiRemote;
    }

    return ControllerGlyphProfile::Switch;
}

} // namespace

ControllerDetector& ControllerDetector::instance() {
    static ControllerDetector inst;
    return inst;
}

ControllerDetector::~ControllerDetector() {
    exit();
}

void ControllerDetector::init() {
    if (m_initialized) return;
    mutexInit(&m_mutex);
    ueventCreate(&m_stopEvent, false);
    m_stopping.store(false);
    m_initialized = true;

    const Result rc = threadCreate(&m_thread, &ControllerDetector::threadEntry, this, nullptr, 0x10000, 0x3B, -2);
    if (R_SUCCEEDED(rc)) {
        const Result startRc = threadStart(&m_thread);
        if (R_SUCCEEDED(startRc)) {
            m_threadCreated = true;
        } else {
            threadClose(&m_thread);
            m_threadCreated = false;
        }
    }
}

void ControllerDetector::exit() {
    if (!m_initialized) return;
    m_stopping.store(true);
    ueventSignal(&m_stopEvent);
    if (m_threadCreated) {
        threadWaitForExit(&m_thread);
        threadClose(&m_thread);
        m_threadCreated = false;
    }
    m_initialized = false;
}

ControllerGlyphProfile ControllerDetector::activeProfile() const {
    if (!m_initialized) return ControllerGlyphProfile::Switch;
    mutexLock(&m_mutex);
    const GlyphOverride ov = m_override;
    const ControllerGlyphProfile det = m_detected;
    mutexUnlock(&m_mutex);
    if (ov != GlyphOverride::Auto) {
        return static_cast<ControllerGlyphProfile>(static_cast<int>(ov) - 1);
    }
    return det;
}

ControllerGlyphProfile ControllerDetector::detectedProfile() const {
    if (!m_initialized) return ControllerGlyphProfile::Switch;
    mutexLock(&m_mutex);
    const ControllerGlyphProfile det = m_detected;
    mutexUnlock(&m_mutex);
    return det;
}

ActiveControllerKind ControllerDetector::activeKind() const {
    if (!m_initialized) return ActiveControllerKind::JoyConPair;
    mutexLock(&m_mutex);
    const GlyphOverride ov = m_override;
    const ActiveControllerKind kind = m_kind;
    mutexUnlock(&m_mutex);
    if (ov == GlyphOverride::Xbox) return ActiveControllerKind::Xbox;
    if (ov == GlyphOverride::PlayStation) return ActiveControllerKind::PlayStation;
    if (ov == GlyphOverride::WiiRemote) return ActiveControllerKind::WiiRemote;
    return kind;
}

SingleJoyConSide ControllerDetector::singleJoyConSide() const {
    if (!m_initialized) return SingleJoyConSide::None;
    mutexLock(&m_mutex);
    const GlyphOverride ov = m_override;
    const SingleJoyConSide side = m_singleSide;
    mutexUnlock(&m_mutex);
    if (ov != GlyphOverride::Auto && ov != GlyphOverride::Switch)
        return SingleJoyConSide::None;
    return side;
}

bool ControllerDetector::isSingleJoyCon() const {
    return singleJoyConSide() != SingleJoyConSide::None;
}

std::string ControllerDetector::detectedDeviceName() const {
    if (!m_initialized) return {};
    mutexLock(&m_mutex);
    const std::string name = m_detectedName;
    mutexUnlock(&m_mutex);
    return name;
}

void ControllerDetector::setOverride(GlyphOverride ov) {
    if (!m_initialized) {
        m_override = ov;
        return;
    }
    mutexLock(&m_mutex);
    m_override = ov;
    mutexUnlock(&m_mutex);
}

GlyphOverride ControllerDetector::getOverride() const {
    if (!m_initialized) return m_override;
    mutexLock(&m_mutex);
    const GlyphOverride ov = m_override;
    mutexUnlock(&m_mutex);
    return ov;
}

const char* ControllerDetector::profileName(ControllerGlyphProfile p) {
    switch (p) {
        case ControllerGlyphProfile::PlayStation:   return "PlayStation";
        case ControllerGlyphProfile::Xbox:          return "Xbox";
        case ControllerGlyphProfile::WiiRemote:     return "Wii Remote";
        case ControllerGlyphProfile::WiiNunchuk:    return "Wii + Nunchuk";
        case ControllerGlyphProfile::WiiClassic:    return "Wii Classic";
        case ControllerGlyphProfile::WiiClassicPro: return "Wii Classic Pro";
        case ControllerGlyphProfile::WiiUPro:       return "Wii U Pro";
        default:                                    return "Switch";
    }
}

const char* ControllerDetector::overrideName(GlyphOverride o) {
    switch (o) {
        case GlyphOverride::Auto:          return "Auto";
        case GlyphOverride::Switch:        return "Switch";
        case GlyphOverride::PlayStation:   return "PlayStation";
        case GlyphOverride::Xbox:          return "Xbox";
        case GlyphOverride::WiiRemote:     return "Wii Remote";
        case GlyphOverride::WiiNunchuk:    return "Wii + Nunchuk";
        case GlyphOverride::WiiClassic:    return "Wii Classic";
        case GlyphOverride::WiiClassicPro: return "Wii Classic Pro";
        case GlyphOverride::WiiUPro:       return "Wii U Pro";
        default:                           return "Auto";
    }
}

void ControllerDetector::threadEntry(void* arg) {
    static_cast<ControllerDetector*>(arg)->threadLoop();
}

void ControllerDetector::refreshActiveController(bool hasHidsys, bool hasSetsys, bool hasBtm) {
    bool isHandheld = false;
    HidNpadIdType activeNpad = HidNpadIdType_No1;
    bool haveActiveNpad = false;
    u32 style = 0;
    BtdrvAddress targetMac{};
    std::string fallbackName;

    // 1. Check last active npad via hidsys.
    if (hasHidsys) {
        u32 lastNpad = 0;
        if (R_SUCCEEDED(hidsysGetLastActiveNpad(&lastNpad))) {
            activeNpad = static_cast<HidNpadIdType>(lastNpad);
            haveActiveNpad = true;
            if (lastNpad == HidNpadIdType_Handheld) {
                isHandheld = true;
            }
        }
    }

    if (!isHandheld) {
        if (haveActiveNpad) {
            style = hidGetNpadStyleSet(activeNpad);
        }
        if (style == 0) {
            for (int id = HidNpadIdType_No1; id <= HidNpadIdType_No8; ++id) {
                const u32 st = hidGetNpadStyleSet(static_cast<HidNpadIdType>(id));
                if (st != 0) {
                    activeNpad = static_cast<HidNpadIdType>(id);
                    style = st;
                    break;
                }
            }
        }
        if (style == 0) {
            const u32 hh = hidGetNpadStyleSet(HidNpadIdType_Handheld);
            if (hh & HidNpadStyleTag_NpadHandheld) {
                isHandheld = true;
                style = hh;
            }
        }
    }

    if (!isHandheld && (style & (HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight))) {
        const SingleJoyConSide side = (style & HidNpadStyleTag_NpadJoyLeft)
            ? SingleJoyConSide::Left : SingleJoyConSide::Right;
        HidNpadJoyHoldType hold = HidNpadJoyHoldType_Horizontal;
        hidGetNpadJoyHoldType(&hold);
        const ActiveControllerKind kind = (hold == HidNpadJoyHoldType_Vertical)
            ? ActiveControllerKind::JoyConSingleVert : ActiveControllerKind::JoyConSingleHoriz;
        mutexLock(&m_mutex);
        m_detected = ControllerGlyphProfile::Switch;
        m_kind = kind;
        m_singleSide = side;
        m_detectedName = side == SingleJoyConSide::Left ? "Joy-Con (L)" : "Joy-Con (R)";
        mutexUnlock(&m_mutex);
        return;
    }

    if (isHandheld || (style & HidNpadStyleTag_NpadHandheld)) {
        mutexLock(&m_mutex);
        m_detected = ControllerGlyphProfile::Switch;
        m_kind = ActiveControllerKind::JoyConPair;
        m_singleSide = SingleJoyConSide::None;
        m_detectedName = "Handheld";
        mutexUnlock(&m_mutex);
        return;
    }

    if (hasHidsys && style != 0) {
        HidsysUniquePadId pads[4]{};
        s32 padCount = 0;
        if (R_SUCCEEDED(hidsysGetUniquePadsFromNpad(activeNpad, pads, 4, &padCount))) {
            for (s32 i = 0; i < padCount; ++i) {
                HidNpadInterfaceType iface = HidNpadInterfaceType_Rail;
                if (R_SUCCEEDED(hidsysGetUniquePadInterface(pads[i], &iface)) && iface == HidNpadInterfaceType_Bluetooth) {
                    BtdrvAddress addr{};
                    if (R_SUCCEEDED(hidsysGetUniquePadBluetoothAddress(pads[i], &addr)) && !macZero(addr)) {
                        targetMac = addr;
                        break;
                    }
                }
            }
        }
    }

    // 2. If hidsys gave no active BT MAC (e.g. just booted before first button press),
    //    check btm for any currently connected HID controller.
    if (macZero(targetMac) && hasBtm) {
        if (hosversionAtLeast(13, 0, 0)) {
            BtmConnectedDeviceV13 connected[8]{};
            s32 count = 0;
            if (R_SUCCEEDED(btmGetDeviceCondition(BtmProfile_Hid, connected, 8, &count))) {
                for (s32 i = 0; i < count; ++i) {
                    if (!macZero(connected[i].address)) {
                        targetMac = connected[i].address;
                        fallbackName = boundedString(connected[i].name, sizeof(connected[i].name));
                        break;
                    }
                }
            }
        } else {
            BtmDeviceCondition cond{};
            if (R_SUCCEEDED(btmLegacyGetDeviceCondition(&cond))) {
                const BtmConnectedDeviceV1* devs = nullptr;
                u8 count = 0;
                if (hosversionAtLeast(9, 0, 0)) {
                    devs = cond.v900.devices;
                    count = cond.v900.connected_count;
                } else if (hosversionAtLeast(8, 0, 0)) {
                    devs = cond.v800.devices;
                    count = cond.v800.connected_count;
                } else if (hosversionAtLeast(5, 1, 0)) {
                    devs = cond.v510.devices;
                    count = cond.v510.connected_count;
                } else {
                    devs = cond.v100.devices;
                    count = cond.v100.connected_count;
                }
                if (devs && count > 0) {
                    if (count > 8) count = 8;
                    if (!macZero(devs[0].address)) {
                        targetMac = devs[0].address;
                        fallbackName = boundedString(devs[0].name, sizeof(devs[0].name));
                    }
                }
            }
        }
    }

    if (macZero(targetMac)) {
        const ActiveControllerKind fallbackKind = (style & HidNpadStyleTag_NpadJoyDual)
            ? ActiveControllerKind::JoyConPair
            : (style & HidNpadStyleTag_NpadFullKey)
                ? ActiveControllerKind::ProController
                : ActiveControllerKind::JoyConPair;
        mutexLock(&m_mutex);
        m_detected = ControllerGlyphProfile::Switch;
        m_kind = fallbackKind;
        m_singleSide = SingleJoyConSide::None;
        m_detectedName.clear();
        mutexUnlock(&m_mutex);
        return;
    }

    // 3. Look up real unspoofed name + VID/PID in set:sys first (MissionControl does not spoof set:sys).
    std::string devName;
    u16 vid = 0;
    u16 pid = 0;
    bool found = false;

    if (hasSetsys) {
        static SetSysBluetoothDevicesSettings paired[16]{};
        s32 total = 0;
        if (R_SUCCEEDED(setsysGetBluetoothDevicesSettings(&total, paired, 16))) {
            if (total > 16) total = 16;
            for (s32 i = 0; i < total; ++i) {
                if (macEqual(paired[i].addr, targetMac)) {
                    if (hosversionAtLeast(13, 0, 0)) {
                        devName = boundedString(paired[i].name2, sizeof(paired[i].name2));
                    }
                    if (devName.empty()) {
                        devName = boundedString(paired[i].name.name, sizeof(paired[i].name.name));
                    }
                    vid = paired[i].vid;
                    pid = paired[i].pid;
                    found = true;
                    break;
                }
            }
        }
    }

    // 4. Fallback to btm device info if set:sys didn't match.
    if (!found && hasBtm) {
        if (hosversionAtLeast(13, 0, 0)) {
            BtmDeviceInfoV13 infos[16]{};
            s32 total = 0;
            if (R_SUCCEEDED(btmGetDeviceInfo(BtmProfile_Hid, infos, 16, &total))) {
                if (total > 16) total = 16;
                for (s32 i = 0; i < total; ++i) {
                    if (macEqual(infos[i].addr, targetMac)) {
                        devName = boundedString(infos[i].name, sizeof(infos[i].name));
                        vid = infos[i].profile_info.hid_device_info.vid;
                        pid = infos[i].profile_info.hid_device_info.pid;
                        found = true;
                        break;
                    }
                }
            }
        } else {
            BtmDeviceInfoList list{};
            if (R_SUCCEEDED(btmLegacyGetDeviceInfo(&list))) {
                const u8 cnt = std::min<u8>(list.device_count, 10);
                for (u8 i = 0; i < cnt; ++i) {
                    if (macEqual(list.devices[i].addr, targetMac)) {
                        devName = boundedString(list.devices[i].name.name, sizeof(list.devices[i].name.name));
                        vid = list.devices[i].profile_info.hid_device_info.vid;
                        pid = list.devices[i].profile_info.hid_device_info.pid;
                        found = true;
                        break;
                    }
                }
            }
        }
    }

    if (devName.empty()) devName = fallbackName;

    const ControllerGlyphProfile det = classifyController(devName, vid, pid);
    const std::string low = toLowerCopy(devName);
    ActiveControllerKind kind = ActiveControllerKind::JoyConPair;
    if (det == ControllerGlyphProfile::Xbox) {
        kind = ActiveControllerKind::Xbox;
    } else if (det == ControllerGlyphProfile::PlayStation) {
        kind = ActiveControllerKind::PlayStation;
    } else if (det == ControllerGlyphProfile::WiiRemote) {
        kind = ActiveControllerKind::WiiRemote;
    } else if ((style & HidNpadStyleTag_NpadJoyDual) || low.find("joy-con") != std::string::npos) {
        kind = ActiveControllerKind::JoyConPair;
    } else if ((style & HidNpadStyleTag_NpadFullKey) || !devName.empty()) {
        kind = ActiveControllerKind::ProController;
    }

    mutexLock(&m_mutex);
    m_detected = det;
    m_kind = kind;
    m_singleSide = SingleJoyConSide::None;
    m_detectedName = devName;
    mutexUnlock(&m_mutex);
}

void ControllerDetector::threadLoop() {
    const bool hasHidsys = R_SUCCEEDED(hidsysInitialize());
    const bool hasSetsys = R_SUCCEEDED(setsysInitialize());
    const bool hasBtm = R_SUCCEEDED(btmInitialize());

    if (!hasHidsys && !hasSetsys && !hasBtm) {
        mutexLock(&m_mutex);
        m_detected = ControllerGlyphProfile::Switch;
        m_detectedName.clear();
        mutexUnlock(&m_mutex);
        waitSingle(waiterForUEvent(&m_stopEvent), UINT64_MAX);
        return;
    }

    Event connEvent{};
    const bool hasConnEvent = hasHidsys && R_SUCCEEDED(hidsysAcquireUniquePadConnectionEventHandle(&connEvent));
    Event btmEvent{};
    const bool hasBtmEvent = hasBtm && R_SUCCEEDED(btmAcquireDeviceConditionEvent(&btmEvent));

    while (!m_stopping.load()) {
        refreshActiveController(hasHidsys, hasSetsys, hasBtm);

        Waiter waiters[3];
        s32 waiterCount = 0;
        waiters[waiterCount++] = waiterForUEvent(&m_stopEvent);
        if (hasConnEvent) waiters[waiterCount++] = waiterForEvent(&connEvent);
        if (hasBtmEvent)  waiters[waiterCount++] = waiterForEvent(&btmEvent);

        s32 idx = -1;
        // 250ms wake interval keeps switching between already-connected pads responsive with zero spam.
        const Result rc = waitMulti(&idx, 250'000'000ULL, waiters[0],
                                    waiterCount > 1 ? waiters[1] : waiters[0],
                                    waiterCount > 2 ? waiters[2] : waiters[0]);
        if (R_SUCCEEDED(rc) && idx == 0) {
            break;
        }
        if (m_stopping.load()) {
            break;
        }
    }

    if (hasBtmEvent)  eventClose(&btmEvent);
    if (hasConnEvent) eventClose(&connEvent);
    if (hasBtm)    btmExit();
    if (hasSetsys) setsysExit();
    if (hasHidsys) hidsysExit();
}

} // namespace cards
