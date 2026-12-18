# Updating

From the version after 0.1.0-alpha on, the DLL can update itself from inside the game. It asks first and never restarts the game.

## What you see

When the game starts, the DLL looks for a newer release before anything else of the mod runs. If there is one, a full-screen page appears over the title screen, with the mods that have an update on the left and the selected one's details and release notes on the right. Skip-start and the other fixes wait until you answer:

- **Update** downloads the new files and puts them in place. Each mod's row shows a bar while it installs, then a check or an exclamation mark, and you can move between the mods meanwhile. When it is over, **Close game** closes the game so the new version loads, and **Keep playing** goes back to the game, which is already loaded.
- **Later** closes the page and does not ask again for a day.

The page can be driven with the keyboard, a pad or the mouse, and the game does not see any input while it is up. At the bottom left, a strip of language tabs (left and right arrows, LB and RB on a pad, or a click) changes the page's language. It starts in the game's language, and the choice is remembered.

After an update that worked, the page offers once to open the repository in the browser so you can star it. Nothing is starred for you: it only opens the page.

The files are checked before anything is replaced, and if anything fails the old files stay as they were.

To turn all of this off, create an empty file named `hexabyss-update.off` in Vodka's `mods` folder. What you chose (the language, the "later" of each mod, whether the star was offered) is kept in `hexabyss-update.ini` in the same folder.

The only request made is to GitHub, so GitHub sees your IP address and a generic client name. Nothing else is sent.

## How it works

1. The latest release of the mod's repository has `update.json` (the manifest) and `update.json.sig`. The manifest holds the mod's name, the version, the release tag, optionally the release notes and, for each file, its name, the release asset it comes from, its SHA-256 and its size. The notes are one text or one text per language (up to 16, 600 characters each); the page shows the one in the player's language, else the same language in another region, else English.
2. The DLL downloads both, checks the signature against the public key built into it, and ignores the release if it is not signed, is not for this mod, or is not newer than the installed version.
3. On yes, each file is downloaded and its size and SHA-256 are compared with the manifest.
4. A loaded DLL cannot be overwritten or deleted on Windows, but it can be renamed. So `VicePatch.dll` becomes `VicePatch.dll.old`, the new file takes the name, and the `.old` is deleted the next time the game starts. If any step fails, the steps already done are undone.

### Safety

- The signature is ECDSA P-256 over the manifest's SHA-256, checked with Windows' own crypto. Taking over the GitHub account is not enough to ship an update: the private key lives on the maintainer's machine, not on GitHub.
- Only HTTPS, only `github.com/<the mod's repository>/releases/`, only file names made of letters, digits and `. _ -` with no folders.
- A version that is not higher than the installed one is ignored, so an old signed manifest cannot roll anyone back.
- If the DLL has been renamed, updates stay off, because the update would leave a second copy next to the renamed one.

### Several mods

Mods that carry this module find each other inside the game through a named block of memory (named after the process). The first one to start is the leader: it checks every registered mod and shows one page that lists all the updates. The others only register. Each update is verified with the key of the mod it belongs to.

## Releasing (maintainers)

One time: `powershell -File scripts\sign-update.ps1 -NewKey`. It saves the private key to `%USERPROFILE%\.hexabyss\update-key.json` and prints the public key for `src/features/update/config.h`. Back the private key up and keep it out of every repository. If it is lost, installed copies can never be updated again, because they only trust the old public key.

For each release:

1. Set `kVersion` in `src/features/update/config.h` and run `build.bat`.
2. `powershell -File scripts\sign-update.ps1 -Name "Vice Patch" -Version <version> -Files build\dist\VicePatch.dll -Out dist`, adding `-Notes` for the release notes: a text, or `@{ en = '...'; 'pt-BR' = '...' }` for one per language. A table of texts only works when the script is run from a PowerShell prompt (`.\scripts\sign-update.ps1 ...`), not through `powershell -File`, which turns it into a string.
3. Make `VicePatch.zip` as before.
4. Create the release with the tag `v<version>` and upload `VicePatch.zip`, `update.json`, `update.json.sig` and `VicePatch.dll.upd`.

The release must not be marked as a pre-release: GitHub's "latest" skips those, and the DLL reads `releases/latest`.

## Adding the module to another mod

Copy `src/shared/update/`, call `update::start` with the mod's name, repository, version, folder, file list and public key (from the mod's `start` hook, once the game has started), and drive the page from the mod's own loop (see `src/features/update/update_feature.cpp`). The module does not draw anything. Only the leader's page is shown, so the other mods need no screen of their own.

## Checks

`test.bat` builds and runs `tests\update_test.cpp`: versions, the JSON reader, hashes and signatures, swapping files including a DLL that is loaded, the undo on failure, the leader election and the choice of release notes by language.

To try the screens in the game without a release, build with `set CL=-DVP_UPDATE_FAKE` before `build.bat`. That build pretends two mods have an update, and installing takes five seconds, with one success and one failure. Delete `hexabyss-update.ini` to see the page again after choosing Later or after the star was offered.
