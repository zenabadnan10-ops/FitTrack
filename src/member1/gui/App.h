// App.h - shared application state passed to every page
#pragma once
#include <windows.h>
#include <map>
#include <string>
#include <vector>
#include "../core/AssessmentHistory.h"
#include "../core/DecisionTree.h"
#include "../core/Models.h"
#include "../core/Recommender.h"
#include "../storage/FileStorage.h"
#include "../../member3/core/WorkoutPlanner.h"  // Member 3: General Tree + Queue

namespace ft {

class Page;

enum PageId { PG_LOGIN = 0, PG_HOME, PG_ONBOARD, PG_RESULT, PG_TREE,
              PG_PLANNER, PG_SCHEDULE, PG_HIERARCHY,  // Member 3 screens
              PG_COUNT };

struct App {
    HWND hwnd = nullptr;
    HFONT fontCaption = nullptr, fontSmall = nullptr, fontNormal = nullptr, fontBold = nullptr, fontBig = nullptr,
          fontInput = nullptr, fontTitle = nullptr, fontHeading = nullptr, fontHuge = nullptr;

    // sidebar controls (shown on every page except login)
    HWND nav[4] = {};
    HWND nav3[3] = {};  // Member 3 sidebar items: Weekly planner, Schedule, Hierarchy
    std::vector<HWND> chrome;

    // session
    std::string user;
    UserProfile profile;
    bool profileComplete = false;
    int savedStep = 0;

    // Member 1 data structures
    AssessmentHistory history;  // two stacks: undo / redo
    DecisionTree tree;
    std::map<std::string, WorkoutTemplate> templates;
    Recommendation rec;
    bool haveRec = false;

    // Member 3 data structures (General Tree of weekly plans + Queue of upcoming workouts)
    WorkoutPlanner planner;
    std::string plannerUser;  // whose saved plan is loaded into `planner`
    int plannerDay = 0;       // day selected in the planner / schedule screens (0 = Monday)

    // onboarding state
    int onboardStep = 0;
    bool returnToReview = false;

    Page* pages[PG_COUNT] = {};
    int current = -1;

    // navigation (defined in Page.h)
    void goTo(int page);
    void refresh();
    void startAssessment();
    void openPlan();
    void openTree();
    void logout();

    void makeRecommendation(bool save) {
        rec = buildRecommendation(tree, templates, profile);
        haveRec = true;
        if (save) storage::appendRecommendation(user, rec, profile);
    }
};

}  // namespace ft
