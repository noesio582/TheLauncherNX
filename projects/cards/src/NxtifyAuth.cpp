#ifdef SWITCHU_MENU
#include "NxtifyAuth.hpp"

#include <sys/stat.h>

#include <curl/curl.h>
#include <minizip/unzip.h>
#include <nlohmann/json.hpp>
#include <switch.h>
#include <switchu/tls_roots.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

namespace cards {
namespace {

constexpr const char* kConfigDir = "sdmc:/config/NXtify";
constexpr const char* kOAuthFile = "sdmc:/config/NXtify/oauth.json";
constexpr const char* kCredentialsFile = "sdmc:/config/NXtify/credentials.json";
constexpr const char* kSessionFile = "sdmc:/config/NXtify/session.txt";
constexpr const char* kPlaybackSessionFile = "sdmc:/config/NXtify/playback-session.json";
constexpr const char* kNoMigrationFile = "sdmc:/config/NXtify/do-not-import-poc-credentials";
constexpr const char* kTempZipFile = "sdmc:/config/NXtify/overlay-install.zip";
constexpr const char* kServiceDir = "sdmc:/atmosphere/contents/4200000000535754";
constexpr const char* kServiceExefs = "sdmc:/atmosphere/contents/4200000000535754/exefs.nsp";
constexpr const char* kServiceFlagsDir = "sdmc:/atmosphere/contents/4200000000535754/flags";
constexpr const char* kServiceBoot2Flag = "sdmc:/atmosphere/contents/4200000000535754/flags/boot2.flag";
constexpr const char* kLatestReleaseApi = "https://api.github.com/repos/noesio582/NXtify/releases/latest";
constexpr u64 kNxtifyProgramId = 0x4200000000535754ULL;

constexpr const char* kClientId = "65b708073fc0480ea92a077233ca87bd";
constexpr const char* kDeviceAuthUrl = "https://accounts.spotify.com/oauth2/device/authorize";
constexpr const char* kTokenUrl = "https://accounts.spotify.com/api/token";
constexpr const char* kScopes =
    "streaming,app-remote-control,playlist-modify,playlist-modify-private,"
    "playlist-modify-public,playlist-read,playlist-read-collaborative,"
    "playlist-read-private,ugc-image-upload,user-follow-modify,user-follow-read,"
    "user-library-modify,user-library-read,user-modify,user-modify-playback-state,"
    "user-modify-private,user-personalized,user-read-birthdate,"
    "user-read-currently-playing,user-read-email,user-read-play-history,"
    "user-read-playback-position,user-read-playback-state,user-read-private,"
    "user-read-recently-played,user-top-read";

std::uint32_t currentIpNetOrder() {
    u32 ip = 0;
    if (R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
        if (R_FAILED(nifmGetCurrentIpAddress(&ip))) ip = 0;
        nifmExit();
    }
    return ip;
}

bool validLocalIp(std::uint32_t ip) {
    return ip != 0 && ip != 0xFFFFFFFFu && ip != 0x0100007Fu;
}

long long nowUnixSeconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string urlEncodeForm(const std::string& in) {
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(in.size() * 3);
    for (unsigned char c : in) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(hex[(c >> 4) & 0xF]);
            out.push_back(hex[c & 0xF]);
        }
    }
    return out;
}

bool fileExists(const char* path) {
    struct stat st{};
    return ::stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

void ensureDirRecursive(const std::string& path) {
    std::string cur;
    for (std::size_t i = 0; i < path.size(); ++i) {
        const char ch = path[i];
        cur.push_back(ch);
        if (ch == '/' && i > 0 && path[i - 1] != ':') {
            ::mkdir(cur.c_str(), 0777);
        }
    }
    if (!cur.empty() && cur.back() != '/' && cur.back() != ':') {
        ::mkdir(cur.c_str(), 0777);
    }
}

std::string normalizeZipPath(std::string s) {
    for (char& c : s) {
        if (c == '\\') c = '/';
    }
    while (s.size() >= 2 && s[0] == '.' && s[1] == '/') s.erase(0, 2);
    while (!s.empty() && s[0] == '/') s.erase(0, 1);
    return s;
}

size_t writeToString(char* p, size_t size, size_t n, void* out) {
    static_cast<std::string*>(out)->append(p, size * n);
    return size * n;
}

size_t writeToFile(char* p, size_t size, size_t n, void* out) {
    return std::fwrite(p, size, n, static_cast<std::FILE*>(out));
}

long httpPostForm(const std::string& url, const std::string& formBody, std::string& out) {
    out.clear();
    CURL* c = curl_easy_init();
    if (!c) return 0;
    curl_slist* hdrs = curl_slist_append(nullptr, "Content-Type: application/x-www-form-urlencoded");
    hdrs = curl_slist_append(hdrs, "Accept: application/json");
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_USERAGENT, "Spotify/127700358 Linux/0 (NXtify)");
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_POST, 1L);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, formBody.data());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, static_cast<long>(formBody.size()));
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, writeToString);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    const CURLcode rc = switchu::tls::perform(c, url, switchu::tls::kHomeCerts, [&out]() { out.clear(); });
    long status = 0;
    if (rc == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(c);
    return status;
}

