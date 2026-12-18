// An "Exit game" row under the pause menu's last entry, and a question like the game's own before it closes
// (see README.md in this folder).
#include "exit_game.h"
#include <algorithm>
#include "overlay.h"
#include "selection.h"
#include "shared/gamelang.h"
#include "shared/inputblock.h"
#include "shared/log.h"
#include "shared/pad.h"
#include "shared/pausemenu.h"
#include "shared/question.h"
#include "strings.h"

namespace vp::exit_game {
namespace {
// The game's pause menu slides in; our list waits for it to settle. Tune this to the game's animation.
constexpr ULONGLONG kShowDelayMs = 200;
constexpr ULONGLONG kHoldMs = 400;   // how long the last seen selection stands while the game's bar moves between rows
constexpr ULONGLONG kForceMs = 10000;   // the game is ended if it has not closed this long after "yes"

ULONGLONG g_openedAt, g_closeAt, g_selSeen;
int g_sel = -1;   // the game's selected row, when last seen
bool g_dialog;
bool g_asked;   // the language was read for this opening of the menu
bool g_explained;   // the log said why the list was not on screen, for this opening of the menu
bool g_shownLogged;   // how long the row took to appear was logged for this opening of the menu
bool g_dimmed;   // the game's selected row is drawn plain, because ours is the lit one
int g_focus = -1;   // the game's row the selection came from when our row took it (first or last); -1 when our row is not selected
struct Keys { bool south, east, enter, back, click; int dir; } g_prev;

Keys readKeys() {
    auto key = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    int dir = pad::direction();
    if (key(VK_UP) || key('W')) dir = -1;
    else if (!dir && (key(VK_DOWN) || key('S'))) dir = 1;
    return {pad::down(pad::Button::South), pad::down(pad::Button::East), key(VK_RETURN), key(VK_ESCAPE) || key(VK_BACK),
            key(VK_LBUTTON), dir};
}

bool init() {
    if (overlay::init() && question::init()) return true;
    log("exit-game: the overlay windows could not be created");
    return false;
}

void reset() {
    overlay::listHide();
    question::close();
    inputblock::release();
    g_openedAt = 0;
    g_dialog = false;
    g_focus = -1;
    g_dimmed = false;   // the game's widgets are gone or about to be, so nothing is given back
    g_sel = -1;
    g_selSeen = 0;
    g_asked = false;
    g_explained = false;
    g_shownLogged = false;
}

// The game's row gets its selected look back, before anything moves the game's selection.
void undim() {
    if (!g_dimmed) return;
    pausemenu::restore();
    g_dimmed = false;
}

// The game left its main pause list (a submenu is up): nothing of ours stays on screen or holds the game's input.
void away() {
    undim();
    overlay::listHide();
    inputblock::release();
    g_focus = -1;
    g_sel = -1;
    g_selSeen = 0;
}

// Our row stops being the selected one. `toGame` lets the key that did it reach the game, which then moves its own
// selection (it is still on the row we took it from); otherwise the game already is where the key leads.
void leave(bool toGame) {
    g_focus = -1;
    // Going on to another row, the game moves its own selection: it keeps the row we came from plain and lights the next one,
    // so nothing is given back. Going back to the row we came from, the game's selection is already there and is lit again.
    if (toGame) g_dimmed = false; else undim();
    if (toGame) inputblock::release();
    else inputblock::set(false);   // the held key stays hidden from the game until it is let go
}

void tick(const Context& c) {
    if (g_closeAt && c.now > g_closeAt) {
        log("exit-game: the game did not close, ending the process");
        ExitProcess(0);
    }
    Keys k = readKeys();
    Keys was = g_prev;
    g_prev = k;
    if (!(c.pauseMenuOpen && c.focused)) {
        if (g_openedAt) reset();
        return;
    }
    inputblock::install();
    if (!g_openedAt) {
        g_openedAt = c.now;
    }
    // Whether the game's main pause list is up is read from its memory, a few reads. In a submenu (Game, Audio...) it is not,
    // and then nothing of ours is drawn or selected, and the game keeps its input. The question stays up once opened.
    if (!pausemenu::listVisible() && !g_dialog) {
        away();
        // The game builds the list again each time the menu opens. If the one we knew is gone, look for the new one (on a worker
        // thread: the loop never waits for it). A list that only is hidden, as in a submenu, is not looked for again.
        if (!g_explained && c.now - g_openedAt > 300 && !pausemenu::alive()) {
            g_explained = true;
            pausemenu::explain();
            pausemenu::search();
        }
        return;
    }
    static ULONGLONG nextReport;
    if (g_dialog && c.now >= nextReport) { nextReport = c.now + 1000; inputblock::report(); }
    ULONGLONG shown = c.now - g_openedAt;
    if (shown < kShowDelayMs) return;
    if (!g_asked) { g_asked = true; gamelang::start(); }   // the language is read from the game once per opening of the menu

    const strings::Text& text = strings::get(gamelang::detected() ? gamelang::detected() : c.locale.c_str());
    bool pressed = k.dir != was.dir;   // a new direction (an edge)

    if (g_focus < 0 && !g_dialog) {
        // The game wraps from its last entry to its first and back. At either end it is kept from seeing the key that
        // would wrap, and the selection goes to our row instead.
        int sel = g_dimmed ? g_sel : selection::selectedRow(c.window);   // the game's bar is off while ours is lit
        if (sel >= 0) { g_sel = sel; g_selSeen = c.now; }
        const int last = selection::kRows - 1;
        if (c.now - g_selSeen >= kHoldMs) {   // no selected row on screen: a submenu, so the game's screen is left alone
            overlay::listHide();
            inputblock::maskMove(false, false);
            return;
        }
        inputblock::maskMove(sel == 0, sel == last);
        if ((sel == last && pressed && k.dir == 1) || (sel == 0 && pressed && k.dir == -1)) {
            g_focus = sel;
            inputblock::set(true);
            inputblock::maskMove(false, false);
        }
    } else if (g_focus >= 0 && !g_dialog) {
        bool fromTop = g_focus == 0;
        if (pressed && k.dir == -1) leave(fromTop);        // up goes to the last entry: the game wraps from the first
        else if (pressed && k.dir == 1) leave(!fromTop);   // down goes to the first entry: the game wraps from the last
        else if ((k.east && !was.east) || (k.back && !was.back)) { undim(); leave(true); }   // back closes the game's pause menu as usual
    }
    // The mouse is polled, because the list takes no clicks of its own: our row lights up under the pointer.
    POINT cursor;
    bool hover = c.device == Device::KeyboardMouse && GetCursorPos(&cursor) && overlay::rowContains(c.window, cursor);
    bool rowPressed = hover && k.click && !was.click;
    if (!g_dialog) {
        if (rowPressed || (g_focus >= 0 && ((k.south && !was.south) || (k.enter && !was.enter)))) {
            g_dialog = true;
            question::open({text.title, text.body, text.yes, text.no});
            log("exit-game: pad check (PlayStation: %s):%s", pad::playStation() ? "yes" : "no", pad::describe().c_str());
        }
    } else if (!g_closeAt) {
        // The game sees none of this input meanwhile (shared/inputblock.cpp), so back does not close its pause menu.
        question::Answer answer = question::poll(c.window, c.device);
        if (answer == question::Answer::Yes) {
            log("exit-game: confirmed, closing the game window");
            PostMessageW(c.window, WM_CLOSE, 0, 0);
            g_closeAt = c.now + kForceMs;
        } else if (answer == question::Answer::No) {
            g_dialog = false;
            question::close();
            if (g_focus >= 0) inputblock::set(true);   // our row is still the selected one
        }
    }
    bool lit = g_focus >= 0 || g_dialog || hover;
    if (lit && !g_dimmed) {
        int row = g_focus >= 0 ? g_focus : g_sel;
        if (row >= 0 && pausemenu::deselect(row)) g_dimmed = true;
    } else if (!lit) {
        undim();
    }
    overlay::listShow(c.window, text, lit);
    if (!g_shownLogged) { g_shownLogged = true; log("exit-game: the row is up %llu ms after the menu opened", shown); }
}
}  // namespace

const Feature feature = {"exit-game", init, tick};
}  // namespace vp::exit_game
