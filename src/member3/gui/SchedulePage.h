// SchedulePage.h - Workout Schedule (Member 3)
// Seven day cards with completed / pending counts, a summary of the selected day, and the
// "upcoming workouts" Queue: the front of the queue is the next workout; completing it dequeues it.
#pragma once
#include "Common3.h"

namespace ft {

class SchedulePage : public Page {
    HWND chip_[7] = {};
    HWND editDay_ = nullptr, dayDone_ = nullptr, completeNext_ = nullptr, reset_ = nullptr;
    std::string msg_;
    bool msgError_ = false;

    PlanNode* week_() { return app.planner.activeWeek(); }
    PlanNode* day_() {
        PlanNode* w = week_();
        return w ? app.planner.tree.dayOf(w, app.plannerDay) : nullptr;
    }
    void say_(const std::string& m, bool err = false) { msg_ = m; msgError_ = err; }

    bool done_(bool save) {
        if (save) m3::savePlanner(app);
        sync_();
        app.refresh();
        return true;
    }

public:
    using Page::Page;

    void create() override {
        using namespace layout;
        HWND p = app.hwnd;
        for (int i = 0; i < 7; ++i)
            chip_[i] = add(ui::button(p, ID_SC_DAY0 + i, dayName(i), CX + i * 126 + 8, 104, 102, 32, app.fontBold, ui::BTN_CHIP));
        editDay_ = add(ui::button(p, ID_SC_EDITDAY, "Edit this day", CX + 20, 616, 150, 38, app.fontBold, ui::BTN_SECONDARY));
        dayDone_ = add(ui::button(p, ID_SC_DAYDONE, "Mark day complete", CX + 180, 616, 200, 38, app.fontBold, ui::BTN_PRIMARY));
        completeNext_ = add(ui::button(p, ID_SC_COMPLETENEXT, "Complete next workout", CX + 600, 616, 258, 38, app.fontBold, ui::BTN_PRIMARY));
        reset_ = add(ui::button(p, ID_SC_RESET, "Reset week", CX + 758, 292, 104, 30, app.fontSmall, ui::BTN_SECONDARY));
    }

    void onEnter() override {
        m3::ensurePlanner(app);
        app.planner.rebuildQueue();  // "today" may have changed since the last visit
        msg_.clear();
        sync_();
    }

