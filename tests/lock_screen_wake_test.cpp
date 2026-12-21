#include <switchu/lock_screen_policy.hpp>
#include <switchu/lock_screen_preferences.hpp>
#include <switchu/smi_protocol.hpp>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>

int main() {
    using namespace switchu::lock_screen;
    assert(wakeTarget(true, false, true) == WakeTarget::LockedMenu);
    assert(wakeTarget(true, false, false) == WakeTarget::LockedMenu);
    assert(wakeTarget(true, true, true) == WakeTarget::ExistingMenu);
    assert(wakeTarget(true, true, false) == WakeTarget::ExistingMenu);
    assert(wakeTarget(false, false, true) == WakeTarget::Application);
    assert(wakeTarget(false, false, false) == WakeTarget::Menu);
    assert(wakeTarget(false, true, true) == WakeTarget::ExistingMenu);
    assert(wakeTarget(false, true, false) == WakeTarget::ExistingMenu);
    assert(startLocked(false, true, true));
    assert(startLocked(false, true, false));
    assert(startLocked(true, false, true));
    assert(!startLocked(false, false, true));
    assert(!startLocked(true, false, false));
    // Docked bypass rules: off when docked unless a password is set.
    assert(!shouldLock(false, false, false, false));
    assert(!shouldLock(false, true, false, true));
    assert(shouldLock(true, false, true, false));
    assert(shouldLock(true, true, false, false));
    assert(!shouldLock(true, true, true, false));
    assert(shouldLock(true, true, true, true));
    static_assert(static_cast<unsigned>(switchu::smi::MenuStartMode::WakeUp) == 3);
    static_assert(sizeof(switchu::smi::SystemStatus) == 80);

    ControllerNoticeGate gate;
    assert(gate.observe(0, false, false) == 0);
    assert(gate.observe(1, true, false) == 0);
    assert(gate.observe(0, true, false) == 0);
    assert(gate.observe(0, false, false) == 0);
    assert(gate.observe(1, false, false) == 1);
    assert(gate.observe(0, false, false) == -1);
    assert(gate.observe(1, false, true) == 0);
    assert(gate.observe(1, true, false) == 0);
    assert(gate.observe(1, false, false) == 0);

    namespace fs = std::filesystem;
    const auto original = fs::current_path();
    char temporary[] = "/tmp/homenx-wake-tests-XXXXXX";
    assert(mkdtemp(temporary));
    fs::current_path(temporary);
    fs::create_directories("sdmc:/config/TheLauncherNX");
    std::ofstream("sdmc:/config/TheLauncherNX/settings.json") << R"({"lockScreen":true,"lockOffWhenDocked":false})";
    assert(enabled(false));
    assert(enabled(true));
    std::ofstream("sdmc:/config/TheLauncherNX/settings.json") << R"({"lockScreen":true,"lockOffWhenDocked":true})";
    assert(enabled(false));
    assert(!enabled(true)); // docked + no password -> lock skipped
    std::ofstream("sdmc:/config/TheLauncherNX/lock_password")
        << "4 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    assert(enabled(true)); // password set -> lock stays on even when docked
    fs::remove("sdmc:/config/TheLauncherNX/lock_password");
    std::ofstream("sdmc:/config/TheLauncherNX/settings.json") << R"({"lockScreen":false,"lockOffWhenDocked":false})";
    assert(!enabled(false));
    std::ofstream("sdmc:/config/TheLauncherNX/settings.json") << "invalid JSON";
    assert(!enabled(false));
    fs::current_path(original);
    fs::remove_all(temporary);
}
