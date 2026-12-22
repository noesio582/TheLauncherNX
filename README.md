<p align="center">
  <img src="docs/screenshots/material3-home.jpg" alt="TheLauncherNX — Material 3 HOME" width="880" />
</p>

<h1 align="center">TheLauncherNX</h1>

<p align="center">
  A modern, customizable open-source <strong>Nintendo Switch HOME replacement</strong> (GPL-3.0) with dynamic themes, rich game detail pages, native <strong>Spotify</strong> &amp; <strong>YouTube Music</strong> background playback, automatic Bluetooth controller glyphs, Discord integration, and an independent installer.
</p>

<p align="center">
  <a href="https://github.com/noesio582/TheLauncherNX/releases/latest"><strong>Download Latest Release</strong></a>
  &nbsp;·&nbsp;
  <a href="#themes">Themes</a>
  &nbsp;·&nbsp;
  <a href="#features">Features</a>
  &nbsp;·&nbsp;
  <a href="#installation">Installation</a>
  &nbsp;·&nbsp;
  <a href="https://discord.gg/pTJfeQZS">Discord</a>
</p>

---

> **Standalone &amp; Safe:** TheLauncherNX uses its own separate folders (`sdmc:/switch/TheLauncherNX`, `sdmc:/config/TheLauncherNX`, `sdmc:/switch/TheLauncherNX-Installer`), menu program ID (`0x010000000000FFFE`), and music sysmodule ID (`0x4200000000544C4E`, service `tlnmusic`) so it never interferes with other launchers such as CardsNX.

## Themes

Switch effortlessly between multiple full UI styles right from **Settings → Look → Style**, with live previews powered by your own game library:

| Material 3 (Default) | Big Picture (Steam Deck) |
| :---: | :---: |
| <img src="docs/screenshots/material3-home.jpg" alt="Material 3 theme" width="430" /> | <img src="docs/screenshots/bigpicture-home.jpg" alt="Big Picture theme" width="430" /> |
| **Xbox 360 Metro** | **Xbox 360 Blades** |
| <img src="docs/screenshots/metro-home.jpg" alt="Xbox 360 Metro theme" width="430" /> | <img src="docs/screenshots/blades-games.jpg" alt="Xbox 360 Blades theme" width="430" /> |

<details>
<summary><strong>More screenshots (Game pages, Multimedia, Social, Nintendo apps &amp; Music player)</strong></summary>
<br />

| Game Details — Zelda: Breath of the Wild | Game Details — Red Dead Redemption |
| :---: | :---: |
| <img src="docs/screenshots/gamepage-zelda.jpg" alt="Game page Zelda" width="430" /> | <img src="docs/screenshots/gamepage-rdr.jpg" alt="Game page RDR" width="430" /> |
| **Big Picture — Media Tab** | **Material 3 — Minimalist Nintendo Apps** |
| <img src="docs/screenshots/bigpicture-media.jpg" alt="Big Picture media" width="430" /> | <img src="docs/screenshots/material3-nintendo.jpg" alt="Material 3 Nintendo apps" width="430" /> |
| **Xbox 360 Metro — Social Hub** | **Built-in Spotify Vinyl Player** |
| <img src="docs/screenshots/metro-social.jpg" alt="Metro Social hub" width="430" /> | <img src="docs/screenshots/spotify-player.jpg" alt="Spotify vinyl player" width="430" /> |

</details>

Also included: **Basic**, **Soft**, **Snow**, and game-inspired visual styles (**Mario Kart**, **Splatoon**, **Persona 5**, and **Zelda**).

## Features

