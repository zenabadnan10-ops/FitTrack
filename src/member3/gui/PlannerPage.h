// PlannerPage.h - Weekly Workout Planner (Member 3)
// Pick a week and a day, then choose an exercise from the drop-down lists (category, exercise, sets, reps,
// duration) to add / update / remove it, mark it done, or make the day a rest day. Nothing has to be typed.
// Every change goes through WorkoutPlanner (General Tree + Queue) and is saved to the user's plan file.
#pragma once
#include "Common3.h"

namespace ft {

class PlannerPage : public Page {
    enum { ROWS = 7 };
    HWND prev_ = nullptr, next_ = nullptr, newWeek_ = nullptr, fromRec_ = nullptr, delWeek_ = nullptr;
    HWND chip_[7] = {};
    HWND cat_ = nullptr, ex_ = nullptr, sets_ = nullptr, reps_ = nullptr, dur_ = nullptr;
    HWND add_ = nullptr, update_ = nullptr, remove_ = nullptr, toggle_ = nullptr, rest_ = nullptr;
    HWND up_ = nullptr, down_ = nullptr;
    HWND row_[ROWS] = {};
    int sel_ = -1;     // selected exercise (index inside the day)
    int scroll_ = 0;   // first visible exercise
    std::string msg_;
    bool msgError_ = false;

    // what each drop-down currently offers
    std::vector<std::string> exNames_;
    std::vector<int> setsVals_, repsVals_, durVals_;

    PlanNode* week_() { return app.planner.activeWeek(); }
    PlanNode* day_() {
        PlanNode* w = week_();
        return w ? app.planner.tree.dayOf(w, app.plannerDay) : nullptr;
    }
    PlanNode* selected_() {
        PlanNode* d = day_();
        if (!d || sel_ < 0 || sel_ >= (int)d->children.size()) return nullptr;
        return d->children[sel_];
    }
    void say_(const std::string& m, bool err = false) { msg_ = m; msgError_ = err; }

public:
    using Page::Page;

    void create() override {
        using namespace layout;
        HWND p = app.hwnd;

        // ---- week selector row ----
        prev_ = add(ui::button(p, ID_PL_PREV, "<", CX, 96, 44, 44, app.fontBold, ui::BTN_SECONDARY));
        next_ = add(ui::button(p, ID_PL_NEXT, ">", CX + 308, 96, 44, 44, app.fontBold, ui::BTN_SECONDARY));
        newWeek_ = add(ui::button(p, ID_PL_NEWWEEK, "New week", CX + 372, 98, 120, 40, app.fontBold, ui::BTN_SECONDARY));
        fromRec_ = add(ui::button(p, ID_PL_FROMREC, "From my plan", CX + 500, 98, 170, 40, app.fontBold, ui::BTN_PRIMARY));
        delWeek_ = add(ui::button(p, ID_PL_DELWEEK, "Delete week", CX + 678, 98, 140, 40, app.fontBold, ui::BTN_SECONDARY));

        // ---- seven day chips ----
        for (int i = 0; i < 7; ++i)
            chip_[i] = add(ui::button(p, ID_PL_DAY0 + i, dayName(i), CX + i * 126, 152, 118, 44, app.fontBold, ui::BTN_CHIP));

        // ---- exercise rows (card on the left) ----
        for (int i = 0; i < ROWS; ++i)
            row_[i] = add(ui::button(p, ID_PL_ROW0 + i, "", CX + 16, 276 + i * 48, 528, 42, app.fontBold, ui::BTN_ROW));
        up_ = add(ui::button(p, ID_PL_UP, "Scroll up", CX + 16, 622, 110, 34, app.fontSmall, ui::BTN_LINK));
        down_ = add(ui::button(p, ID_PL_DOWN, "Scroll down", CX + 134, 622, 120, 34, app.fontSmall, ui::BTN_LINK));

        // ---- drop-downs and buttons (card on the right) ----
        int fx = CX + 600;
        cat_ = add(m3::combo(p, ID_PL_CAT, fx, 274, 258, 240, app.fontNormal));
        ex_ = add(m3::combo(p, ID_PL_EX, fx, 336, 258, 320, app.fontNormal));
        sets_ = add(m3::combo(p, ID_PL_SETS, fx, 398, 64, 240, app.fontNormal));
        reps_ = add(m3::combo(p, ID_PL_REPS, fx + 72, 398, 76, 240, app.fontNormal));
        dur_ = add(m3::combo(p, ID_PL_DUR, fx + 156, 398, 102, 240, app.fontNormal));
        add_ = add(ui::button(p, ID_PL_ADD, "Add to day", fx, 444, 258, 36, app.fontBold, ui::BTN_PRIMARY));
        update_ = add(ui::button(p, ID_PL_UPDATE, "Update selected", fx, 488, 258, 36, app.fontBold, ui::BTN_SECONDARY));
        remove_ = add(ui::button(p, ID_PL_REMOVE, "Remove selected", fx, 532, 258, 36, app.fontBold, ui::BTN_SECONDARY));
        toggle_ = add(ui::button(p, ID_PL_TOGGLE, "Mark as done", fx, 576, 258, 36, app.fontBold, ui::BTN_SECONDARY));
        rest_ = add(ui::button(p, ID_PL_REST, "Make rest day", fx, 620, 258, 36, app.fontBold, ui::BTN_SECONDARY));
    }