long httpGetString(const std::string& url, std::string& out) {
    out.clear();
    CURL* c = curl_easy_init();
    if (!c) return 0;
    curl_slist* hdrs = curl_slist_append(nullptr, "Accept: application/vnd.github+json");
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_USERAGENT, "TheLauncherNX");
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, writeToString);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    const CURLcode rc = switchu::tls::perform(c, url, switchu::tls::kHomeCerts, [&out]() { out.clear(); });
    long status = 0;
    if (rc == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(c);
    return status;
}

long httpDownloadFile(const std::string& url, const char* path, std::atomic<bool>& stop) {
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return 0;
    CURL* c = curl_easy_init();
    if (!c) {
        std::fclose(f);
        return 0;
    }
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_USERAGENT, "TheLauncherNX");
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 120L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, writeToFile);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    auto xfer = [](void* clientp, curl_off_t, curl_off_t, curl_off_t, curl_off_t) -> int {
        return static_cast<std::atomic<bool>*>(clientp)->load() ? 1 : 0;
    };
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, +xfer);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &stop);

    const CURLcode rc = switchu::tls::perform(c, url, switchu::tls::kHomeCerts, [&f, path]() {
        std::fclose(f);
        f = std::fopen(path, "wb");
    });
    long status = 0;
    if (rc == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(c);
    if (f) std::fclose(f);
    if (rc != CURLE_OK || status < 200 || status >= 300) {
        std::remove(path);
    }
    return status;
}

bool extractServiceFromZip(const char* zipPath, std::string& errOut) {
    unzFile z = unzOpen(zipPath);
    if (!z) {
        errOut = "Could not open downloaded Spotify package.";
        return false;
    }

    const std::string prefix = "atmosphere/contents/4200000000535754/";
    bool extractedExefs = false;
    bool ok = true;

    int rc = unzGoToFirstFile(z);
    while (rc == UNZ_OK) {
        unz_file_info info{};
        char rawName[512] = {};
        if (unzGetCurrentFileInfo(z, &info, rawName, sizeof(rawName) - 1, nullptr, 0, nullptr, 0) != UNZ_OK) {
            ok = false;
            errOut = "Failed to read package entry.";
            break;
        }
        const std::string name = normalizeZipPath(rawName);
        if (name.rfind(prefix, 0) == 0 && !name.empty() && name.back() != '/') {
            const std::string rel = name.substr(prefix.size());
            if (!rel.empty() && rel.find("..") == std::string::npos) {
                const std::string dest = std::string(kServiceDir) + "/" + rel;
                const std::size_t slash = dest.find_last_of('/');
                if (slash != std::string::npos) {
                    ensureDirRecursive(dest.substr(0, slash));
                }
                if (unzOpenCurrentFile(z) == UNZ_OK) {
                    std::FILE* out = std::fopen(dest.c_str(), "wb");
                    if (!out) {
                        unzCloseCurrentFile(z);
                        ok = false;
                        errOut = "Failed to write Spotify service file.";
                        break;
                    }
                    std::vector<char> buf(32768);
                    int n = 0;
                    while ((n = unzReadCurrentFile(z, buf.data(), static_cast<unsigned int>(buf.size()))) > 0) {
                        if (std::fwrite(buf.data(), 1, static_cast<std::size_t>(n), out) != static_cast<std::size_t>(n)) {
                            ok = false;
                            errOut = "Write error while installing Spotify service.";
                            break;
                        }
                    }
                    std::fclose(out);
                    unzCloseCurrentFile(z);
                    if (n < 0 || !ok) {
                        ok = false;
                        if (errOut.empty()) errOut = "Corrupt Spotify service archive.";
                        break;
                    }
                    if (rel == "exefs.nsp") extractedExefs = true;
                } else {
                    ok = false;
                    errOut = "Failed to extract Spotify service entry.";
                    break;
                }
            }
        }
        rc = unzGoToNextFile(z);
    }

    unzClose(z);
    if (!ok) return false;
    if (!extractedExefs) {
        errOut = "Package did not contain the Spotify background service.";
        return false;
    }

    ensureDirRecursive(kServiceFlagsDir);
    if (std::FILE* flag = std::fopen(kServiceBoot2Flag, "wb")) {
        std::fclose(flag);
    }
    return true;
}