- **Rich Game Detail Pages**: Full hero banner, transparent game logo, dynamic accent-matched Play button, play time &amp; last played stats, localized game description (Steam Storefront / Wikipedia fallback), and your in-game **Album** screenshots.
- **Direct Spotify &amp; YouTube Music Integration**: Stream music straight in the background and while playing games via [NXtify](https://github.com/noesio582/NXtify) (`switify` IPC) with OAuth 2.0 QR pairing (`spotify.com/pair`), built-in vinyl player, queue, and redesigned **Explore / Search** browser.
- **Xbox 360 Classic Dashboards**: Faithful **Metro (2012)** and **Blades (2005)** dashboards with smooth pivot/blade transitions, live sound effects, gamerscore integration, and minimalist Nintendo app glyphs.
- **Big Picture Mode**: SteamOS 3.x–inspired asymmetric hero shelf, top search bar &amp; category tabs, shelf sorting controls, left drawer accessed via `HOME`, and solid slate footer.
- **Automatic Bluetooth Controller Glyphs**: Detects **Switch**, **Xbox**, **PlayStation** (`○ ✕ △ □` / `L1 R1 L2 R2 OPT SHR`), and **Wii Remote** controllers in real time with dynamic button icons across themes and menus (plus manual override &amp; remappable shortcuts).
- **Smart Library &amp; Media Management**: Instant **Last Played** sorting, customizable sidebar &amp; status bar tile order, custom collections, SteamGridDB cover/hero/logo artwork picker &amp; cropping, automatic streaming/media app detection, and built-in **Homebrew** `.nro` updater.
- **Discord &amp; Overlays**: Built-in Discord panel, unread DM badges, Quick Settings, Lock Screen (with optional dock bypass), native/custom keyboard toggle, and Spanish/multi-language UI.
- **Built-in OTA Updater &amp; Independent Installer**: Update TheLauncherNX right from the console (`Settings → TheLauncherNX updates`) or toggle it on/off with `TheLauncherNX-Installer.nro`.

## Downloads

Download the latest compiled files from the [Releases page](https://github.com/noesio582/TheLauncherNX/releases):

| File | Description |
|---|---|
| `TheLauncherNX-SD-Pack.zip` | Ready-to-extract SD card bundle (menu, daemon, music sysmodule, installer, and standalone app). |
| `TheLauncherNX-full.zip` | Full SD package archive (same layout as SD-Pack). |
| `TheLauncherNX-frontend.zip` | Lightweight update archive used by `TheLauncherNX-Installer` and the in-console updater. |
| `TheLauncherNX-Installer.nro` | Installs, updates, and toggles TheLauncherNX on/off. |
| `TheLauncherNX.nro` | Standalone homebrew app version (launchable from hbmenu / Sphaira). |

## Installation

1. Extract `TheLauncherNX-SD-Pack.zip` to the root of your Switch SD card.
   - If you previously used another `0100000000001000` HOME replacement (such as CardsNX), back up `sdmc:/atmosphere/contents/0100000000001000/exefs.nsp` first.
2. Reboot your Switch.
3. Open **TheLauncherNX** installer from the homebrew menu to enable, disable, or update TheLauncherNX at any time.

## SD Card Layout

```text
sdmc:/
├── atmosphere/contents/
│   ├── 0100000000001000/   TheLauncherNX daemon (qlaunch override)
│   └── 4200000000544C4E/   TheLauncherNX music sysmodule (tlnmusic)
├── config/
│   └── TheLauncherNX/      Settings, lists, logs, and caches
└── switch/
    ├── TheLauncherNX/
    │   ├── TheLauncherNX.nro
    │   ├── bin/menu/       main & main.npdm (program ID 0x010000000000FFFE)
    │   ├── bin/daemon/     exefs.nsp backup for toggling
    │   └── cards/          Assets & GameTDB index
    └── TheLauncherNX-Installer/
        └── TheLauncherNX-Installer.nro
```

## License &amp; Credits

Licensed under **GPL-3.0** (see [LICENSE](LICENSE)).

- Based on [CardsNX](https://github.com/ad3333m/CardsNX) / HomeNX by Adam and SwitchU by PoloNX.
- Spotify streaming backend powered by [NXtify](https://github.com/noesio582/NXtify).
- Xbox 360 dashboard page-transition audio from [slaunch](https://github.com/etonedemid/slaunch).

## Contact / Discord

- Discord server: https://discord.gg/pTJfeQZS
- Discord username: `@noesio._`
