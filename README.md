# Vice Patch

Fixes and small additions for GTA VI on [Vodka](https://github.com/skuza-oss/vodka), in one DLL. Think of it as an unofficial patch: each fix lives in its own folder and can be read on its own.

![Vice Patch: fixes for GTA VI on Vodka, in one file](art/vice-patch-banner.png)

## Install

1. Download [VicePatch.zip](https://github.com/HexAbyss/vice-patch/releases/latest/download/VicePatch.zip).
2. Extract it into Vodka's `mods` folder (Vodka launcher: **Mods > Open folder**). The zip holds `VicePatch.dll` and the licence at the top, so extract straight into `mods`.
3. Start the game.

No installer, no command prompt, no extra folder. To remove it, delete `VicePatch.dll`.

Later versions can update themselves: the DLL checks for a new release when the game starts and, once the game has loaded, shows a full-screen page that asks before installing anything. To turn that off, put an empty file called `hexabyss-update.off` in the `mods` folder. [docs/UPDATING.md](docs/UPDATING.md) has the details.

## What it does

- **Exit game:** an "Exit game" row at the end of the pause menu, in the game's language, with a confirmation question.
- **Skip start:** passes the dark title screen by itself.
- **Pad cursor:** hides the mouse pointer while a pad is in use.
- **Updates:** a full-screen page tells you in the game when a new version is out and installs it if you say yes. It has its own language switch.

[docs/FEATURES.md](docs/FEATURES.md) describes each one, with screenshots.

## Logs

The DLL writes `VicePatch.log` next to itself, and keeps the one from the run before as `VicePatch.previous.log`. They say which build and language it found and what state the pause menu was in. Attach them to a bug report.

## Notes

- Tested on Vodka only, on the game build Vodka targets. On another build the DLL finds nothing it recognises and does nothing.
- The game's language is read from its own pause-menu text. Portuguese (Brazil) and English are checked against the game; the other translations of the row are this project's and may not match the game's wording. Without a match the system language is used.
- The memory addresses it reads come from [Vodka](https://github.com/skuza-oss/vodka) (GPL-3.0).

## Build

Visual Studio or the Build Tools with "Desktop development with C++", then `build.bat`. The DLL is `build\dist\VicePatch.dll`. The code is explained in [docs/DEVELOPING.md](docs/DEVELOPING.md).

## Contributing

Found something wrong in the game on Vodka? Open an issue. Know how to fix it? Send a pull request. Both are welcome, and [CONTRIBUTING.md](CONTRIBUTING.md) explains how. Also see [SUPPORT.md](SUPPORT.md) and [SECURITY.md](SECURITY.md). Everyone taking part follows the [Code of Conduct](CODE_OF_CONDUCT.md).

## Licence

MIT, see [LICENSE](LICENSE).