void restartNxtifyService() {
    if (!fileExists(kServiceExefs)) return;
    NxtifyAuth::ensureBootFlag();
    if (R_SUCCEEDED(pmshellInitialize())) {
        pmshellTerminateProgram(kNxtifyProgramId);
        svcSleepThread(400000000ULL);
        const NcmProgramLocation loc{kNxtifyProgramId, NcmStorageId_None, {}};
        u64 pid = 0;
        pmshellLaunchProgram(0, &loc, &pid);
        pmshellExit();
    }
}

} // namespace

bool NxtifyAuth::serviceInstalled() const {
    return fileExists(kServiceExefs);
}

void NxtifyAuth::ensureBootFlag() {
    if (!fileExists(kServiceExefs) || fileExists(kServiceBoot2Flag)) return;
    ensureDirRecursive(kServiceFlagsDir);
    if (std::FILE* f = std::fopen(kServiceBoot2Flag, "wb")) {
        std::fclose(f);
    }
}

bool NxtifyAuth::signedIn() const {
    std::lock_guard<std::mutex> lock(m_mu);
    if (!m_metaLoaded) {
        m_metaLoaded = true;
        m_signedIn = false;
        m_username.clear();

        // Check new librespot OAuth 2.0 token file first.
        {
            std::ifstream of(kOAuthFile);
            if (of.is_open()) {
                try {
                    const nlohmann::json j = nlohmann::json::parse(of);
                    const std::string at = j.value("access_token", "");
                    const std::string rt = j.value("refresh_token", "");
                    if (!at.empty() || !rt.empty()) {
                        m_signedIn = true;
                    }
                } catch (...) {}
            }
        }

        // Also read username from credentials.json (or legacy login).
        {
            std::ifstream f(kCredentialsFile);
            if (f.is_open()) {
                try {
                    const nlohmann::json j = nlohmann::json::parse(f);
                    const std::string user = j.value("username", "");
                    const std::string data = j.value("authData", "");
                    if (!user.empty() && !data.empty()) {
                        m_username = user;
                        m_signedIn = true;
                    }
                } catch (...) {}
            }
        }

        if (!m_signedIn) {
            struct stat st{};
            if (::stat(kSessionFile, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 16) {
                m_signedIn = true;
            }
        }
    }
    return m_signedIn;
}

std::string NxtifyAuth::username() const {
    (void)signedIn();
    std::lock_guard<std::mutex> lock(m_mu);
    return m_username;
}

void NxtifyAuth::refreshStatus() {
    std::lock_guard<std::mutex> lock(m_mu);
    m_metaLoaded = false;
}

void NxtifyAuth::signOut() {
    ensureDirRecursive(kConfigDir);
    std::remove(kOAuthFile);
    std::remove(kCredentialsFile);
    std::remove(kSessionFile);
    std::remove(kPlaybackSessionFile);
    if (std::FILE* f = std::fopen(kNoMigrationFile, "wb")) {
        std::fclose(f);
    }
    if (R_SUCCEEDED(pmshellInitialize())) {
        pmshellTerminateProgram(kNxtifyProgramId);
        pmshellExit();
    }
    std::lock_guard<std::mutex> lock(m_mu);
    m_metaLoaded = true;
    m_signedIn = false;
    m_username.clear();
    m_userCode.clear();
    m_verifyUrl.clear();
    m_verifyUrlComplete.clear();
    m_state = State::Idle;
    m_statusText.clear();
    m_error.clear();
}

NxtifyAuth::State NxtifyAuth::state() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_state;
}

