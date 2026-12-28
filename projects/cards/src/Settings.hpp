#pragma once
#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace cards {

struct CustomPage {
    std::string name;
    std::vector<std::string> titles;
};

// A folder in the grid view: some of a page's cards together (their ids, 16 hex digits).
// Settings > Customisation > Show on HOME: the parts that can be turned off.
enum HidePart { kHideDiscord = 1, kHideSort = 2, kHideBell = 4, kHideMusic = 8, kHidePower = 16, kHideGrid = 32 };

struct GridFolder {
    std::string name;
    int page = 0;
    std::vector<std::string> titles;
};

// Writes `data` to `path` on CardsNX's writer thread (Library.cpp): the
// screen's thread never waits on the SD card, which an install or the
// pictures can keep busy for seconds. The newest data for a path wins.
void writeLater(const std::string& path, std::string data);
void flushWrites(); // everything written (before HOME closes)

// CardsNX's settings (the gear, or the Nintendo page > Settings), in
// sdmc:/config/TheLauncherNX/settings.json.
struct Settings {
    static constexpr int kBuiltinPages = 4;
    static constexpr int kMaxCustomPages = 8;
    static constexpr int kMaxPages = kBuiltinPages + kMaxCustomPages;
    std::vector<CustomPage> customPages;
    std::vector<GridFolder> folders; // the grid view's folders
    int gridCard = 0; // a card that opens the grid view: 0 none, 1 at the front, 2 at the back
    bool lite = false;   // Settings > Customisation > Lite mode: fewer animations and effects
    int gameStyle = 0;   // Settings > Customisation > Game style: 0 off, 1 Mario Kart, 2 Splatoon, 3 Persona 5, 4 Zelda
    int liteSaved = 3;   // (Animations and Moving background as they were: 1, 2; back when it's off)
    int hide = 0;        // Settings > Customisation > Show on HOME: the parts turned off (HidePart bits)
    struct PictureFit { float zoom = 1.f, x = 0.f, y = 0.f; };
    std::map<std::string, PictureFit> fits; // + > Pictures > Fit: "card:<id>" / "bg:<id>"
    bool notificationCards = true;
    bool lockGameBanner = true; // the playing game's background behind the lock screen's clock
    bool lockGameTitle = true;  // its title picture (or name) on the lock screen
    bool music = true;
    int musicVolume = 60;     // 0..100
    bool shuffle = false;
    bool repeat = false;      // the same song again
    bool musicInGames = true; // YouTube Music keeps playing when a game starts (Settings > Sound)
    bool sounds = true;
    int soundVolume = 80;     // 0..100
    bool players = false;     // Nextendo's green dots (optional)
    bool motion = true;       // animations (off: things move straight to place)
    bool bgMotion = true;     // the background art drifts
    int startPage = 0;        // (old: the page order's first is where it opens now)
    std::vector<int> pageOrder = {0, 1, 2, 3}; // the pages in order: 0 games, 1 homebrew, 2 Nintendo, 3 media, then custom pages
    int lastPage = -1; // the custom page something was started from: back there afterwards
    int sort = 1;             // 0 last played, 1 title, 2 most played, 3 my order (Plus > Move)
    int haze = 45;            // how much the background art is softened, 0..80
    bool boxArt = true;       // box covers on cards (off: the eShop banner)
    int accent = 0;           // the focus colour (see kAccents)
    int glass = 1;            // 0 clear, 1 frosted, 2 dark
    int layout = 0;           // 0 the row, 1 Halo: the chosen game in the middle (Settings > Look > Layout)
    int style = 1;            // 0 Basic, 1 Material 3 (default), 2 Soft, 3 Snow, 4 Big Picture, 5 Blades, 6 Metro, 7 Wii U (beta), 8 PS5 (beta)
    int gameCardDisplay = 0;
    int gameCardIcons = 0;
    bool showInsertedGameCardIcon() const { return gameCardIcons >= 1; }
    bool showRequiredGameCardIcon() const { return gameCardIcons == 2; }
    int launchStyle = 1;      // starting a game: 0 card jump, 1 splash (default), 2 card zoom, 3 card flip, 4 dive in, 5 off
    bool clock24 = true;
    bool showFree = false;       // free space in the status pill (optional)
    bool showTemp = false;       // the chip's temperature in the status pill (optional)
    bool showBell = false;       // notifications bell chip in the status pill (optional)
    bool showNowPlaying = false; // Now Playing chip in the status pill (optional, off by default)
    bool showController = true;  // Active controller type tile in the status bar
    bool statusBarV2 = false;    // migration flag for clean 2-chip default (user+clock, battery)
    std::vector<std::string> statusBarOrder = {"user", "controller", "nowplaying", "players", "bell", "battery", "free", "temp"};
    std::vector<std::string> sidebarOrder = {"discord", "page:0", "page:1", "page:2", "page:3", "music", "power", "settings"};
    std::vector<std::string> sidebarHidden;
    bool titlePics = true;    // a 3D picture by the game's name in the panel
    // Homebrew moved by hand (+ > Move to Media / Move to Homebrew): .nro paths,
    // NRO forwarders' title IDs. Out: the ones Media takes by itself, kept out.
    std::vector<std::string> mediaIn, mediaOut;
    std::vector<std::string> gamesIn, gamesOut; // moved by hand onto / off the Games page (ports, ...)
    std::vector<std::string> fullCards;         // homebrew drawn as games' cards (+ > Show as a full card)
    std::uint64_t nroHash = 0;  // the .nro files at the last full read (homebrewHash)
    int titles = -1;            // the installed titles then (installedTitleCount)
    bool askUser = false;       // starting a game asks who's playing, as Nintendo's HOME does
    std::string panelApp = "news"; // the panel's right button: "news", "" nothing, else a card's id (hex)
    bool lockScreen = false;    // a lock screen when the console wakes
    bool lockOffWhenDocked = false; // skip lock screen while docked unless a password is set
    bool lockMusic = false;     // the menu's music keeps playing on the lock screen
    bool keepHomebrew = true;   // HOME leaves a homebrew app open to resume, as a game (off: HOME closes it)
    std::string hbPath, hbHost; // the homebrew app left open and the game it runs as (HOME only)
    std::map<std::string, std::string> hiddenCards; // cards hidden with + (their ids and names): still installed
    int sheetBack = -1, sheetBackRow = 0; // Settings' tab and row while one of Nintendo's screens is open (HOME only)
    std::vector<int> hiddenPages; // pages not shown (ZL / ZR skip them; one always stays)
    bool switube = false;       // SD background player instead of HOME music (legacy settings key)
    bool spotify = false;       // Spotify background player ("switify" IPC / NXtify sysmodule) instead of HOME music / YouTube Music
    bool autoPlayMusic = false; // Auto-play music when the console boots
    std::string autoPlayPlaylist; // Specific playlist/track name to start on boot ("" = default)
    bool nativeKeyboard = false; // Use Nintendo Switch native swkbd instead of TheLauncherNX keyboard
    bool nativeAlbum = false;    // Use Nintendo Switch native Album instead of TheLauncherNX gallery (Nintendo section only)
    enum MapBtn { kMapOff = 0, kMapL = 1, kMapR = 2, kMapZL = 3, kMapZR = 4, kMapY = 5 };
    int mapDiscord = kMapL;     // Discord shortcut button (Off or L/R/ZL/ZR/Y)
    int mapQuick = kMapR;       // Quick Settings shortcut button (Off or L/R/ZL/ZR/Y)
    int mapSearch = kMapY;      // Search shortcut button (L/R/ZL/ZR/Y)
    int mapPages = 0;           // Switch pages pair: 0 = ZL/ZR, 1 = L/R
    int glyphOverride = 0;      // Controller glyph profile: 0 = Auto, 1..8 = Switch..WiiUPro
    std::map<std::string, std::uint64_t> recentTimes; // Persisted local launch timestamps by idText(id)
    int deckPlay = 1;           // A on a game: -1 not asked yet, 0 straight in, 1 its page first (default)
    int musicPlayer() const { return spotify ? 2 : (switube ? 1 : 0); }
    void setMusicPlayer(int mode) { switube = (mode == 1); spotify = (mode == 2); }
    long long picturesAt = 0;   // when every game's pictures were last made sure of (seconds)
    long long achSeenAt = 0;    // the newest achievement HOME has said (seconds; 0: none said yet)
    bool introDone = false;     // the first-time intro was shown
    std::string wallpaper;      // one picture behind everything ("" = each game's art)
    std::map<std::string, std::string> names; // + > Rename: by title ID (hex) or .nro path
    std::vector<std::string> sheetOrder; // Settings' tabs by name, in his order (new ones after)
    std::string user;         // who games start as (hex), "" = the last one who played
    std::string lastGame;     // the last game (or app) started from here, hex
    long long listsAt = 0;    // when the games and apps were last read in full (seconds since 1970)
    bool perfLog = false;      // sdmc:/config/TheLauncherNX/perf.log: start-up times and slow frames
    bool betaUpdates = false;  // Check the GitHub "beta" pre-release channel in addition to "latest"
    bool discordAlerts = true; // Show background Discord message notifications on HOME
    bool discordFsHintSeen = false; // First-time fullscreen Discord hint shown
    std::string language;     // "es", "ja", ... ("" = the console's)
    std::vector<std::string> order[kMaxPages]; // My order, per page: ids (hex)

