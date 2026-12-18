// Shows the updater's full-screen page when the game has started and an update is waiting, and keeps the game's input
// from reaching the game while it is up (see README.md in this folder).
#define NOMINMAX
#include "update_feature.h"
#include <algorithm>
#include <cwchar>
#include <string>
#include <shellapi.h>
#include "config.h"
#include "screen.h"
#include "shared/gamelang.h"
#include "shared/inputblock.h"
#include "shared/log.h"
#include "shared/settings.h"
#include "shared/ui.h"
#include "shared/update/update.h"
#include "strings.h"

namespace vp::update_feature {
namespace {
constexpr ULONGLONG kAskGuardMs = 1500, kResultGuardMs = 600;   // a page is not answered by keys pressed as it appears
constexpr ULONGLONG kGiveUpMs = 15000;       // the second block of the startup does not wait longer than this for a check that has not answered
constexpr ULONGLONG kForceMs = 10000;       // the game is ended if it has not closed this long after "close game"

enum class Step { Idle, Asking, Installing, Result, Done };
Step g_step;
int g_sel;
bool g_holding;          // the game's input is hidden for the page
ULONGLONG g_answerAt;    // answers count from this moment on
ULONGLONG g_closeAt;
update::Mod g_mod;
ui::Keys g_was;
ULONGLONG g_startedAt;
bool g_gaveUp;          // the check took too long: no page this session
bool g_starOffered;     // the star prompt is on this page, or was
int g_chosen = -1;       // the language the player picked (an index into strings::lang), -1 to follow the game's

std::string narrow(const wchar_t* w) {   // locale names are ASCII
    std::string s;
    for (; *w; w++) s += (char)*w;
    return s;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

void setHold(bool on) {
    if (on == g_holding) return;
    g_holding = on;
    if (on) inputblock::install(true);
    inputblock::hold(on);
}

void enter(Step next, ULONGLONG now) {
    g_step = next;
    g_answerAt = now + (next == Step::Asking ? kAskGuardMs : next == Step::Result ? kResultGuardMs : 0);
}

screen::View build(const strings::Text& t, int lang, const std::vector<update::Offer>& offers, const std::vector<update::Outcome>& done) {
    screen::View v;
    v.prefix = L"Mods /";
    v.title = t.title;
    for (int i = 0; i < strings::count(); i++) v.languages.push_back(strings::lang(i).name);
    v.languageSelected = lang;
    for (size_t i = 0; i < offers.size(); i++) {
        const update::Offer& o = offers[i];
        screen::Tone tone = screen::Tone::Plain;
        if (g_step == Step::Installing || g_step == Step::Result) {
            bool working = i == done.size() && g_step == Step::Installing;
            if (i < done.size()) tone = done[i].ok ? screen::Tone::Done : screen::Tone::Failed;
            else tone = working ? screen::Tone::Working : screen::Tone::Waiting;
        }
        v.rows.push_back({widen(o.name), L"", tone, tone == screen::Tone::Working ? update::progress() : 0.0});
    }
    v.selected = g_sel;
    if (g_sel < (int)offers.size()) {
        const update::Offer& o = offers[g_sel];
        v.detailTitle = widen(o.name);
        v.facts = {{t.installed, widen(o.from)}, {t.newVersion, widen(o.to)}};
        v.detailNotes = widen(update::pickNote(o.notes, narrow(strings::lang(lang).code)));
    }
    if (g_step == Step::Asking) { v.yes = t.update; v.no = t.later; }
    if (g_step == Step::Result) {
        bool any = false;
        for (const update::Outcome& o : done) any = any || o.ok;
        v.message = any ? t.doneBody : t.failBody;
        if (any) v.yes = t.closeGame;
        v.no = t.keepPlaying;
        if (any && g_starOffered) v.extra = t.star;
    }
    return v;
}

bool init() {
    wchar_t path[MAX_PATH];
    HMODULE self;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&init), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    const wchar_t* leaf = wcsrchr(path, L'\\');
    leaf = leaf ? leaf + 1 : path;
    // An update replaces the file by its own name; a renamed DLL would be left running next to a second copy.
    if (_wcsicmp(leaf, kDllName)) { log("update: the DLL is called %ls, not %ls, so updates are off", leaf, kDllName); return false; }
    static const wchar_t* const files[] = {kDllName, nullptr};
    g_mod = update::Mod{kName, kRepo, kVersion, logDirectory(), files, {}};
    memcpy(g_mod.key, kKey, sizeof g_mod.key);
    std::string saved = settings::language();
    if (!saved.empty()) g_chosen = strings::indexOf(widen(saved).c_str());
    return screen::init();
}

// The check begins with the game, not before: the page comes when gamestart says the game is ready.
void start() {
    g_startedAt = GetTickCount64();
    update::start(g_mod);
}

// The rest of the startup waits while the check runs and while the page is up (see Feature::first).
bool busy() {
    if (!update::isLeader() || g_gaveUp) return false;
    if (g_step == Step::Idle) {
        if (update::checked()) return update::state() == update::State::Ready;   // an offer is about to be shown
        if (GetTickCount64() - g_startedAt > kGiveUpMs) { g_gaveUp = true; log("update: the check is taking too long, the game goes on without it"); return false; }
        return true;
    }
    return g_step != Step::Done;
}

void tick(const Context& c) {
    if (g_closeAt && c.now > g_closeAt) {
        log("update: the game did not close, ending the process");
        ExitProcess(0);
    }
    if (!update::isLeader()) return;
    ui::Keys k = ui::readKeys(), was = g_was;
    g_was = k;

    if (g_step == Step::Idle && !g_gaveUp && update::state() == update::State::Ready) { g_sel = 0; enter(Step::Asking, c.now); }
    if (g_step == Step::Idle || g_step == Step::Done) {
        if (screen::visible()) screen::hide();
        setHold(false);
        return;
    }
    // Away from the game, nothing of ours stays over other windows; the page comes back with the game.
    if (!c.window || !c.focused) {
        static bool logged;
        if (!logged) { logged = true; log("update: the page is hidden, %s", c.window ? "the game is not in front" : "the game has no window"); }
        screen::hide();
        setHold(false);
        return;
    }
    setHold(true);

    auto offers = update::offers();
    auto done = update::outcomes();
    int lang = g_chosen >= 0 ? g_chosen : strings::indexOf(gamelang::detected() ? gamelang::detected() : c.locale.c_str());
    const strings::Text& t = strings::get(strings::lang(lang).code);
    if (g_sel >= (int)offers.size()) g_sel = offers.empty() ? 0 : (int)offers.size() - 1;
    if (g_step == Step::Installing && update::state() == update::State::Finished) {
        enter(Step::Result, c.now);
        bool any = false;
        for (const update::Outcome& o : update::outcomes()) any = any || o.ok;
        // The offer to star the repository comes once, after an update that worked; it is not repeated whatever the answer.
        if (any && !settings::starAsked(kName)) { g_starOffered = true; settings::setStarAsked(kName); }
    }

    screen::show(c.window, build(t, lang, offers, done), c.device);
    int click = screen::click();
    int side = click == 3 ? -1 : click == 4 ? 1 : (k.side && k.side != was.side) ? k.side : 0;
    bool tab = click >= 100 && click - 100 < strings::count();
    if (side || tab) {   // the language changes at once, in any step
        g_chosen = tab ? click - 100 : (lang + side + strings::count()) % strings::count();
        settings::setLanguage(narrow(strings::lang(g_chosen).code));
        log("update: language set to %s", narrow(strings::lang(g_chosen).code).c_str());
        return;
    }
    if (click >= 10 && click - 10 < (int)offers.size()) g_sel = click - 10;
    if (c.now < g_answerAt) return;

    bool yes = click == 1 || (k.south && !was.south) || (k.enter && !was.enter);
    bool no = click == 2 || (k.east && !was.east) || (k.back && !was.back);
    bool star = click == 5 || (k.west && !was.west) || (k.extra && !was.extra);
    if (!offers.empty() && k.dir && k.dir != was.dir) g_sel = ((g_sel + k.dir) % (int)offers.size() + (int)offers.size()) % (int)offers.size();   // wraps around at both ends

    switch (g_step) {
    case Step::Asking:
        if (yes) { update::accept(); enter(Step::Installing, c.now); }
        else if (no) { update::later(); enter(Step::Done, c.now); }
        break;
    case Step::Installing:
        if (no) enter(Step::Done, c.now);   // the update goes on in the background; nothing more is shown
        break;
    case Step::Result: {
        bool any = false;
        for (const update::Outcome& o : done) any = any || o.ok;
        if (star && any && g_starOffered) {   // the repository's page opens in the browser; this page stays, and comes back with the game
            ShellExecuteW(nullptr, L"open", (std::wstring(L"https://github.com/") + widen(kRepo)).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            log("update: opened the repository so it can be starred");
            g_starOffered = false;
            break;
        }
        if (yes && any) {
            log("update: closing the game after the update");
            PostMessageW(c.window, WM_CLOSE, 0, 0);
            g_closeAt = c.now + kForceMs;
            enter(Step::Done, c.now);
        } else if (no || yes) enter(Step::Done, c.now);
        break;
    }
    default: break;
    }
}
}  // namespace

const Feature feature = {"update", init, tick, start, busy, true};
}  // namespace vp::update_feature