std::string NxtifyAuth::statusText() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_statusText;
}

std::string NxtifyAuth::error() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_error;
}

std::string NxtifyAuth::userCode() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_userCode;
}

std::string NxtifyAuth::verifyUrl() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_verifyUrl;
}

std::string NxtifyAuth::verifyUrlComplete() const {
    std::lock_guard<std::mutex> lock(m_mu);
    return m_verifyUrlComplete;
}

void NxtifyAuth::setStatus(State s, std::string text, std::string err) {
    std::lock_guard<std::mutex> lock(m_mu);
    m_state = s;
    m_statusText = std::move(text);
    m_error = std::move(err);
}

void NxtifyAuth::cancel() {
    m_stop = true;
    if (m_thread.joinable()) m_thread.join();
    m_stop = false;
    std::lock_guard<std::mutex> lock(m_mu);
    if (m_state == State::Pairing || m_state == State::Saving || m_state == State::Installing) {
        m_state = State::Idle;
        m_statusText.clear();
        m_error.clear();
        m_userCode.clear();
        m_verifyUrl.clear();
        m_verifyUrlComplete.clear();
    }
}

bool NxtifyAuth::beginPairing(std::string& error) {
    cancel();
    if (!validLocalIp(currentIpNetOrder())) {
        error = "Connect to Wi-Fi first.";
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mu);
        m_userCode.clear();
        m_verifyUrl = "https://spotify.com/pair";
        m_verifyUrlComplete.clear();
    }
    m_stop = false;
    setStatus(State::Pairing, "Requesting pairing code...");
    m_thread = std::thread([this]() { runPairing(); });
    return true;
}

bool NxtifyAuth::beginInstallService(std::string& error) {
    cancel();
    if (!validLocalIp(currentIpNetOrder())) {
        error = "Connect to Wi-Fi first.";
        return false;
    }
    m_stop = false;
    setStatus(State::Installing, "Checking latest Spotify release...");
    m_thread = std::thread([this]() { runInstallService(); });
    return true;
}

