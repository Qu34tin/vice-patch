# exit-game

Adds an "Exit game" row at the end of the pause menu and, before closing, a question in the style of the game's own save and load questions (a dark panel at the bottom of the screen with a heading, a pink rule, a line of text and the yes and no prompts). Everything is in the game's language.

- Go down from the last entry (or up from the first) with the D-pad, the left stick or the arrow keys and the row is selected. Confirm, or click the row, to open the question.
- The row is drawn by a transparent window over the game. When it is selected, the game's own row is drawn as unselected: the patch gives its widgets the style keys of a neighbouring row and calls the game's refresh function (`shared/pausemenu.cpp`). Going back restores the keys. So only one row looks selected at a time.
- Yes: pad cross / Xbox A, Enter, or a click on the prompt. It posts `WM_CLOSE` to the game window, and if the process is still alive 10 seconds later it ends it.
- No: pad circle / Xbox B, Esc or Backspace, or a click on the prompt.
- The prompts show pad buttons or keys, whichever was used last. The pad's shapes are PlayStation or Xbox depending on `pad::playStation()`. With a pad in use the pointer is not shown over the question.
- The language comes from `shared/gamelang.cpp`, which reads the game's pause-menu text once per opening of the menu. If it finds nothing it uses the system language.
- The row waits for the pause menu's slide-in (`kShowDelayMs` in `exit_game.cpp`). It is shown only while the game's main pause list is on screen: in a submenu (Game, Audio and so on) it is gone, the game keeps its input, and the patch never selects it. That is read from the game's memory (`pausemenu::listVisible()`, a few reads); the game builds the list again each time the menu opens, so it is searched for on a worker thread (a few seconds at most), and the patch's loop never waits for it. The row appears when the search ends.

While the question is up the game gets no pad or keyboard input (`shared/inputblock.cpp`), so answering it does not also press back or confirm in the pause menu. A button held through the answer stays hidden until it is let go.

If the patch's loop stalls for a quarter of a second, the hidden input is given back to the game by itself (`inputblock::heartbeat()`), and a tick that takes over 100 ms is logged.

Limits: if the pause list or the input table is not found in this Vodka, the log says so; the row then may not hide the game's highlight, or the game sees the answer too.

Files: `exit_game.cpp` (the behaviour), `overlay.cpp` (the drawing), `strings.cpp` (the text; the translations are this project's, not the game's, apart from the Portuguese and English item names checked against the game).
