# Features

Everything Vice Patch does, one section per feature. Each feature also has a README in its folder under `src/features/` with the details of how it works.

| Feature | What it does |
|---|---|
| [Exit game](#exit-game) | an "Exit game" row at the end of the pause menu |
| [Skip start](#skip-start) | passes the dark title screen by itself |
| [Pad cursor](#pad-cursor) | hides the mouse pointer while a pad is in use |

The game's language is read from its own pause-menu text, so the Exit game row and its question follow the language set in the game.

## Exit game

The pause menu has no way to leave the game. This adds a row after Settings.

![The pause menu with the Exit game row selected](images/exit-row.png)

- Select it by going down from Settings or up from Map, with the D-pad, the stick or the arrow keys. A click works too.
- The game's own highlight leaves the row it was on, so only one row looks selected.
- Confirming opens a question in the style of the game's save and load questions. Yes closes the game window the way its close button does; No goes back to the menu.
- The prompts show Xbox letters, PlayStation shapes or keys, depending on what you used last.
- While the question is up the game gets no input, so answering does not also press a button in the menu.

![The confirmation question](images/exit-question.png)

Details: [src/features/exit-game/README.md](../src/features/exit-game/README.md).

## Skip start

The game opens on a flat dark screen and waits for a button. The patch recognises it and presses the button for you, with the pad first and Shift as a fallback. After the skip, the game shows the button prompts of the device you have (PlayStation or Xbox pad).

![The title screen that is skipped](images/title-screen.png)

Details: [src/features/skip-start/README.md](../src/features/skip-start/README.md).

## Pad cursor

The mouse pointer stays on screen while you play with a pad. It is hidden at the first pad input and comes back at the first keyboard or mouse input. It also stays hidden on the title screen whichever device is used.

The pointer is gone on the splash screen and on the map:

![The splash screen without the pointer](images/no-pointer-splash.png)

![The map without the pointer](images/no-pointer-map.png)

Details: [src/features/pad-cursor/README.md](../src/features/pad-cursor/README.md).