void NxtifyAuth::runPairing() {
    if (!validLocalIp(currentIpNetOrder())) {
        setStatus(State::Failed, {}, "Connect to Wi-Fi first.");
        return;
    }

    auto sleepCancelable = [this](int totalMs) {
        for (int elapsed = 0; elapsed < totalMs && !m_stop.load(); elapsed += 200) {
            svcSleepThread(200000000ULL);
        }
    };

    const std::string authForm =
        std::string("client_id=") + urlEncodeForm(kClientId) +
        "&scope=" + urlEncodeForm(kScopes);

    std::string authBody;
    const long authStatus = httpPostForm(kDeviceAuthUrl, authForm, authBody);
    if (m_stop.load()) return;
    if (authStatus != 200 || authBody.empty()) {
        setStatus(State::Failed, {}, "Could not reach Spotify OAuth server.");
        return;
    }

    std::string deviceCode, userCode, verifyUrl, verifyComplete;
    int intervalSec = 5;
    int expiresIn = 600;
    try {
        const nlohmann::json j = nlohmann::json::parse(authBody);
        deviceCode = j.value("device_code", "");
        userCode = j.value("user_code", "");
        verifyUrl = j.value("verification_uri", "https://spotify.com/pair");
        verifyComplete = j.value("verification_uri_complete", verifyUrl);
        intervalSec = std::max(5, j.value("interval", 5));
        expiresIn = std::max(60, j.value("expires_in", 600));
    } catch (...) {
        setStatus(State::Failed, {}, "Invalid response from Spotify OAuth.");
        return;
    }

    if (deviceCode.empty() || userCode.empty()) {
        setStatus(State::Failed, {}, "Missing pairing code from Spotify.");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_mu);
        m_userCode = userCode;
        m_verifyUrl = verifyUrl;
        m_verifyUrlComplete = verifyComplete;
    }
    setStatus(State::Pairing, "Go to spotify.com/pair and enter the code");

    const long long deadline = nowUnixSeconds() + expiresIn;
    while (!m_stop.load() && nowUnixSeconds() < deadline) {
        sleepCancelable(intervalSec * 1000);
        if (m_stop.load()) return;

        const std::string pollForm =
            std::string("client_id=") + urlEncodeForm(kClientId) +
            "&grant_type=urn:ietf:params:oauth:grant-type:device_code" +
            "&device_code=" + urlEncodeForm(deviceCode);

        std::string pollBody;
        const long pollStatus = httpPostForm(kTokenUrl, pollForm, pollBody);
        if (m_stop.load()) return;
        if (pollBody.empty()) continue;

        try {
            const nlohmann::json pj = nlohmann::json::parse(pollBody);
            if (pollStatus == 200) {
                const std::string at = pj.value("access_token", "");
                const std::string rt = pj.value("refresh_token", "");
                const std::string sc = pj.value("scope", "");
                const long long tokExp = std::max<long long>(120, pj.value("expires_in", 3600LL));
                if (!at.empty()) {
                    setStatus(State::Saving, "Saving Spotify session...");
                    ensureDirRecursive(kConfigDir);
                    nlohmann::json out = {
                        {"client_id", kClientId},
                        {"access_token", at},
                        {"refresh_token", rt},
                        {"expires_at", nowUnixSeconds() + tokExp},
                        {"scope", sc},
                    };
                    std::ofstream f(kOAuthFile, std::ios::binary | std::ios::trunc);
                    if (!f.is_open()) {
                        setStatus(State::Failed, {}, "Could not write oauth.json.");
                        return;
                    }
                    f << out.dump();
                    f.close();
                    // Clear stale legacy credentials so NXtify cleanly bootstraps AP from oauth.json.
                    std::remove(kCredentialsFile);
                    std::remove(kNoMigrationFile);
                    restartNxtifyService();
                    {
                        std::lock_guard<std::mutex> lock(m_mu);
                        m_metaLoaded = true;
                        m_signedIn = true;
                    }
                    setStatus(State::Done, "Signed in to Spotify!");
                    return;
                }
            } else {
                const std::string err = pj.value("error", "");
                if (err == "authorization_pending") {
                    continue;
                } else if (err == "slow_down") {
                    intervalSec = std::min(intervalSec + 5, 30);
                    continue;
                } else if (err == "access_denied") {
                    setStatus(State::Failed, {}, "Authorization denied.");
                    return;
                } else if (err == "expired_token") {
                    setStatus(State::Failed, {}, "Pairing code expired.");
                    return;
                }
            }
        } catch (...) {
            continue;
        }
    }

    if (!m_stop.load()) {
        setStatus(State::Failed, {}, "Pairing timed out.");
    }
}

void NxtifyAuth::runInstallService() {
    std::string body;
    const long status = httpGetString(kLatestReleaseApi, body);
    if (m_stop.load()) return;
    if (status != 200 || body.empty()) {
        setStatus(State::Failed, {}, "Could not reach GitHub for Spotify release.");
        return;
    }

    std::string downloadUrl;
    try {
        const nlohmann::json rel = nlohmann::json::parse(body);
        if (rel.contains("assets") && rel["assets"].is_array()) {
            for (const auto& asset : rel["assets"]) {
                const std::string name = asset.value("name", "");
                if (name.rfind("NXtify-Overlay-", 0) == 0 &&
                    name.size() > 4 && name.substr(name.size() - 4) == ".zip") {
                    downloadUrl = asset.value("browser_download_url", "");
                    break;
                }
            }
        }
    } catch (...) {
        setStatus(State::Failed, {}, "Invalid release metadata from GitHub.");
        return;
    }

    if (downloadUrl.empty()) {
        setStatus(State::Failed, {}, "No Spotify service package found in latest release.");
        return;
    }

    setStatus(State::Installing, "Downloading Spotify background service...");
    ensureDirRecursive(kConfigDir);
    const long dlStatus = httpDownloadFile(downloadUrl, kTempZipFile, m_stop);
    if (m_stop.load()) {
        std::remove(kTempZipFile);
        return;
    }
    if (dlStatus < 200 || dlStatus >= 300 || !fileExists(kTempZipFile)) {
        setStatus(State::Failed, {}, "Failed to download Spotify service package.");
        return;
    }

    setStatus(State::Installing, "Installing Spotify background service...");
    std::string extractErr;
    const bool ok = extractServiceFromZip(kTempZipFile, extractErr);
    std::remove(kTempZipFile);
    if (!ok) {
        setStatus(State::Failed, {}, extractErr);
        return;
    }

    setStatus(State::Installed, "Spotify service installed!");
}

} // namespace cards
#endif
