# Developing

## Layout

```
src
├── main.cpp          the DLL's entry and the loop; it knows no feature
├── features.cpp      the list of features, one line each
├── features.h
├── shared            code that more than one feature uses
│   ├── feature.h
│   ├── game.cpp
│   ├── gamelang.cpp
│   ├── gamestart.cpp
│   ├── hook.cpp
│   ├── input.cpp
│   ├── inputblock.cpp
│   ├── lastinput.cpp
│   ├── layered.h
│   ├── log.cpp
│   ├── pad.cpp
│   ├── pausemenu.cpp
│   ├── question.cpp
│   ├── settings.cpp
│   ├── ui.cpp
│   ├── window.cpp
│   └── update        the updater: checking, downloading, replacing files (no drawing)
└── features          one folder per fix, each with its own README.md
    ├── exit-game
    ├── pad-cursor
    ├── skip-start
    └── update
tests                 update_test.cpp, run by test.bat
scripts               sign-update.ps1, which signs a release
```

`main.cpp` starts a thread that calls every feature's `init` once and then its `tick` in a loop. A `Feature` is a name, an `init`, a `tick` and, optionally, a `start`, a `busy` and a `first` flag (see `src/shared/feature.h`). The game's startup has two blocks: the features marked `first` begin when the game has started (`gamestart.cpp`) and the rest only when none of them is `busy` any more. Today the first block is the updater and the pad cursor (the pointer has to stay hidden over the updater's page). The game's input is found and hidden from the game as soon as the game has started, so the first block's pages can keep the game from reacting to them.

To add a fix, make `src/features/<name>/`, write a `Feature` and add it to `src/features.cpp`. `build.bat` compiles every folder by itself, so file names can repeat between features. The one exception to "each folder alone" is `src/shared/update/`, which `build.bat` lists on its own line.

## Shared code

| File | What it gives |
|---|---|
| `game.cpp` | the game's state read from memory, with addresses taken from Vodka |
| `window.cpp` | finding the game window and whether it is in front |
| `input.cpp` | the last input device (keyboard or mouse against pad) and the pointer |
| `pad.cpp` | pad buttons from SDL3 and XInput, and whether the pad is a PlayStation one |
| `inputblock.cpp` | hiding input from the game, and adding pad buttons to what it reads |
| `pausemenu.cpp` | finding the pause menu's list and drawing a row as unselected with the game's own code |
| `gamelang.cpp` | the language set in the game, read from its pause-menu text |
| `lastinput.cpp` | Vodka's byte that says which kind of device was used last, for the button prompts |
| `gamestart.cpp` | when the game has started (its title screen shows for the first time), which begins the startup blocks, and whether the title screen is up |
| `settings.cpp` | what the player chose, in `hexabyss-update.ini` in the mods folder: the language and the star offer |
| `ui.cpp` | the game's heading font, the bottom bar's prompts and the keys and buttons that answer them |
| `question.cpp` | the question panel in the game's style, with its answers, used by Exit game and the updater |
| `layered.h` | placing a transparent window over the game's 1080p layout, and drawing into it |
| `update/` | finding a newer release, verifying and replacing files, and how mods in one process share the check (see [UPDATING.md](UPDATING.md)) |
| `hook.cpp`, `log.cpp` | hooks and the log |

## Build and try

`build.bat` makes `build\dist\VicePatch.dll`. Close Vodka, copy the DLL to its `mods` folder, start the game. The log is `VicePatch.log` next to the DLL, and the one from the run before is `VicePatch.previous.log`.

`test.bat` builds and runs the updater's checks, which do not need the game.

## Things that bite

- `windows.h` defines `near` and `small`; do not use them as names.
- Define `NOMINMAX` and use `std::min` and `std::max` with GDI+.
- `__try` only works in small functions without C++ objects that need unwinding.
- The game's memory layout comes from one build. If a table is not found, the feature logs it and does nothing.