    void onEnter() override {
        m3::ensurePlanner(app);
        m3::ensureCatalog(app);
        msg_.clear();
        sel_ = -1;
        scroll_ = 0;
        fillCategories_();
        clearFields_();
        sync_();
    }

    bool onCommand(int id) override {
        if (id >= ID_PL_DAY0 && id < ID_PL_DAY0 + 7) {
            app.plannerDay = id - ID_PL_DAY0;
            sel_ = -1;
            scroll_ = 0;
            clearFields_();
            msg_.clear();
            return changed_(false);
        }
        if (id >= ID_PL_ROW0 && id < ID_PL_ROW0 + ROWS) {
            sel_ = scroll_ + (id - ID_PL_ROW0);
            loadFields_();
            return changed_(false);
        }
        switch (id) {
        case ID_PL_CAT:  // a category was picked: list only its exercises
            fillExercises_("");
            return changed_(false);
        case ID_PL_EX: {  // an exercise was picked: offer its usual sets / reps / duration
            int i = m3::comboIndex(ex_);
            const CatalogEntry* e = (i >= 0 && i < (int)exNames_.size()) ? m3::catalog().find(exNames_[i]) : nullptr;
            if (e) fillNumbers_(e->sets, e->reps, e->durationSec);
            return true;
        }
        case ID_PL_SETS: case ID_PL_REPS: case ID_PL_DUR: return true;  // read when a button is pressed
        case ID_PL_PREV: case ID_PL_NEXT: {
            int n = app.planner.weekCount(), i = app.planner.activeIndex();
            if (n < 2 || i < 0) return true;
            i += (id == ID_PL_NEXT) ? 1 : -1;
            if (i < 0) i = n - 1;
            if (i >= n) i = 0;
            app.planner.setActiveWeek(app.planner.weeks()[i]);
            sel_ = -1; scroll_ = 0; clearFields_(); msg_.clear();
            return changed_(true);
        }
        case ID_PL_NEWWEEK: {
            PlanNode* w = app.planner.newWeek(app.planner.nextWeekName());
            sel_ = -1; scroll_ = 0; clearFields_();
            say_(w ? "Created " + w->name + ". Pick a day and add exercises." : "Could not create a week.", w == nullptr);
            return changed_(true);
        }
        case ID_PL_FROMREC: return fromRecommendation_();
        case ID_PL_DELWEEK: return deleteWeek_();
        case ID_PL_ADD: return addExercise_();
        case ID_PL_UPDATE: return updateExercise_();
        case ID_PL_REMOVE: return removeExercise_();
        case ID_PL_TOGGLE: {
            PlanNode* ex = selected_();
            if (!ex) { say_("Select an exercise first.", true); return changed_(false); }
            app.planner.setDone(ex, !ex->done);
            say_(ex->done ? "Marked \"" + ex->name + "\" as done." : "Marked \"" + ex->name + "\" as not done.");
            return changed_(true);
        }
        case ID_PL_REST: return toggleRest_();
        case ID_PL_UP: --scroll_; return changed_(false);
        case ID_PL_DOWN: ++scroll_; return changed_(false);
        }
        return false;
    }

