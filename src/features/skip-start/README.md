# skip-start

The game opens on a flat dark screen with two prompts at the bottom (the account picker and "Player") and does nothing until the player presses a button. This feature recognises that screen and presses the button for the player.

It belongs to the second block of the startup, so it begins only after the updater's page is gone (see the update feature). The recognising is done by `shared/gamestart.cpp`, which the updater also uses. It reads nine pixels of the game window: when they all match the screen's flat colour for a second, it presses the button again every second and a half until the screen is gone (twelve times at most). A pad comes first: its A is added to what the game reads from the pad (`inputblock::press`). With no pad, Shift is sent with `SendInput`; with a pad, Shift is added from the fifth try on. The mouse pointer stays hidden while the screen is up, whichever input is used. Nothing happens while the game window is not in front or the pause menu is open.

An injected pad press does not reach Vodka's own activity detection, so the game would keep showing keyboard prompts afterwards. The feature writes the matching value into the byte where Vodka keeps the last input kind (`shared/lastinput.cpp`, found at run time by its code pattern), as a PlayStation or Xbox pad. If the byte is not found the log says so.
