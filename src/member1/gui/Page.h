// Page.h - base class for every screen. A page owns a list of child controls that are
// shown / hidden when the user navigates. All text and cards are painted in onPaint().
#pragma once
#include <vector>
#include "App.h"
#include "Ids.h"
#include "Widgets.h"

namespace ft {

class Page {
public:
    explicit Page(App& a) : app(a) {}
    virtual ~Page() {}

    virtual void create() = 0;                       // build the controls once
    virtual bool hasSidebar() const { return true; }
    virtual void onEnter() {}                        // called every time the page is shown
    virtual bool onCommand(int id) { (void)id; return false; }
    virtual void onPaint(HDC dc, const RECT& client) { (void)dc; (void)client; }

    void show(bool visible) {
        for (HWND h : ctrls_) ShowWindow(h, visible ? SW_SHOW : SW_HIDE);
    }

protected:
    App& app;
    std::vector<HWND> ctrls_;
    HWND add(HWND h) { ctrls_.push_back(h); return h; }
};

inline void App::refresh() {
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

inline void App::goTo(int page) {
    if (current >= 0 && pages[current]) pages[current]->show(false);
    current = page;
    bool sidebar = pages[page]->hasSidebar();
    for (HWND h : chrome) ShowWindow(h, sidebar ? SW_SHOW : SW_HIDE);
    int active = page == PG_HOME ? 0 : page == PG_ONBOARD ? 1 : page == PG_RESULT ? 2 : page == PG_TREE ? 3 : -1;
    for (int i = 0; i < 4; ++i) ui::setSelected(nav[i], i == active);
    int active3 = page == PG_PLANNER ? 0 : page == PG_SCHEDULE ? 1 : page == PG_HIERARCHY ? 2 : -1;
    for (int i = 0; i < 3; ++i) ui::setSelected(nav3[i], i == active3);
    pages[page]->show(true);
    pages[page]->onEnter();
    refresh();
    refresh();  // second pass: buttons now draw over the freshly painted page
}

inline void App::startAssessment() {
    history.clear();
    returnToReview = false;
    onboardStep = profileComplete ? 0 : savedStep;
    goTo(PG_ONBOARD);
}

inline void App::openPlan() {
    if (!profileComplete) {
        MessageBoxA(hwnd, "Please complete the fitness assessment first.", "FitTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!haveRec) makeRecommendation(false);
    goTo(PG_RESULT);
}

inline void App::openTree() { goTo(PG_TREE); }

inline void App::logout() {
    user.clear();
    profile = UserProfile();
    profileComplete = false;
    haveRec = false;
    returnToReview = false;
    goTo(PG_LOGIN);
}

}  // namespace ft