    void onPaint(HDC dc, const RECT&) override {
        using namespace layout;
        PlanNode* w = week_();
        PlanNode* d = day_();

        ui::drawLine(dc, "Weekly planner", CX, 18, app.fontHeading, theme::TEXT);
        std::string sub;
        COLORREF subColor = theme::MUTED;
        if (!msg_.empty()) {
            sub = msg_;
            subColor = msgError_ ? theme::DANGER : theme::LIME_DARK;
        } else if (w) {
            WeekStats ws = app.planner.weekStats(w);
            sub = "Week " + str(app.planner.activeIndex() + 1) + " of " + str(app.planner.weekCount()) + "  |  " +
                  str(ws.done) + " of " + str(ws.exercises) + " exercises done  |  about " + str(ws.minutes) + " min planned";
        } else {
            sub = "Create your first week, or build one from your recommended plan.";
        }
        RECT sr = {CX, 62, RIGHT, 90};
        ui::drawText(dc, sub, sr, app.fontNormal, subColor, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        // ---- week name card ----
        RECT wc = {CX + 52, 96, CX + 300, 140};
        ui::card(dc, wc, 22);
        RECT wt = {CX + 66, 96, CX + 286, 140};
        ui::drawText(dc, w ? w->name : "No week yet", wt, app.fontBold, w ? theme::TEXT : theme::MUTED,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        // ---- left card: the selected day ----
        RECT lc = {CX, 208, CX + 560, 664};
        ui::card(dc, lc);
        if (!w || !d) {
            ui::drawLine(dc, "No weekly plan yet", lc.left + 24, 232, app.fontBig, theme::TEXT);
            RECT t = {lc.left + 24, 266, lc.right - 24, 400};
            ui::drawWrapped(dc, "Press \"From my plan\" to turn your recommended workout into a full week, or "
                                "\"New week\" to start from an empty one and add your own exercises.",
                            t, app.fontNormal, theme::MUTED);
        } else {
            DayStats ds = app.planner.dayStats(d);
            ui::drawLine(dc, std::string(dayName(app.plannerDay)) + (d->rest ? "  -  Rest day" : ""), lc.left + 24, 220,
                         app.fontBig, theme::TEXT);
            std::string info = d->rest ? "No exercises planned"
                                       : m3::plural(ds.exercises, "exercise", "exercises") + "  |  " + str(ds.done) +
                                             " done  |  about " + str(ds.minutes) + " min";
            ui::drawLine(dc, info, lc.left + 24, 248, app.fontSmall, theme::MUTED);
            RECT body = {lc.left + 24, 300, lc.right - 24, 560};
            if (d->rest) {
                ui::drawWrapped(dc, "Rest day. Recovery is part of training. Use \"Make workout day\" if you want to "
                                    "train on this day.", body, app.fontNormal, theme::MUTED);
            } else if (ds.exercises == 0) {
                ui::drawWrapped(dc, "No exercises on this day yet. Choose an exercise on the right, adjust the sets, "
                                    "reps or duration if you like, and press \"Add to day\".", body, app.fontNormal, theme::MUTED);
            } else if (ds.exercises > ROWS) {
                int last = scroll_ + ROWS < ds.exercises ? scroll_ + ROWS : ds.exercises;
                ui::drawLine(dc, "Showing " + str(scroll_ + 1) + "-" + str(last) + " of " + str(ds.exercises), lc.left + 280, 632,
                             app.fontCaption, theme::MUTED);
            }
        }

        // ---- right card: choose an exercise ----
        RECT rc = {CX + 580, 208, RIGHT, 664};
        ui::card(dc, rc);
        int fx = CX + 600;
        ui::drawLine(dc, "Choose an exercise", fx, 222, app.fontBold, theme::TEXT);
        ui::drawLine(dc, "Category", fx, 254, app.fontSmall, theme::MUTED);
        ui::drawLine(dc, "Exercise", fx, 316, app.fontSmall, theme::MUTED);
        ui::drawLine(dc, "Sets", fx, 378, app.fontSmall, theme::MUTED);
        ui::drawLine(dc, "Reps", fx + 72, 378, app.fontSmall, theme::MUTED);
        ui::drawLine(dc, "Duration", fx + 156, 378, app.fontSmall, theme::MUTED);
    }

private:
    // ---------- view refresh ----------
    bool changed_(bool save) {
        if (save) m3::savePlanner(app);
        sync_();
        app.refresh();
        return true;
    }

    void sync_() {
        PlanNode* w = week_();
        PlanNode* d = day_();
        int n = d ? (int)d->children.size() : 0;
        if (sel_ >= n) sel_ = -1;
        int maxScroll = n > ROWS ? n - ROWS : 0;
        if (scroll_ > maxScroll) scroll_ = maxScroll;
        if (scroll_ < 0) scroll_ = 0;
        bool showRows = d && !d->rest;

        for (int i = 0; i < ROWS; ++i) {
            int idx = scroll_ + i;
            if (showRows && idx < n) {
                PlanNode* ex = d->children[idx];
                ui::setRow(row_[i], ex->name + "\t" + describeExercise(PlanTree::sets(ex), PlanTree::reps(ex), PlanTree::durationSec(ex)),
                           0, ex->done ? ui::ROW_DONE : 0);
                ui::setSelected(row_[i], idx == sel_);
                ShowWindow(row_[i], SW_SHOW);
            } else {
                ShowWindow(row_[i], SW_HIDE);
            }
        }
        ShowWindow(up_, (showRows && scroll_ > 0) ? SW_SHOW : SW_HIDE);
        ShowWindow(down_, (showRows && scroll_ < maxScroll) ? SW_SHOW : SW_HIDE);

        for (int i = 0; i < 7; ++i) {
            std::string label = std::string(dayName(i)).substr(0, 3);
            PlanNode* day = w ? app.planner.tree.dayOf(w, i) : nullptr;
            if (day) label += day->rest ? "  (rest)" : (day->children.empty() ? "" : "  (" + str((int)day->children.size()) + ")");
            SetWindowTextA(chip_[i], label.c_str());
            ui::setSelected(chip_[i], i == app.plannerDay);
        }

        PlanNode* ex = selected_();
        SetWindowTextA(toggle_, ex && ex->done ? "Mark as not done" : "Mark as done");
        SetWindowTextA(rest_, d && d->rest ? "Make workout day" : "Make rest day");
        EnableWindow(prev_, app.planner.weekCount() > 1);
        EnableWindow(next_, app.planner.weekCount() > 1);
        EnableWindow(delWeek_, w != nullptr);
        EnableWindow(add_, d != nullptr);
        EnableWindow(rest_, d != nullptr);
        EnableWindow(update_, ex != nullptr);
        EnableWindow(remove_, ex != nullptr);
        EnableWindow(toggle_, ex != nullptr);
    }

    // ---------- the drop-downs ----------
    void fillCategories_() {
        m3::comboClear(cat_);
        m3::comboAdd(cat_, "All exercises");
        for (const std::string& c : m3::catalog().categories()) m3::comboAdd(cat_, c);
        m3::comboSelect(cat_, 0);
    }

    // Lists the exercises of the chosen category. `extra` (an exercise that is not in the catalog) is added if needed
    // and selected; otherwise nothing is selected.
    void fillExercises_(const std::string& extra) {
        int ci = m3::comboIndex(cat_);
        std::vector<std::string> cats = m3::catalog().categories();
        std::string category = (ci >= 1 && ci - 1 < (int)cats.size()) ? cats[ci - 1] : "";
        exNames_.clear();
        for (int i : m3::catalog().indicesIn(category)) exNames_.push_back(m3::catalog().items()[i].name);
        int sel = -1;
        if (!extra.empty()) {
            for (size_t i = 0; i < exNames_.size(); ++i) if (toLower(exNames_[i]) == toLower(extra)) sel = (int)i;
            if (sel < 0) { exNames_.push_back(extra); sel = (int)exNames_.size() - 1; }
        }
        m3::comboClear(ex_);
        for (const std::string& n : exNames_) m3::comboAdd(ex_, n);
        m3::comboSelect(ex_, sel);
    }

    void fillNumbers_(int sets, int reps, int durationSec) {
        m3::comboFillNumbers(sets_, setsVals_, ExerciseCatalog::setsOptions(), sets, ExerciseCatalog::numberLabel);
        m3::comboFillNumbers(reps_, repsVals_, ExerciseCatalog::repsOptions(), reps, ExerciseCatalog::numberLabel);
        m3::comboFillNumbers(dur_, durVals_, ExerciseCatalog::durationOptions(), durationSec, ExerciseCatalog::durationLabel);
    }

    void clearFields_() {
        m3::comboSelect(cat_, 0);
        fillExercises_("");
        fillNumbers_(3, 10, 0);
    }

    void loadFields_() {
        PlanNode* ex = selected_();
        if (!ex) { clearFields_(); return; }
        m3::comboSelect(cat_, 0);
        fillExercises_(ex->name);
        fillNumbers_(PlanTree::sets(ex), PlanTree::reps(ex), PlanTree::durationSec(ex));
    }

    // Reads the drop-downs. Fails (with a message) if no exercise is chosen or neither reps nor duration is set.
    bool readFields_(std::string& name, int& sets, int& reps, int& dur) {
        int e = m3::comboIndex(ex_), s = m3::comboIndex(sets_), r = m3::comboIndex(reps_), d = m3::comboIndex(dur_);
        if (e < 0 || e >= (int)exNames_.size()) { say_("Choose an exercise from the list first.", true); return false; }
        if (s < 0 || s >= (int)setsVals_.size() || r < 0 || r >= (int)repsVals_.size() || d < 0 || d >= (int)durVals_.size()) {
            say_("Choose the sets, reps and duration first.", true);
            return false;
        }
        name = exNames_[e];
        sets = setsVals_[s]; reps = repsVals_[r]; dur = durVals_[d];
        if (reps == 0 && dur == 0) { say_("Choose repetitions or a duration (both are \"None\").", true); return false; }
        return true;
    }

    // ---------- actions ----------
    bool fromRecommendation_() {
        if (!app.profileComplete) {
            say_("Complete the fitness assessment first - your weekly plan is built from it.", true);
            return changed_(false);
        }
        if (!app.haveRec) app.makeRecommendation(false);
        bool training[7];
        int count = 0;
        for (int i = 0; i < 7; ++i) { training[i] = app.profile.days[i]; if (training[i]) ++count; }
        if (count == 0) { training[0] = training[2] = training[4] = true; count = 3; }  // Mon / Wed / Fri fallback
        std::string name = app.planner.nextWeekName() + " - " + app.rec.plan.name;
        PlanNode* w = app.planner.newWeekFromPlan(name, app.rec.plan.exercises, training);
        sel_ = -1; scroll_ = 0; clearFields_();
        say_(w ? "Built " + w->name + " with " + m3::plural(count, "training day", "training days") + "."
               : "Could not build the week.", w == nullptr);
        return changed_(true);
    }

    bool deleteWeek_() {
        PlanNode* w = week_();
        if (!w) return true;
        std::string q = "Delete \"" + w->name + "\" and all of its exercises?";
        if (MessageBoxA(app.hwnd, q.c_str(), "FitTrack", MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
        std::string was = w->name;
        app.planner.deleteWeek(w);
        sel_ = -1; scroll_ = 0; clearFields_();
        say_("Deleted " + was + ".");
        return changed_(true);
    }

    bool addExercise_() {
        PlanNode* d = day_();
        if (!d) { say_("Create a week first.", true); return changed_(false); }
        std::string name; int sets, reps, dur;
        if (!readFields_(name, sets, reps, dur)) return changed_(false);
        PlanNode* ex = app.planner.addExercise(d, name, sets, reps, dur);
        if (!ex) { say_("Could not add the exercise.", true); return changed_(false); }
        sel_ = (int)d->children.size() - 1;
        if (sel_ >= scroll_ + ROWS) scroll_ = sel_ - ROWS + 1;
        say_("Added \"" + ex->name + "\" to " + dayName(app.plannerDay) + ".");
        return changed_(true);
    }

    bool updateExercise_() {
        PlanNode* ex = selected_();
        if (!ex) { say_("Select an exercise in the list first.", true); return changed_(false); }
        std::string name; int sets, reps, dur;
        if (!readFields_(name, sets, reps, dur)) return changed_(false);
        app.planner.updateExercise(ex, name, sets, reps, dur);
        say_("Updated \"" + name + "\".");
        return changed_(true);
    }

    bool removeExercise_() {
        PlanNode* ex = selected_();
        if (!ex) { say_("Select an exercise in the list first.", true); return changed_(false); }
        std::string name = ex->name;
        app.planner.removeExercise(ex);
        sel_ = -1;
        clearFields_();
        say_("Removed \"" + name + "\".");
        return changed_(true);
    }

    bool toggleRest_() {
        PlanNode* d = day_();
        if (!d) return true;
        if (d->rest) {
            app.planner.setRestDay(d, false);
            say_(std::string(dayName(app.plannerDay)) + " is a workout day again.");
        } else {
            int n = (int)d->children.size();
            if (n > 0) {
                std::string q = std::string("Making ") + dayName(app.plannerDay) + " a rest day removes its " +
                                m3::plural(n, "exercise", "exercises") + ". Continue?";
                if (MessageBoxA(app.hwnd, q.c_str(), "FitTrack", MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
            }
            app.planner.setRestDay(d, true);
            sel_ = -1;
            clearFields_();
            say_(std::string(dayName(app.plannerDay)) + " is now a rest day.");
        }
        return changed_(true);
    }
};

}  // namespace ft
