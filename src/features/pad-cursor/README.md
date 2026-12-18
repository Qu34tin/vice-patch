# pad-cursor

The mouse pointer stays on screen while a pad is in use. This hides it at the first pad input and shows it again at the first keyboard or mouse input, the way the game already switches its button prompts between pad and keyboard.

- Pad input is any button, trigger or stick movement on a pad Vodka has open (SDL3) or on XInput (`shared/pad.cpp`).
- Keyboard and mouse input is what `GetLastInputInfo` reports, so the game recentring the pointer does not count (`shared/input.cpp`).
- Other features can force the pointer hidden with `input::hidePointer` (skip-start does, on the title screen).
- The pointer is set to none by a hook on the game window's thread, after each `WM_SETCURSOR` (`pad_cursor.cpp`).
