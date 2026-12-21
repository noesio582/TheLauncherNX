#pragma once
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <string>

namespace switchu::lock_screen {
inline bool passwordFileSet() {
    std::ifstream in("sdmc:/config/TheLauncherNX/lock_password");
    size_t n = 0;
    std::string h;
    in >> n >> h;
    return h.size() == 64 && n >= 4 && n <= 8;
}

inline bool enabled(bool docked = false) {
    std::ifstream in("sdmc:/config/TheLauncherNX/settings.json");
    const auto settings = nlohmann::json::parse(in, nullptr, false);
    if (!settings.is_object()) return false;
    const auto at = settings.find("lockScreen");
    if (at == settings.end() || !at->is_boolean() || !at->get<bool>()) return false;
    const auto dockIt = settings.find("lockOffWhenDocked");
    const bool offDocked = dockIt != settings.end() && dockIt->is_boolean() && dockIt->get<bool>();
    if (offDocked && docked && !passwordFileSet()) return false;
    return true;
}
}
