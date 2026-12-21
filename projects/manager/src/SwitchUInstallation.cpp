#include "SwitchUInstallation.hpp"

#include <switchu/file_log.hpp>
#include <switch.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace switchu::manager {
namespace {

bool regularFileExists(const char* path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec) && !ec;
}

bool sameFileContents(const char* pathA, const char* pathB) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(pathA, ec) || ec) return false;
    ec.clear();
    if (!std::filesystem::is_regular_file(pathB, ec) || ec) return false;
    ec.clear();
    const auto szA = std::filesystem::file_size(pathA, ec);
    if (ec) return false;
    ec.clear();
    const auto szB = std::filesystem::file_size(pathB, ec);
    if (ec || szA != szB) return false;
    std::ifstream fa(pathA, std::ios::binary), fb(pathB, std::ios::binary);
    if (!fa || !fb) return false;
    std::array<char, 32 * 1024> ba{}, bb{};
    while (fa && fb) {
        fa.read(ba.data(), ba.size());
        fb.read(bb.data(), bb.size());
        const auto ga = fa.gcount(), gb = fb.gcount();
        if (ga != gb || std::memcmp(ba.data(), bb.data(), static_cast<std::size_t>(ga)) != 0)
            return false;
    }
    return fa.eof() && fb.eof();
}

bool copyFileAtomic(const char* src, const char* dst, std::error_code& ec) {
    const std::string tmp = std::string(dst) + ".tmp";
    std::filesystem::remove(tmp, ec);
    ec.clear();
    std::filesystem::copy_file(src, tmp, std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) return false;
    std::filesystem::rename(tmp, dst, ec);
    if (ec) {
        std::error_code rmEc;
        std::filesystem::remove(tmp, rmEc);
        return false;
    }
    return true;
}

ToggleResult failure(ToggleError error, int detail,
                     const SwitchUInstallation& installation) {
    return {false, error, detail, installation.inspect()};
}

} // namespace

InstallationSnapshot SwitchUInstallation::inspect() const {
    const bool active = regularFileExists(kActiveOverride);
    const bool hasPayload = regularFileExists(kDaemonPayload);
    const bool hasOtherBackup = regularFileExists(kOtherLauncherBackup);
    const bool movedAside = !active && regularFileExists(
        (std::string(kOverrideDirOff) + "/exefs.nsp").c_str());
    const bool disabledFile = regularFileExists(kDisabledOverride);

    InstallationSnapshot snapshot;
    snapshot.menuPayloadPresent = regularFileExists(kMenuMain)
        && regularFileExists(kMenuNpdm);

    // Dual-launcher mode (e.g. CardsNX backed up as exefs.nsp.other-launcher):
    // determine state by whether the active exefs.nsp matches TheLauncherNX's daemon.
    if (hasPayload && hasOtherBackup) {
        if (active && sameFileContents(kActiveOverride, kDaemonPayload))
            snapshot.state = InstallationState::Enabled;
        else if (active || disabledFile || movedAside)
            snapshot.state = InstallationState::Disabled;
        else
            snapshot.state = InstallationState::Disabled;
        return snapshot;
    }

    const bool disabled = disabledFile || movedAside;
    if (active && disabled)
        snapshot.state = InstallationState::Conflict;
    else if (active) {
        // If another launcher is in exefs.nsp (no backup yet) and we have our own payload,
        // treat TheLauncherNX as Disabled so the user can cleanly switch to it.
        if (hasPayload && !sameFileContents(kActiveOverride, kDaemonPayload))
            snapshot.state = InstallationState::Disabled;
        else
            snapshot.state = InstallationState::Enabled;
    } else if (disabled)
        snapshot.state = InstallationState::Disabled;
    else if (hasPayload && snapshot.menuPayloadPresent)
        snapshot.state = InstallationState::Disabled;
    else
        snapshot.state = InstallationState::Missing;
    return snapshot;
}

