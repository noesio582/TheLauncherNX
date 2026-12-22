# TheLauncherNX

A standalone open-source Nintendo Switch HOME launcher (GPL-3.0), based on [CardsNX](https://github.com/ad3333m/CardsNX) / HomeNX / SwitchU, with its own program IDs, SD paths, installer, and direct Spotify integration via [NXtify](https://github.com/noesio582/NXtify).

> **Note:** TheLauncherNX uses its own separate folders (`sdmc:/switch/TheLauncherNX`, `sdmc:/config/TheLauncherNX`, `sdmc:/switch/TheLauncherNX-Installer`), menu program ID (`0x010000000000FFFE`), and music sysmodule ID (`0x4200000000544C4E`, service `tlnmusic`) so its files and settings never conflict with CardsNX.

## What's new in TheLauncherNX

- **Direct Spotify integration (via NXtify)**: Replaced the old Spotify Web API phone remote with direct Switch background Spotify playback powered by [NXtify](https://github.com/noesio582/NXtify) (`switify` IPC). Includes built-in Spotify Connect pairing and one-click sysmodule installation, shown directly as **Spotify**.
- **Conditional music browsing**: In `Settings > Sound`, the browse/setup options for **Spotify** or **YouTube Music** only appear when that music service is currently selected.
- **Spotify Media app**: Added NXtify to the **Media** page under the name **Spotify**.
- **Instant Last Played sorting**: Launching or resuming any game/app immediately records its timestamp and moves it to the first (leftmost) position in **Last Played**, preventing stale `pdm` data from pushing it back.
- **New items position setting**: Added `Settings > Home > New items in Last Played` to choose whether newly installed or never-played games, homebrew, and apps appear **First (left)** or **Last (right)**.
- **Collection picker for new software**: When new games or homebrew are detected, a prompt lets you assign each item to **Games**, **Homebrew**, **Media**, or any custom collection (or keep default / skip all).
- **Separate launcher & installer**: Ships with `TheLauncherNX-Installer.nro` so you can install, update, and toggle TheLauncherNX independently from CardsNX.

## Downloads

Download the compiled files from the [latest release](https://github.com/noesio582/TheLauncherNX/releases/tag/latest):

| File | Description |
|---|---|
| `TheLauncherNX-full.zip` | Full SD package (menu, daemon, music sysmodule, installer, and standalone app). |
| `TheLauncherNX-frontend.zip` | Lightweight update archive used by `TheLauncherNX-Installer`. |
| `TheLauncherNX-Installer.nro` | Installs, updates, and toggles TheLauncherNX on/off. |
| `TheLauncherNX.nro` | Standalone app version (can be launched from hbmenu / Sphaira). |

## Installing

1. Extract `TheLauncherNX-full.zip` to the root of your Switch SD card.
   - If you previously had another `0100000000001000` HOME replacement (such as CardsNX), back up `sdmc:/atmosphere/contents/0100000000001000/exefs.nsp` first (for example as `exefs.nsp.other-launcher`).
2. Reboot your Switch.
3. Open **TheLauncherNX-Installer** from the homebrew menu to enable, disable, or update TheLauncherNX.

## SD Card Layout

```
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

## License & Credits

Licensed under **GPL-3.0** (see [LICENSE](LICENSE)).

- Based on [CardsNX](https://github.com/ad3333m/CardsNX) / HomeNX by Adam and SwitchU by PoloNX.
- Spotify streaming backend powered by [NXtify](https://github.com/noesio582/NXtify).

## Contact / Discord

- Discord server: https://discord.gg/pTJfeQZS
- Discord username: `@noesio._`
