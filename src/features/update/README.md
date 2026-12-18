# update

Offers a newer release on a full-screen page, installs it and shows how it went. The checking, the downloading and the replacing of files are in `src/shared/update/`; how it all works is in [docs/UPDATING.md](../../../docs/UPDATING.md).

## When it appears

The game's startup has two blocks (`Feature::first`, run by `main.cpp`). The first begins when the game has started (`shared/gamestart.cpp`: the title screen shows for the first time) and holds the updater (and the pad cursor, which only hides the pointer): it checks for a release and, if there is one, shows the page over the title screen. The second block, which is every other feature (skip-start, Exit game), begins only when the first is done: no update, the player chose Later or Keep playing, or the update finished. If the player closes the game, nothing else runs.

The order matters because the game loads twice. The first load is the one the page appears over. The second one, after the title screen is passed, covers any window of ours that is still up, whatever it is. So nothing may pass the title screen while the page is open, and the page is gone before skip-start presses its button.

The second block does not wait longer than 15 seconds for a check that has not answered (no network, a slow GitHub): the page is skipped for that session and the game goes on.

## The page

A sunset with palm silhouettes, drawn in code from two masks (`tools/palms`, turned into `palms_data.cpp` by `tools/make_palms_data.py`), laid out like the game's save screen: the title at the top left, the mods on the left, the selected mod's details and release notes on the right, the prompts at the bottom right. It is a transparent window over the game's whole window that never takes focus, and it keeps the game's input hidden while it is up.

The sky takes a few hundred milliseconds to draw, so it is drawn once per window size and copied afterwards. If any window ends up above the page, it puts itself back on top and logs it.

Steps:

1. **Ask:** one row per mod with the installed and the new version. Confirm updates; back means later (not again for a day).
2. **Updating:** while a mod installs, its row shows the share that has arrived and a bar along its bottom; a mod waiting for its turn has a hollow ring; a mod that is done has a teal check and one that failed an orange exclamation mark. The details on the right say the same in words. The selection can move between mods at any time. Back hides the page and the update goes on.
3. **Result:** "restart the game to finish", or that nothing was changed. Close game ends the game (and forces it after 10 seconds), keep playing hides the page. After an update that worked, a third prompt offers to open the repository in the browser to star it. It is offered once per mod: `star=1` in the mod's section of `hexabyss-update.ini` stops it coming back.

## Language

The page starts in the game's language (`LARP_GAME_LANGUAGE`, else the Windows one, else what the pause menu shows) and the player can change it with a strip of tabs at the bottom left, in the style of the game's tab bars: left and right arrows, LB and RB (L1 and R1 on PlayStation), or a click on a tab or on the caps at the ends. It has the 13 languages Vodka offers. The choice is saved as `language=` in `hexabyss-update.ini` and is meant for the mods' own screens; the Exit game row keeps following the game's language.

The page's texts are in `strings.cpp` (the translations are this project's). The release notes come from the manifest, one text per language when the maintainer gives them.

`config.h` holds the name, the repository, the version and the public key. If the DLL is not called `VicePatch.dll`, updates stay off.