ToggleResult SwitchUInstallation::setEnabled(bool enabled) const {
    const InstallationSnapshot before = inspect();
    const InstallationState required = enabled
        ? InstallationState::Disabled
        : InstallationState::Enabled;
    if (before.state != required) {
        switchu::FileLog::log("[toggle] refused target=%s state=%u",
                              enabled ? "enabled" : "disabled",
                              static_cast<unsigned>(before.state));
        return failure(ToggleError::InvalidState, 0, *this);
    }
    if (enabled && !before.menuPayloadPresent) {
        switchu::FileLog::log("[toggle] refused enable: external menu payload missing");
        return failure(ToggleError::MissingMenuPayload, 0, *this);
    }

    std::error_code ec;
    const bool hasPayload = regularFileExists(kDaemonPayload);
    const bool hasOtherBackup = regularFileExists(kOtherLauncherBackup);
    const bool active = regularFileExists(kActiveOverride);

    if (hasPayload && (hasOtherBackup || (enabled && active && !sameFileContents(kActiveOverride, kDaemonPayload)))) {
        // Dual-launcher swap: never leave exefs.nsp.disabled beside exefs.nsp.
        std::filesystem::remove(kDisabledOverride, ec);
        ec.clear();
        if (enabled) {
            if (active && !hasOtherBackup && !sameFileContents(kActiveOverride, kDaemonPayload)) {
                if (!copyFileAtomic(kActiveOverride, kOtherLauncherBackup, ec))
                    return failure(ToggleError::RenameFailed, ec.value(), *this);
            }
            std::filesystem::create_directories(kOverrideDir, ec);
            ec.clear();
            if (!copyFileAtomic(kDaemonPayload, kActiveOverride, ec))
                return failure(ToggleError::RenameFailed, ec.value(), *this);
        } else {
            if (!copyFileAtomic(kOtherLauncherBackup, kActiveOverride, ec))
                return failure(ToggleError::RenameFailed, ec.value(), *this);
        }
    } else {
        // Single-launcher mode: classic exefs.nsp <-> exefs.nsp.disabled toggle.
        std::string source = enabled ? kDisabledOverride : kActiveOverride;
        std::string destination = enabled ? kActiveOverride : kDisabledOverride;
        if (enabled && !regularFileExists(kDisabledOverride)) {
            if (regularFileExists((std::string(kOverrideDirOff) + "/exefs.nsp").c_str())) {
                source = kOverrideDirOff;
                destination = kOverrideDir;
            } else if (hasPayload) {
                std::filesystem::create_directories(kOverrideDir, ec);
                ec.clear();
                if (!copyFileAtomic(kDaemonPayload, kActiveOverride, ec))
                    return failure(ToggleError::RenameFailed, ec.value(), *this);
                goto verify;
            }
        }
        std::filesystem::rename(source, destination, ec);
        if (ec && !enabled) {
            switchu::FileLog::log("[toggle] file rename failed ec=%d, moving the folder", ec.value());
            ec.clear();
            source = kOverrideDir;
            destination = kOverrideDirOff;
            std::filesystem::rename(source, destination, ec);
        }
        if (ec) {
            switchu::FileLog::log("[toggle] rename FAIL target=%s ec=%d",
                                  enabled ? "enabled" : "disabled", ec.value());
            return failure(ToggleError::RenameFailed, ec.value(), *this);
        }
    }

verify:
    const InstallationSnapshot after = inspect();
    const InstallationState expected = enabled
        ? InstallationState::Enabled
        : InstallationState::Disabled;
    if (after.state != expected) {
        switchu::FileLog::log("[toggle] verification FAIL expected=%u actual=%u",
                              static_cast<unsigned>(expected),
                              static_cast<unsigned>(after.state));
        return failure(ToggleError::VerificationFailed, 0, *this);
    }

    const Result commitResult = fsdevCommitDevice("sdmc");
    if (R_FAILED(commitResult))
        switchu::FileLog::log("[toggle] SD commit rc=0x%X (ignored)", commitResult);

    switchu::FileLog::log("[toggle] success target=%s",
                          enabled ? "enabled" : "disabled");
    return {true, ToggleError::None, 0, after};
}

} // namespace switchu::manager
