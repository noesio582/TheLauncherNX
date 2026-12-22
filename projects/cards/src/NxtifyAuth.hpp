#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

namespace cards {

// Built-in Spotify pairing (librespot OAuth 2.0 Device Authorization Grant,
// RFC 8628 via https://spotify.com/pair) and optional one-click background
// service installer backed by the NXtify sysmodule (4200000000535754,
// "switify" IPC), so users can set up and sign in to Spotify directly from
// TheLauncherNX without installing an extra .nro.
// (Built into HOME only: NxtifyAuth.cpp compiles empty in the standalone .nro.)
class NxtifyAuth {
public:
    enum class State { Idle, Pairing, Saving, Installing, Done, Installed, Failed };

    ~NxtifyAuth() { cancel(); }

    bool serviceInstalled() const;
    static void ensureBootFlag();
    bool signedIn() const;
    std::string username() const;
    void refreshStatus();
    void signOut();

    bool beginPairing(std::string& error);
    bool beginInstallService(std::string& error);
    void cancel();

    State state() const;
    std::string statusText() const;
    std::string error() const;
    std::string userCode() const;
    std::string verifyUrl() const;
    std::string verifyUrlComplete() const;

private:
    void setStatus(State s, std::string text = {}, std::string err = {});
    void runPairing();
    void runInstallService();

    mutable std::mutex m_mu;
    std::thread m_thread;
    std::atomic<bool> m_stop{false};

    State m_state = State::Idle;
    std::string m_statusText;
    std::string m_error;
    std::string m_userCode;
    std::string m_verifyUrl;
    std::string m_verifyUrlComplete;

    mutable bool m_metaLoaded = false;
    mutable bool m_signedIn = false;
    mutable std::string m_username;
};

} // namespace cards