    bool onCommand(int id) override {
        if (id >= ID_SC_DAY0 && id < ID_SC_DAY0 + 7) {
            app.plannerDay = id - ID_SC_DAY0;
            msg_.clear();
            return done_(false);
        }
        switch (id) {
        case ID_SC_EDITDAY: app.goTo(PG_PLANNER); return true;
        case ID_SC_DAYDONE: {
            PlanNode* d = day_();
            if (!d || d->rest || d->children.empty()) { say_("There is nothing to complete on this day.", true); return done_(false); }
            int n = app.planner.markDayDone(d);
            say_(n > 0 ? "Marked " + m3::plural(n, "exercise", "exercises") + " as done on " + dayName(app.plannerDay) + "."
                       : "Everything on this day was already done.");
            return done_(true);
        }
        case ID_SC_COMPLETENEXT: {
            Upcoming u;
            if (!app.planner.completeNext(&u)) { say_("No upcoming workouts - the queue is empty.", true); return done_(false); }
            say_("Completed " + std::string(dayName(u.dayIndex)) + " (" + u.label + "). Next in the queue is shown on the right.");
            return done_(true);
        }
        case ID_SC_RESET: {
            PlanNode* w = week_();
            if (!w) return true;
            if (MessageBoxA(app.hwnd, "Mark every exercise of this week as not done?", "FitTrack", MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
            app.planner.resetWeek(w);
            say_("Week progress reset.");
            return done_(true);
        }
        }
        return false;
    }

    void onPaint(HDC dc, const RECT&) override {
        using namespace layout;
        PlanNode* w = week_();

        ui::drawLine(dc, "Workout schedule", CX, 18, app.fontHeading, theme::TEXT);
        std::string sub;
        COLORREF subColor = theme::MUTED;
        if (!msg_.empty()) { sub = msg_; subColor = msgError_ ? theme::DANGER : theme::LIME_DARK; }
        else if (w) sub = w->name + "  |  tap a day to see its summary";
        else sub = "No weekly plan yet - create one in the Weekly planner.";
        RECT sr = {CX, 62, RIGHT, 90};
        ui::drawText(dc, sub, sr, app.fontNormal, subColor, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        // ---- seven day cards ----
        int today = WorkoutPlanner::todayIndex(std::time(nullptr));
        for (int i = 0; i < 7; ++i) {
            RECT c = {CX + i * 126, 96, CX + i * 126 + 118, 266};
            PlanNode* day = w ? app.planner.tree.dayOf(w, i) : nullptr;
            ui::card(dc, c, 22);
            if (i == today) ui::fillRound(dc, RECT{c.left, c.top, c.right, c.top + 6}, 6, theme::LIME_DARK, theme::LIME_DARK);
            if (!day) { ui::drawLine(dc, "-", c.left + 16, c.top + 60, app.fontNormal, theme::MUTED); continue; }

            DayStats s = app.planner.dayStats(day);
            std::string status;
            COLORREF col = theme::TEXT;
            if (day->rest) { status = "Rest day"; col = theme::MUTED; }
            else if (s.exercises == 0) { status = "Empty"; col = theme::MUTED; }
            else if (s.done == s.exercises) { status = "Completed"; col = theme::LIME_DARK; }
            else status = str(s.done) + " / " + str(s.exercises) + " done";
            RECT st = {c.left + 10, c.top + 48, c.right - 6, c.top + 70};
            ui::drawText(dc, status, st, app.fontSmall, col, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (!day->rest && s.exercises > 0) {
                m3::drawBar(dc, c.left + 12, c.top + 80, 94, 10, (double)s.done / s.exercises);
                ui::drawLine(dc, "about " + str(s.minutes) + " min", c.left + 12, c.top + 98, app.fontCaption, theme::MUTED);
                ui::drawLine(dc, str(s.exercises - s.done) + " pending", c.left + 12, c.top + 116, app.fontCaption, theme::MUTED);
            }
            if (i == today) ui::drawLine(dc, "TODAY", c.left + 12, c.top + 140, app.fontCaption, theme::LIME_DARK);
        }

        // ---- left card: selected day ----
        RECT lc = {CX, 284, CX + 560, 664};
        ui::card(dc, lc);
        PlanNode* d = day_();
        if (!d) {
            ui::drawLine(dc, "Nothing scheduled", lc.left + 24, 304, app.fontBig, theme::TEXT);
        } else {
            DayStats s = app.planner.dayStats(d);
            ui::drawLine(dc, std::string(dayName(app.plannerDay)) + (d->rest ? "  -  Rest day" : "  -  Daily summary"), lc.left + 24, 302,
                         app.fontBig, theme::TEXT);
            if (d->rest) {
                RECT b = {lc.left + 24, 346, lc.right - 24, 560};
                ui::drawWrapped(dc, "Rest day. Nothing is scheduled; recovery is part of the plan.", b, app.fontNormal, theme::MUTED);
            } else if (d->children.empty()) {
                RECT b = {lc.left + 24, 346, lc.right - 24, 560};
                ui::drawWrapped(dc, "No exercises yet. Use \"Edit this day\" to add some.", b, app.fontNormal, theme::MUTED);
            } else {
                ui::drawLine(dc, str(s.done) + " of " + str(s.exercises) + " completed  |  " + str(s.pendingMinutes) + " min still to do",
                             lc.left + 24, 330, app.fontSmall, theme::MUTED);
                const int maxRows = 6;
                for (int i = 0; i < (int)d->children.size() && i < maxRows; ++i) {
                    PlanNode* ex = d->children[i];
                    int y = 362 + i * 40;
                    if (ex->done) { ui::circle(dc, lc.left + 36, y + 14, 11, theme::LIME_DARK, theme::LIME_DARK); ui::tick(dc, lc.left + 36, y + 14, theme::WHITE); }
                    else ui::circle(dc, lc.left + 36, y + 14, 11, theme::WHITE, theme::BORDER, 2);
                    RECT n = {lc.left + 58, y, lc.right - 190, y + 28};
                    ui::drawText(dc, ex->name, n, app.fontNormal, ex->done ? theme::MUTED : theme::TEXT,
                                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    RECT dt = {lc.right - 180, y, lc.right - 24, y + 28};
                    ui::drawText(dc, describeExercise(PlanTree::sets(ex), PlanTree::reps(ex), PlanTree::durationSec(ex)) + "  |  " +
                                         str(app.planner.exerciseMinutes(ex)) + " min",
                                 dt, app.fontSmall, theme::MUTED, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                if ((int)d->children.size() > maxRows)
                    ui::drawLine(dc, "+ " + str((int)d->children.size() - maxRows) + " more (see the Weekly planner)", lc.left + 24,
                                 362 + maxRows * 40, app.fontCaption, theme::MUTED);
            }
        }

        // ---- right card: upcoming workouts (queue) + week progress ----
        RECT rc = {CX + 580, 284, RIGHT, 664};
        ui::card(dc, rc);
        ui::drawLine(dc, "Upcoming workouts", rc.left + 20, 294, app.fontBold, theme::TEXT);
        ui::drawLine(dc, m3::plural((int)app.planner.queue.size(), "workout", "workouts") + " in the queue", rc.left + 20, 318,
                     app.fontCaption, theme::MUTED);
        if (app.planner.queue.empty()) {
            RECT b = {rc.left + 20, 360, rc.right - 20, 520};
            ui::drawWrapped(dc, w ? "All caught up! There are no pending workouts in the next 7 days."
                                  : "Create a weekly plan to see your upcoming workouts here.",
                            b, app.fontNormal, theme::MUTED);
        }
        for (int i = 0; i < 4; ++i) {
            Upcoming u;
            if (!app.planner.queue.at(i, u)) break;
            int y = 346 + i * 56;
            RECT row = {rc.left + 16, y, rc.right - 16, y + 50};
            ui::fillRound(dc, row, 20, i == 0 ? theme::LIME : theme::PALE, i == 0 ? theme::LIME_DARK : theme::PALE, i == 0 ? 2 : 1);
            RECT lb = {row.left + 14, y + 4, row.right - 70, y + 26};
            ui::drawText(dc, u.label + "  -  " + dayName(u.dayIndex), lb, app.fontBold, theme::TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            ui::drawLine(dc, m3::plural(u.pending, "exercise", "exercises") + " to do  |  about " + str(u.minutes) + " min",
                         row.left + 14, y + 28, app.fontCaption, theme::MUTED);
            if (i == 0) {
                RECT tag = {row.right - 62, y + 12, row.right - 12, y + 36};
                ui::fillRound(dc, tag, 24, theme::HEADER, theme::HEADER);
                ui::drawText(dc, "NEXT", tag, app.fontCaption, theme::LIME, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }
        if ((int)app.planner.queue.size() > 4)
            ui::drawLine(dc, "+ " + str((int)app.planner.queue.size() - 4) + " more later this week", rc.left + 20, 346 + 4 * 56 + 2,
                         app.fontCaption, theme::MUTED);

        if (w) {
            WeekStats ws = app.planner.weekStats(w);
            ui::drawLine(dc, "Week progress  " + str(ws.done) + " / " + str(ws.exercises) + " exercises", rc.left + 20, 580, app.fontSmall, theme::MUTED);
            m3::drawBar(dc, rc.left + 20, 600, 258, 8, ws.exercises ? (double)ws.done / ws.exercises : 0);
        }
    }

private:
    void sync_() {
        PlanNode* w = week_();
        for (int i = 0; i < 7; ++i) {
            std::string label = std::string(dayName(i)).substr(0, 3);
            SetWindowTextA(chip_[i], label.c_str());
            ui::setSelected(chip_[i], i == app.plannerDay);
        }
        PlanNode* d = day_();
        bool pending = d && !d->rest && app.planner.dayStats(d).done < app.planner.dayStats(d).exercises;
        EnableWindow(editDay_, w != nullptr);
        EnableWindow(dayDone_, pending);
        EnableWindow(completeNext_, !app.planner.queue.empty());
        EnableWindow(reset_, w != nullptr);
    }
};

}  // namespace ft
