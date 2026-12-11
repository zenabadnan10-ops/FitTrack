// Common3.h - small helpers shared by the three Member 3 pages
#pragma once
#include <string>
#include "../../member1/gui/Page.h"
#include "../core/ExerciseCatalog.h"
#include "../storage/PlanStorage.h"
#include "Ids3.h"
#include "RowButton.h"

namespace ft {
namespace m3 {

// Load the signed-in user's saved plan the first time a Member 3 page is shown.
inline void ensurePlanner(App& app) {
    if (app.plannerUser == app.user) return;
    app.planner.reset();
    planstore::loadPlan(app.user, app.planner);
    app.plannerUser = app.user;
    app.plannerDay = 0;
}

// The exercise list behind the drop-downs, loaded once (file + every exercise of the recommendation templates).
inline ExerciseCatalog& catalog() {
    static ExerciseCatalog c;
    return c;
}
inline void ensureCatalog(App& app) {
    static bool loaded = false;
    if (loaded) return;
    loaded = true;
    catalog().loadFile(planstore::dataDir() + "/planner_exercises.txt");
    catalog().addFromTemplates(app.templates);
}

inline void savePlanner(App& app) { planstore::savePlan(app.user, app.planner); }

inline std::string plural(int n, const char* one, const char* many) { return str(n) + " " + (n == 1 ? one : many); }

// whole text must be digits ("12"); false for "", "-3", "1.5", "abc"
inline bool toInt(const std::string& s, int& out) {
    if (s.empty() || s.size() > 5) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    out = std::atoi(s.c_str());
    return true;
}

inline std::string trimmed(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

// ---- drop-down lists (native COMBOBOX, list-only) ----
// (x, y, w) is the closed box; `listHeight` is how tall the opened list may be.
inline HWND combo(HWND parent, int id, int x, int y, int w, int listHeight, HFONT font) {
    HWND c = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, x, y, w,
                             listHeight, parent, (HMENU)(INT_PTR)id, ui::inst(), nullptr);
    ui::setFont(c, font);
    SendMessage(c, CB_SETITEMHEIGHT, (WPARAM)-1, 28);  // height of the closed box
    return c;
}
inline void comboClear(HWND c) { SendMessage(c, CB_RESETCONTENT, 0, 0); }
inline void comboAdd(HWND c, const std::string& s) { SendMessage(c, CB_ADDSTRING, 0, (LPARAM)s.c_str()); }
inline void comboSelect(HWND c, int index) { SendMessage(c, CB_SETCURSEL, (WPARAM)index, 0); }  // -1 = nothing
inline int comboIndex(HWND c) { return (int)SendMessage(c, CB_GETCURSEL, 0, 0); }                // -1 = nothing

// Fills `c` with labels, remembering the numbers in `vals`; `current` is added if it is not offered, then selected.
inline void comboFillNumbers(HWND c, std::vector<int>& vals, std::vector<int> options, int current,
                             std::string (*label)(int)) {
    bool have = false;
    for (int v : options) if (v == current) have = true;
    if (!have) {
        options.push_back(current);
        std::sort(options.begin(), options.end());
    }
    comboClear(c);
    vals = options;
    int sel = 0;
    for (size_t i = 0; i < vals.size(); ++i) {
        comboAdd(c, label(vals[i]));
        if (vals[i] == current) sel = (int)i;
    }
    comboSelect(c, sel);
}

// A text box with the page-drawn rounded frame: (x, y, w) is the FRAME; the edit sits inside it.
inline HWND editBox(HWND parent, int id, int x, int y, int w, HFONT font) {
    return ui::edit(parent, id, x + 12, y + 8, w - 24, 22, font);
}

inline void drawEditFrame(HDC dc, HWND edit) {
    RECT r;
    GetWindowRect(edit, &r);
    POINT a = {r.left, r.top}, b = {r.right, r.bottom};
    HWND parent = GetParent(edit);
    ScreenToClient(parent, &a);
    ScreenToClient(parent, &b);
    RECT f = {a.x - 12, a.y - 8, b.x + 12, b.y + 8};
    bool focus = GetFocus() == edit;
    ui::fillRound(dc, f, 16, theme::WHITE, focus ? theme::LIME_DARK : theme::BORDER, focus ? 2 : 1);
}

inline void drawBar(HDC dc, int x, int y, int w, int h, double frac, COLORREF fill = theme::LIME_DARK) {
    RECT bg = {x, y, x + w, y + h};
    ui::fillRound(dc, bg, h, theme::PALE, theme::PALE);
    if (frac > 0) {
        int fw = (int)(w * (frac > 1 ? 1 : frac));
        if (fw < h) fw = h;
        RECT fg = {x, y, x + fw, y + h};
        ui::fillRound(dc, fg, h, fill, fill);
    }
}

}  // namespace m3
}  // namespace ft
