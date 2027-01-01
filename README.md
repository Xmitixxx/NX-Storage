<p align="center"><img src="icon.jpg" width="128" alt="NX Storage"></p>

# NX Storage

See what is filling up your Nintendo Switch: games, updates, DLC, save data, homebrew and folders.

*[Version française plus bas](#français)*

![Overview](docs/overview.png)

| Games | Homebrew |
|---|---|
| ![Games](docs/games.png) | ![Homebrew](docs/homebrew.png) |

*Screenshots were made on a PC with sample data.*

## Features

- SD card and console memory usage, split by category. Open a category to see what is in it.
- Size of every game, with its update and DLC.
- Save data and cache size per game (view only).
- Homebrew list with real names and icons, and a folder browser.
- Sort by largest, smallest or name.
- Launch homebrew apps (`.nro`) and installed games.
- Delete files, folders, homebrew or whole games, always with a confirmation.
- Light and dark themes (follows the console), in English, French, Spanish and German.

## Install

1. Download `NXStorage.nro` from the [latest release](../../releases/latest).
2. Copy it to the `switch` folder of your SD card.
3. Open the homebrew menu by holding **R** while launching a game, then start NX Storage.

You need a Switch running Atmosphère. Tested on firmware 23.5.0 with Atmosphère 1.12.2.

## Before you delete anything

- There is no recycle bin. Deleted files are gone for good.
- NX Storage refuses to delete game data folders (`Nintendo`, `emuMMC`), Hekate, most of Atmosphère, and the top-level `switch` and `config` folders.
- Save data is kept when you delete a game, but back it up first.
- **Removing only an update is not supported, on purpose.** An early version did it, and the base game lost its ticket and would no longer start.

Use at your own risk.

## Build

With [devkitPro](https://devkitpro.org/wiki/Getting_Started) and the `switch-dev`, `switch-sdl2`, `switch-sdl2_image`, `switch-freetype` and `switch-zlib` packages:

```bash
make
```

`tests/pc.cpp` runs the shared code on a PC. See the comment at the top of `tests/run.sh`.

## Credits

Built with [libnx](https://github.com/switchbrew/libnx), [SDL2](https://libsdl.org), SDL2_image, [FreeType](https://freetype.org), libjpeg-turbo, libpng, libwebp and zlib, from devkitPro. Each keeps its own licence.

The code was written with Claude (Anthropic).

Not affiliated with Nintendo. Licensed under [MIT](LICENSE).

---

## Français

NX Storage montre ce qui prend de la place sur ta Switch : jeux, mises à jour, DLC, sauvegardes, homebrews et dossiers.

**Installation :** télécharge `NXStorage.nro` depuis la [dernière version](../../releases/latest), copie-le dans le dossier `switch` de ta carte SD, puis lance-le depuis le menu homebrew (maintiens **R** en ouvrant un jeu).

**Avant de supprimer :** il n'y a pas de corbeille, tout effacement est définitif. Les sauvegardes sont gardées quand tu supprimes un jeu, mais fais-en une copie avant. Supprimer seulement une mise à jour n'est pas possible, et c'est voulu : dans une ancienne version, le jeu de base perdait son ticket et ne démarrait plus.

**Lancer :** choisis un jeu, un homebrew ou un fichier `.nro`, appuie sur **A**, puis sur « Lancer ».

La langue se change dans **Réglages**.