    void normalizePages() {
        if (customPages.size() > kMaxCustomPages) customPages.resize(kMaxCustomPages);
        const int count = kBuiltinPages + static_cast<int>(customPages.size());
        std::vector<int> valid;
        for (int page : pageOrder)
            if (page >= 0 && page < count && std::find(valid.begin(), valid.end(), page) == valid.end()) valid.push_back(page);
        for (int page = 0; page < count; ++page)
            if (std::find(valid.begin(), valid.end(), page) == valid.end()) valid.push_back(page);
        pageOrder = std::move(valid);
        hiddenPages.erase(std::remove_if(hiddenPages.begin(), hiddenPages.end(), [count](int page) {
            return page < 0 || page >= count;
        }), hiddenPages.end());
        std::sort(hiddenPages.begin(), hiddenPages.end());
        hiddenPages.erase(std::unique(hiddenPages.begin(), hiddenPages.end()), hiddenPages.end());
        if (static_cast<int>(hiddenPages.size()) == count) hiddenPages.erase(hiddenPages.begin());
    }

    void normalizeSidebar() {
        auto validId = [](const std::string& id) {
            if (id == "discord" || id == "music" || id == "power" || id == "settings"
                || id == "news" || id == "search" || id == "users" || id == "quick")
                return true;
            if (id.rfind("page:", 0) == 0) {
                const int p = std::atoi(id.c_str() + 5);
                return p >= 0 && p < kMaxPages;
            }
            return false;
        };
        std::vector<std::string> out;
        for (const auto& id : sidebarOrder)
            if (validId(id) && std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
        for (const char* def : {"discord", "page:0", "page:1", "page:2", "page:3", "music", "power", "settings"})
            if (std::find(out.begin(), out.end(), def) == out.end()) out.push_back(def);
        const int count = kBuiltinPages + static_cast<int>(customPages.size());
        for (int p = kBuiltinPages; p < count; ++p) {
            const std::string id = "page:" + std::to_string(p);
            if (std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
        }
        sidebarOrder = std::move(out);
        sidebarHidden.erase(std::remove_if(sidebarHidden.begin(), sidebarHidden.end(), [&](const std::string& id) {
            return id == "settings" || !validId(id);
        }), sidebarHidden.end());
        std::sort(sidebarHidden.begin(), sidebarHidden.end());
        sidebarHidden.erase(std::unique(sidebarHidden.begin(), sidebarHidden.end()), sidebarHidden.end());
    }

    void normalizeStatusBar() {
        auto validId = [](const std::string& id) {
            return id == "user" || id == "controller" || id == "nowplaying" || id == "players" || id == "bell"
                || id == "battery" || id == "free" || id == "temp";
        };
        std::vector<std::string> out;
        for (const auto& id : statusBarOrder)
            if (validId(id) && std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
        for (const char* def : {"user", "controller", "nowplaying", "players", "bell", "battery", "free", "temp"})
            if (std::find(out.begin(), out.end(), def) == out.end()) out.push_back(def);
        statusBarOrder = std::move(out);
    }

    static bool isValidMapBtn(int b) { return b >= kMapOff && b <= kMapY; }
    static bool isPageBtn(int pages, int b) {
        return pages == 1 ? (b == kMapL || b == kMapR) : (b == kMapZL || b == kMapZR);
    }
    void normalizeControls() {
        mapPages = (mapPages == 1) ? 1 : 0;
        if (!isValidMapBtn(mapDiscord)) mapDiscord = kMapL;
        if (!isValidMapBtn(mapQuick)) mapQuick = kMapR;
        if (!isValidMapBtn(mapSearch) || mapSearch == kMapOff) mapSearch = kMapY;
        const bool badPages = isPageBtn(mapPages, mapDiscord) || isPageBtn(mapPages, mapQuick) || isPageBtn(mapPages, mapSearch);
        const bool collide = (mapDiscord != kMapOff && (mapDiscord == mapQuick || mapDiscord == mapSearch))
                          || (mapQuick != kMapOff && mapQuick == mapSearch);
        if (badPages || collide) {
            mapPages = 0;
            mapDiscord = kMapL;
            mapQuick = kMapR;
            mapSearch = kMapY;
        }
    }

    static constexpr const char* kPath = "sdmc:/config/TheLauncherNX/settings.json";

    bool pinGameCard() const { return (gameCardDisplay & 1) != 0; }
    bool showGameCardTitle() const { return (gameCardDisplay & 2) != 0; }

    static bool parseJsonFile(const std::string& path, nlohmann::json& out) {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (content.empty()) return false;
        auto parsed = nlohmann::json::parse(content, nullptr, false);
        if (parsed.is_discarded() || !parsed.is_object()) return false;
        out = std::move(parsed);
        return true;
    }

    template <typename T>
    static void readField(const nlohmann::json& j, const char* key, T& out) {
        try {
            if (j.contains(key)) out = j.at(key).get<T>();
        } catch (...) {
        }
    }

    void load() {
        nlohmann::json j;
        bool loaded = parseJsonFile(kPath, j);
        bool recovered = false;
        if (!loaded) {
            loaded = parseJsonFile(std::string(kPath) + ".part", j);
            if (loaded) recovered = true;
        }
        if (!loaded) {
            loaded = parseJsonFile(std::string(kPath) + ".bak", j);
            if (loaded) recovered = true;
        }
        if (loaded) {
            readField(j, "music", music);
            readField(j, "musicVolume", musicVolume);
            readField(j, "shuffle", shuffle);
            readField(j, "repeat", repeat);
            readField(j, "musicInGames", musicInGames);
            readField(j, "sounds", sounds);
            readField(j, "soundVolume", soundVolume);
            readField(j, "players", players);
            readField(j, "motion", motion);
            readField(j, "bgMotion", bgMotion);
            readField(j, "startPage", startPage);
            readField(j, "pageOrder", pageOrder);
            try {
                if (j.contains("customPages") && j["customPages"].is_array()) {
                    customPages.clear();
                    for (const auto& page : j["customPages"]) {
                        if (!page.is_object() || !page.contains("name") || !page["name"].is_string()) continue;
                        CustomPage custom;
                        custom.name = page["name"].get<std::string>();
                        if (custom.name.empty()) continue;
                        if (page.contains("titles") && page["titles"].is_array())
                            for (const auto& id : page["titles"])
                                if (id.is_string() && std::find(custom.titles.begin(), custom.titles.end(), id.get<std::string>()) == custom.titles.end())
                                    custom.titles.push_back(id.get<std::string>());
                        customPages.push_back(std::move(custom));
                        if (customPages.size() == kMaxCustomPages) break;
                    }
                }
            } catch (...) {}
            readField(j, "gridCard", gridCard);
            readField(j, "lite", lite);
            readField(j, "gameStyle", gameStyle);
            gameStyle = std::clamp(gameStyle, 0, 4);
            readField(j, "liteSaved", liteSaved);
            readField(j, "hide", hide);
            try {
                if (j.contains("fits") && j["fits"].is_object()) {
                    fits.clear();
                    for (const auto& [key, v] : j["fits"].items())
                        if (v.is_array() && v.size() == 3 && v[0].is_number() && v[1].is_number() && v[2].is_number())
                            fits[key] = {std::clamp(v[0].get<float>(), 0.25f, 4.f), std::clamp(v[1].get<float>(), -.5f, .5f),
                                         std::clamp(v[2].get<float>(), -.5f, .5f)};
                }
            } catch (...) {}
            try {
                if (j.contains("folders") && j["folders"].is_array()) {
                    folders.clear();
                    for (const auto& f : j["folders"]) {
                        if (!f.is_object() || !f.contains("name") || !f["name"].is_string()) continue;
                        GridFolder folder;
                        folder.name = f["name"].get<std::string>();
                        folder.page = f.value("page", 0);
                        if (f.contains("titles") && f["titles"].is_array())
                            for (const auto& id : f["titles"])
                                if (id.is_string()) folder.titles.push_back(id.get<std::string>());
                        if (!folder.name.empty() && folders.size() < 64) folders.push_back(std::move(folder));
                    }
                }
            } catch (...) {}
            readField(j, "notificationCards", notificationCards);
            readField(j, "lastPage", lastPage);
            readField(j, "lockGameBanner", lockGameBanner);
            readField(j, "lockGameTitle", lockGameTitle);
            readField(j, "sortOrder", sort);
            readField(j, "haze", haze);
            readField(j, "boxArt", boxArt);
            readField(j, "accent", accent);
            readField(j, "glass", glass);
            readField(j, "style", style);
            if (style < 0 || style > 8) style = 1;
            readField(j, "layout", layout);
            layout = std::clamp(layout, 0, 1);
            readField(j, "gameCardDisplay", gameCardDisplay);
            gameCardDisplay = std::clamp(gameCardDisplay, 0, 3);
            readField(j, "gameCardIcons", gameCardIcons);
            gameCardIcons = std::clamp(gameCardIcons, 0, 2);
            readField(j, "launchStyle", launchStyle);
            readField(j, "clock24", clock24);
            readField(j, "statusBarV2", statusBarV2);
            if (statusBarV2) {
                readField(j, "showFree", showFree);
                readField(j, "showTemp", showTemp);
                readField(j, "showBell", showBell);
                readField(j, "showNowPlaying", showNowPlaying);
                readField(j, "players", players);
            } else {
                showFree = false;
                showTemp = false;
                showBell = false;
                showNowPlaying = false;
                players = false;
                statusBarV2 = true;
            }
            readField(j, "statusBarOrder", statusBarOrder);
            readField(j, "showController", showController);
            readField(j, "sidebarOrder", sidebarOrder);
            readField(j, "sidebarHidden", sidebarHidden);
            readField(j, "titlePics", titlePics);
            readField(j, "mediaIn", mediaIn);
            readField(j, "mediaOut", mediaOut);
            readField(j, "gamesIn", gamesIn);
            readField(j, "gamesOut", gamesOut);
            readField(j, "fullCards", fullCards);
            readField(j, "nroHash", nroHash);
            readField(j, "titles", titles);
            readField(j, "askUser", askUser);
            readField(j, "panelApp", panelApp);
            readField(j, "lockScreen", lockScreen);
            readField(j, "lockOffWhenDocked", lockOffWhenDocked);
            readField(j, "lockMusic", lockMusic);
            readField(j, "keepHomebrew", keepHomebrew);
            readField(j, "hbPath", hbPath);
            readField(j, "hbHost", hbHost);
            readField(j, "hiddenCards", hiddenCards);
            readField(j, "sheetBack", sheetBack);
            readField(j, "sheetBackRow", sheetBackRow);
            readField(j, "hiddenPages", hiddenPages);
            readField(j, "switube", switube);
            bool legacyNxtify = false;
            readField(j, "spotify", spotify);
            readField(j, "nxtify", legacyNxtify);
            spotify = spotify || legacyNxtify;
            if (spotify) switube = false;
            readField(j, "autoPlayMusic", autoPlayMusic);
            readField(j, "autoPlayPlaylist", autoPlayPlaylist);
            readField(j, "nativeKeyboard", nativeKeyboard);
            readField(j, "nativeAlbum", nativeAlbum);
            readField(j, "mapDiscord", mapDiscord);
            readField(j, "mapQuick", mapQuick);
            readField(j, "mapSearch", mapSearch);
            readField(j, "mapPages", mapPages);
            readField(j, "glyphOverride", glyphOverride);
            glyphOverride = std::clamp(glyphOverride, 0, 8);
            try {
                if (j.contains("recentTimes") && j["recentTimes"].is_object()) {
                    for (auto it = j["recentTimes"].begin(); it != j["recentTimes"].end(); ++it) {
                        if (it.value().is_number_unsigned()) recentTimes[it.key()] = it.value().get<std::uint64_t>();
                        else if (it.value().is_number_integer() && it.value().get<long long>() > 0)
                            recentTimes[it.key()] = static_cast<std::uint64_t>(it.value().get<long long>());
                    }
                }
            } catch (...) {}
            readField(j, "deckPlay", deckPlay);
            readField(j, "picturesAt", picturesAt);
            readField(j, "achSeenAt", achSeenAt);
            readField(j, "intro2", introDone); // (the new intro: everyone sees it once)
            readField(j, "wallpaper", wallpaper);
            readField(j, "names", names);
            readField(j, "sheetOrder", sheetOrder);
            readField(j, "user", user);
            readField(j, "lastGame", lastGame);
            readField(j, "listsAt", listsAt);
            readField(j, "perfLog", perfLog);
            readField(j, "betaUpdates", betaUpdates);
            readField(j, "discordAlerts", discordAlerts);
            readField(j, "discordFsHintSeen", discordFsHintSeen);
            readField(j, "language", language);
            const char* const keys[4] = {"orderGames", "orderHomebrew", "orderNintendo", "orderMedia"};
            for (int p = 0; p < 4; ++p) readField(j, keys[p], order[p]);
        }
        normalizePages();
        normalizeControls();
        normalizeSidebar();
        normalizeStatusBar();
        if (recovered) save();
    }

    void save() const {
        nlohmann::json j = {{"music", music}, {"musicVolume", musicVolume}, {"shuffle", shuffle}, {"repeat", repeat}, {"musicInGames", musicInGames},
                            {"sounds", sounds}, {"soundVolume", soundVolume}, {"players", players},
                            {"motion", motion}, {"bgMotion", bgMotion}, {"startPage", startPage}, {"pageOrder", pageOrder},
                            {"sortOrder", sort}, {"haze", haze}, {"boxArt", boxArt}, {"accent", accent},
                            {"glass", glass}, {"style", style}, {"layout", layout}, {"launchStyle", launchStyle}, {"clock24", clock24}, {"showFree", showFree}, {"showTemp", showTemp}, {"showBell", showBell}, {"showNowPlaying", showNowPlaying}, {"showController", showController}, {"statusBarV2", statusBarV2}, {"statusBarOrder", statusBarOrder}, {"sidebarOrder", sidebarOrder}, {"sidebarHidden", sidebarHidden}, {"titlePics", titlePics}, {"mediaIn", mediaIn}, {"mediaOut", mediaOut}, {"gamesIn", gamesIn}, {"gamesOut", gamesOut}, {"fullCards", fullCards}, {"nroHash", nroHash}, {"titles", titles}, {"askUser", askUser}, {"panelApp", panelApp},
                            {"lockScreen", lockScreen}, {"lockOffWhenDocked", lockOffWhenDocked}, {"lockMusic", lockMusic}, {"keepHomebrew", keepHomebrew}, {"hbPath", hbPath}, {"hbHost", hbHost}, {"hiddenCards", hiddenCards}, {"sheetBack", sheetBack}, {"sheetBackRow", sheetBackRow}, {"hiddenPages", hiddenPages}, {"switube", switube}, {"spotify", spotify}, {"autoPlayMusic", autoPlayMusic}, {"autoPlayPlaylist", autoPlayPlaylist}, {"nativeKeyboard", nativeKeyboard}, {"nativeAlbum", nativeAlbum}, {"mapDiscord", mapDiscord}, {"mapQuick", mapQuick}, {"mapSearch", mapSearch}, {"mapPages", mapPages}, {"recentTimes", recentTimes}, {"deckPlay", deckPlay}, {"picturesAt", picturesAt}, {"achSeenAt", achSeenAt},{"intro2", introDone}, {"wallpaper", wallpaper}, {"names", names},
                            {"sheetOrder", sheetOrder}, {"user", user}, {"lastGame", lastGame}, {"listsAt", listsAt}, {"perfLog", perfLog}, {"language", language},
                            {"orderGames", order[0]}, {"orderHomebrew", order[1]}, {"orderNintendo", order[2]},
                            {"orderMedia", order[3]}};
        j["customPages"] = nlohmann::json::array();
        for (const auto& page : customPages) j["customPages"].push_back({{"name", page.name}, {"titles", page.titles}});
        j["gridCard"] = gridCard;
        j["lite"] = lite;
        j["gameStyle"] = gameStyle;
        j["liteSaved"] = liteSaved;
        j["hide"] = hide;
        j["fits"] = nlohmann::json::object();
        for (const auto& [key, f] : fits) j["fits"][key] = {f.zoom, f.x, f.y};
        j["folders"] = nlohmann::json::array();
        for (const auto& f : folders) j["folders"].push_back({{"name", f.name}, {"page", f.page}, {"titles", f.titles}});
        j["notificationCards"] = notificationCards;
        j["lastPage"] = lastPage;
        j["lockGameBanner"] = lockGameBanner;
        j["lockGameTitle"] = lockGameTitle;
        j["gameCardDisplay"] = gameCardDisplay;
        j["gameCardIcons"] = gameCardIcons;
        j["glyphOverride"] = glyphOverride;
        j["betaUpdates"] = betaUpdates;
        j["discordAlerts"] = discordAlerts;
        j["discordFsHintSeen"] = discordFsHintSeen;
        writeLater(kPath, j.dump(2));
    }
};

} // namespace cards
