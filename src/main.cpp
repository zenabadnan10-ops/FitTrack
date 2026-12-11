// FitTrack - Member 1: Intelligent Fitness Recommendation Manager
// Win32 entry point: window, sidebar, painting, owner-drawn buttons and navigation.
#include <windows.h>
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif
#include <string>

#include "member1/gui/App.h"
#include "member1/gui/HomePage.h"
#include "member1/gui/LoginPage.h"
#include "member1/gui/OnboardingPage.h"
#include "member1/gui/Page.h"
#include "member1/gui/ResultPage.h"
#include "member1/gui/TreePage.h"
#include "member3/gui/HierarchyPage.h"
#include "member3/gui/PlannerPage.h"
#include "member3/gui/SchedulePage.h"

using namespace ft;

static App* g_app = nullptr;
static HBRUSH g_whiteBrush = nullptr;
static HDC g_backDC = nullptr;      // copy of the last painted page (without buttons)
static HBITMAP g_backBmp = nullptr;

static HFONT makeFont(int height, bool bold) {
    return CreateFontA(height, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
}

// ---------------- sidebar ----------------
static void paintSidebar(HDC dc) {
    using namespace layout;
    RECT side = {0, 0, SIDE, H};
    ui::fillSolid(dc, side, theme::HEADER);
    ui::circle(dc, 20, H - 10, 120, ui::mix(theme::HEADER, theme::LIME, 0.05), ui::mix(theme::HEADER, theme::LIME, 0.05));
    ui::fillSolid(dc, RECT{SIDE - 1, 0, SIDE, H}, theme::HEADER);

    RECT logo = {24, 24, 62, 62};
    ui::fillRound(dc, logo, 14, theme::LIME, theme::LIME);
    ui::drawText(dc, "F", logo, g_app->fontBig, theme::HEADER, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    ui::drawLine(dc, "FitTrack", 74, 26, g_app->fontTitle, theme::WHITE);
    ui::drawLine(dc, "MENU", 28, 84, g_app->fontCaption, ui::mix(theme::HEADER, theme::LIME, 0.6));

    // signed-in user chip
    std::string initial = g_app->user.empty() ? "?" : std::string(1, (char)toupper((unsigned char)g_app->user[0]));
    ui::badge(dc, 48, H - 138, 22, theme::LIME, initial, g_app->fontBig, theme::HEADER);
    RECT nm = {82, H - 150, SIDE - 14, H - 130};
    ui::drawText(dc, g_app->user, nm, g_app->fontBold, theme::WHITE, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    ui::drawLine(dc, "Signed in", 82, H - 128, g_app->fontCaption, theme::SOFT_WHITE);
}

static void paintWindow(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    ui::gradientV(mem, rc, theme::BG_TOP, theme::BG_BOTTOM);
    if (g_app->current >= 0) {
        Page* page = g_app->pages[g_app->current];
        if (page->hasSidebar()) paintSidebar(mem);
        page->onPaint(mem, rc);
    }

    if (!g_backDC) {
        g_backDC = CreateCompatibleDC(hdc);
        g_backBmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        SelectObject(g_backDC, g_backBmp);
    }
    BitBlt(g_backDC, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

// ---------------- owner-drawn buttons ----------------
static void drawButton(DRAWITEMSTRUCT* d) {
    HWND hw = d->hwndItem;
    HDC dc = d->hDC;
    int kind = (int)GetWindowLongPtr(hw, GWLP_USERDATA);
    bool pressed = (d->itemState & ODS_SELECTED) != 0;
    bool disabled = (d->itemState & ODS_DISABLED) != 0;
    bool sel = ui::isSelected(hw);
    RECT r = d->rcItem;
    int w = r.right - r.left, h = r.bottom - r.top;
    char buf[256];
    GetWindowTextA(hw, buf, sizeof buf);
    std::string label = buf;
    HFONT font = (HFONT)SendMessage(hw, WM_GETFONT, 0, 0);

    // paint what is behind the button first, so rounded corners show the real background
    if (g_backDC) {
        POINT pt = {0, 0};
        MapWindowPoints(hw, g_app->hwnd, &pt, 1);
        BitBlt(dc, r.left, r.top, w, h, g_backDC, pt.x, pt.y, SRCCOPY);
    }

    switch (kind) {
    case ui::BTN_NAV: {  // sidebar item
        ui::fillSolid(dc, r, theme::HEADER);
        RECT pill = {r.left, r.top + 2, r.right, r.bottom - 2};
        if (sel) ui::fillRound(dc, pill, 22, theme::LIME, theme::LIME);
        else if (pressed) ui::fillRound(dc, pill, 22, ui::mix(theme::HEADER, theme::LIME, 0.15), ui::mix(theme::HEADER, theme::LIME, 0.15));
        ui::circle(dc, r.left + 24, r.top + h / 2, 5, sel ? theme::HEADER : theme::LIME, sel ? theme::HEADER : theme::LIME);
        RECT t = {r.left + 44, r.top, r.right - 8, r.bottom};
        ui::drawText(dc, label, t, font, sel ? theme::HEADER : theme::SOFT_WHITE, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    case ui::BTN_CARD: {  // selectable option card: "Title\nDescription"
        size_t nl = label.find('\n');
        std::string title = label.substr(0, nl), desc = nl == std::string::npos ? "" : label.substr(nl + 1);
        ui::fillRound(dc, r, 24, sel ? theme::PALE : theme::WHITE, sel ? theme::LIME_DARK : theme::BORDER, sel ? 3 : 1);
        ui::badge(dc, r.left + 44, r.top + 42, 22, sel ? theme::LIME : theme::PALE, title.substr(0, 1), g_app->fontBig, theme::HEADER);
        RECT t = {r.left + 22, r.top + 76, r.right - 16, r.top + 102};
        ui::drawText(dc, title, t, g_app->fontBig, theme::TEXT, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
        RECT ds = {r.left + 22, r.top + 104, r.right - 16, r.bottom - 8};
        ui::drawWrapped(dc, desc, ds, g_app->fontSmall, theme::MUTED);
        if (sel) {
            ui::circle(dc, r.right - 34, r.top + 38, 13, theme::LIME_DARK, theme::LIME_DARK);
            ui::tick(dc, r.right - 34, r.top + 38, theme::WHITE);
        }
        break;
    }
    case ui::BTN_ROW:  // Member 3 list rows (see member3/gui/RowButton.h)
        ui::paintRowButton(dc, hw, r, pressed, label, g_app->fontBold, font, g_app->fontSmall);
        break;
    case ui::BTN_CHIP:
        ui::fillRound(dc, r, h, sel ? theme::LIME : (pressed ? theme::PALE : theme::WHITE),
                      sel ? theme::LIME_DARK : theme::BORDER, sel ? 2 : 1);
        ui::drawText(dc, label, r, font, theme::TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    case ui::BTN_LINK:
        ui::fillSolid(dc, r, theme::WHITE);
        ui::drawText(dc, label, r, font, pressed ? theme::HEADER : theme::LIME_DARK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    default: {  // primary / secondary pill
        bool primary = kind == ui::BTN_PRIMARY;
        COLORREF fill = primary ? (pressed ? theme::LIME_DARK : theme::LIME) : (pressed ? theme::PALE : theme::WHITE);
        COLORREF border = primary ? theme::LIME_DARK : theme::BORDER;
        COLORREF txt = theme::TEXT;
        if (primary) txt = theme::HEADER;
        if (disabled) { fill = RGB(236, 240, 233); border = RGB(222, 228, 218); txt = RGB(165, 175, 165); }
        ui::fillRound(dc, r, h, fill, border, primary ? 2 : 1);
        ui::drawText(dc, label, r, font, txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        break;
    }
    }
    (void)w;
}

// ---------------- window procedure ----------------
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND: {
        if (!g_app) return 0;
        int id = LOWORD(wp), code = HIWORD(wp);
        if (code == EN_SETFOCUS || code == EN_KILLFOCUS) { g_app->refresh(); return 0; }  // focus ring on text boxes
        if (code == CBN_SELCHANGE) {  // Member 3 drop-down lists: tell the current page
            if (g_app->current >= 0) g_app->pages[g_app->current]->onCommand(id);
            return 0;
        }
        if (code != BN_CLICKED) return 0;
        switch (id) {  // sidebar
        case ID_NAV_HOME: g_app->returnToReview = false; g_app->goTo(PG_HOME); return 0;
        case ID_NAV_ASSESS: if (g_app->current != PG_ONBOARD) g_app->startAssessment(); return 0;
        case ID_NAV_PLAN: g_app->openPlan(); return 0;
        case ID_NAV_TREE: g_app->openTree(); return 0;
        case ID_NAV_LOGOUT: g_app->logout(); return 0;
        case ID_NAV_PLANNER: g_app->goTo(PG_PLANNER); return 0;      // Member 3
        case ID_NAV_SCHEDULE: g_app->goTo(PG_SCHEDULE); return 0;
        case ID_NAV_HIER: g_app->goTo(PG_HIERARCHY); return 0;
        }
        if (g_app->current >= 0) g_app->pages[g_app->current]->onCommand(id);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;  // everything is painted double-buffered in WM_PAINT
    case WM_PAINT:
        paintWindow(hwnd);
        return 0;
    case WM_DRAWITEM:
        drawButton((DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetBkColor(dc, theme::WHITE);
        SetTextColor(dc, theme::TEXT);
        return (LRESULT)g_whiteBrush;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    g_whiteBrush = CreateSolidBrush(theme::WHITE);

    App app;
    g_app = &app;
    app.fontCaption = makeFont(-12, false);
    app.fontSmall = makeFont(-14, false);
    app.fontNormal = makeFont(-16, false);
    app.fontBold = makeFont(-16, true);
    app.fontBig = makeFont(-19, true);
    app.fontInput = makeFont(-20, false);
    app.fontTitle = makeFont(-26, true);
    app.fontHeading = makeFont(-32, true);
    app.fontHuge = makeFont(-46, true);

    // ---- load data files that sit next to the .exe ----
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir = path;
    dir = dir.substr(0, dir.find_last_of("\\/"));
    storage::init(dir + "/data");
    planstore::init(dir + "/data");  // Member 3: weekly plan files live in data/users

    std::vector<DecisionRule> rules;
    if (!storage::loadTemplates(app.templates) || !storage::loadRules(rules)) {
        MessageBoxA(nullptr, "Could not load data/workout_templates.txt or data/decision_rules.txt.\n"
                             "Keep the 'data' folder next to FitTrack.exe.", "FitTrack", MB_OK | MB_ICONERROR);
        return 1;
    }
    for (const DecisionRule& r : rules) app.tree.insertRule(r);

    // ---- window ----
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "FitTrackWindow";
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT wr = {0, 0, layout::W, layout::H};
    AdjustWindowRect(&wr, style, FALSE);
    int w = wr.right - wr.left, h = wr.bottom - wr.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2, y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    app.hwnd = CreateWindowA("FitTrackWindow", "FitTrack", style, x < 0 ? 0 : x, y < 0 ? 0 : y, w, h, nullptr, nullptr, hInst, nullptr);

    // sidebar controls (hidden until a page with a sidebar is shown)
    const char* navText[4] = {"Home", "Assessment", "My plan", "Decision tree"};
    int navIds[4] = {ID_NAV_HOME, ID_NAV_ASSESS, ID_NAV_PLAN, ID_NAV_TREE};
    for (int i = 0; i < 4; ++i) {
        app.nav[i] = ui::button(app.hwnd, navIds[i], navText[i], 16, 108 + i * 56, 198, 48, app.fontNormal, ui::BTN_NAV);
        app.chrome.push_back(app.nav[i]);
    }
    const char* nav3Text[3] = {"Weekly planner", "Schedule", "Hierarchy"};  // Member 3
    int nav3Ids[3] = {ID_NAV_PLANNER, ID_NAV_SCHEDULE, ID_NAV_HIER};
    for (int i = 0; i < 3; ++i) {
        app.nav3[i] = ui::button(app.hwnd, nav3Ids[i], nav3Text[i], 16, 108 + (4 + i) * 56, 198, 48, app.fontNormal, ui::BTN_NAV);
        app.chrome.push_back(app.nav3[i]);
    }
    app.chrome.push_back(ui::button(app.hwnd, ID_NAV_LOGOUT, "Log out", 16, layout::H - 76, 198, 48, app.fontNormal, ui::BTN_NAV));

    app.pages[PG_LOGIN] = new LoginPage(app);
    app.pages[PG_HOME] = new HomePage(app);
    app.pages[PG_ONBOARD] = new OnboardingPage(app);
    app.pages[PG_RESULT] = new ResultPage(app);
    app.pages[PG_TREE] = new TreePage(app);
    app.pages[PG_PLANNER] = new PlannerPage(app);  // Member 3
    app.pages[PG_SCHEDULE] = new SchedulePage(app);
    app.pages[PG_HIERARCHY] = new HierarchyPage(app);
    for (Page* p : app.pages) { p->create(); p->show(false); }
    for (HWND hc : app.chrome) ShowWindow(hc, SW_HIDE);

    ShowWindow(app.hwnd, nShow);
    UpdateWindow(app.hwnd);
    app.goTo(PG_LOGIN);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessage(app.hwnd, &msg)) {  // gives Tab / arrow-key navigation
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    for (Page* p : app.pages) delete p;
    return (int)msg.wParam;
}
