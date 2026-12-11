#include "WorkoutPlanner.h"
#include "ExerciseParser.h"
#include "../../member1/core/Models.h"  // str(), dayName()

namespace ft {

void WorkoutPlanner::reset() {
    queue.clear();
    active_ = nullptr;
    tree.clear();
}

// ---------------------------------------------------------------- weeks
void WorkoutPlanner::validateActive() {
    std::vector<PlanNode*>& w = weeks();
    for (PlanNode* n : w) if (n == active_) return;
    active_ = w.empty() ? nullptr : w[0];
}

PlanNode* WorkoutPlanner::activeWeek() { validateActive(); return active_; }

void WorkoutPlanner::setActiveWeek(PlanNode* week) {
    for (PlanNode* n : weeks()) if (n == week) { active_ = week; rebuildQueue(lastNow_); return; }
}

int WorkoutPlanner::activeIndex() {
    PlanNode* a = activeWeek();
    std::vector<PlanNode*>& w = weeks();
    for (size_t i = 0; i < w.size(); ++i) if (w[i] == a) return (int)i;
    return -1;
}

std::string WorkoutPlanner::nextWeekName() const { return "Week " + str(weekCount() + 1); }

PlanNode* WorkoutPlanner::newWeek(const std::string& name) {
    PlanNode* w = tree.addWeek(name);
    if (w) active_ = w;
    rebuildQueue(lastNow_);
    return w;
}

PlanNode* WorkoutPlanner::newWeekFromPlan(const std::string& name, const std::vector<std::string>& texts,
                                          const bool trainingDays[7]) {
    PlanNode* w = tree.addWeek(name);
    if (!w) return nullptr;
    for (int i = 0; i < 7; ++i) {
        PlanNode* day = tree.dayOf(w, i);
        if (!trainingDays[i]) { day->rest = true; continue; }
        for (const std::string& t : texts) {
            ParsedExercise p = parseExercise(t);
            tree.addExercise(day, p.name, p.sets, p.reps, p.durationSec);
        }
    }
    active_ = w;
    rebuildQueue(lastNow_);
    return w;
}

bool WorkoutPlanner::deleteWeek(PlanNode* week) {
    if (!week || week->type != NT_WEEK) return false;
    queue.clear();  // the queue points into the subtree that is about to be freed
    bool ok = tree.removeNode(week) > 0;
    validateActive();
    rebuildQueue(lastNow_);
    return ok;
}

// ---------------------------------------------------------------- days / exercises
int WorkoutPlanner::setRestDay(PlanNode* day, bool rest) {
    if (!day || day->type != NT_DAY) return 0;
    int removed = 0;
    if (rest) {
        queue.clear();
        removed = (int)day->children.size();
        tree.clearChildren(day);
    }
    day->rest = rest;
    rebuildQueue(lastNow_);
    return removed;
}

PlanNode* WorkoutPlanner::addExercise(PlanNode* day, const std::string& name, int sets, int reps, int durationSec) {
    if (!day || day->type != NT_DAY) return nullptr;
    PlanNode* ex = tree.addExercise(day, name, sets, reps, durationSec);
    if (ex) day->rest = false;  // adding an exercise turns a rest day into a workout day
    rebuildQueue(lastNow_);
    return ex;
}

bool WorkoutPlanner::updateExercise(PlanNode* ex, const std::string& name, int sets, int reps, int durationSec) {
    bool ok = tree.updateExercise(ex, name, sets, reps, durationSec);
    rebuildQueue(lastNow_);
    return ok;
}

bool WorkoutPlanner::removeExercise(PlanNode* ex) {
    if (!ex || ex->type != NT_EXERCISE) return false;
    queue.clear();
    bool ok = tree.removeNode(ex) > 0;
    rebuildQueue(lastNow_);
    return ok;
}

// ---------------------------------------------------------------- completion
void WorkoutPlanner::setDone(PlanNode* ex, bool done) {
    if (!ex || ex->type != NT_EXERCISE) return;
    ex->done = done;
    rebuildQueue(lastNow_);
}

int WorkoutPlanner::markDayDone(PlanNode* day) {
    if (!day || day->type != NT_DAY) return 0;
    int n = 0;
    for (PlanNode* ex : day->children) if (!ex->done) { ex->done = true; ++n; }
    rebuildQueue(lastNow_);
    return n;
}

void WorkoutPlanner::resetWeek(PlanNode* week) {
    if (!week) return;
    for (PlanNode* day : week->children)
        for (PlanNode* ex : day->children) ex->done = false;
    rebuildQueue(lastNow_);
}

// ---------------------------------------------------------------- statistics
// Rough estimate: timed work plus 30 s rest between sets, or ~3 s per rep plus 45 s rest per set.
int WorkoutPlanner::estimateMinutes(int sets, int reps, int durationSec) {
    if (sets < 1) sets = 1;
    int seconds;
    if (durationSec > 0) seconds = sets * durationSec + (sets > 1 ? sets * 30 : 0);
    else seconds = sets * (reps * 3 + 45);
    int m = (seconds + 59) / 60;
    return m < 1 ? 1 : m;
}

int WorkoutPlanner::exerciseMinutes(const PlanNode* ex) const {
    return estimateMinutes(PlanTree::sets(ex), PlanTree::reps(ex), PlanTree::durationSec(ex));
}

DayStats WorkoutPlanner::dayStats(const PlanNode* day) const {
    DayStats s;
    if (!day) return s;
    for (const PlanNode* ex : day->children) {
        int m = exerciseMinutes(ex);
        ++s.exercises;
        s.minutes += m;
        if (ex->done) ++s.done;
        else s.pendingMinutes += m;
    }
    return s;
}

WeekStats WorkoutPlanner::weekStats(const PlanNode* week) const {
    WeekStats w;
    if (!week) return w;
    for (const PlanNode* day : week->children) {
        if (day->rest) { ++w.restDays; continue; }
        DayStats d = dayStats(day);
        if (d.exercises > 0) ++w.workoutDays;
        w.exercises += d.exercises;
        w.done += d.done;
        w.minutes += d.minutes;
    }
    return w;
}

// ---------------------------------------------------------------- upcoming workouts (queue)
int WorkoutPlanner::todayIndex(std::time_t now) {
    std::tm t = *std::localtime(&now);
    return (t.tm_wday + 6) % 7;  // tm_wday: 0 = Sunday  ->  0 = Monday
}

static std::string labelFor(std::time_t now, int offset, int dayIndex) {
    if (offset == 0) return "Today";
    if (offset == 1) return "Tomorrow";
    std::tm t = *std::localtime(&now);
    t.tm_hour = 12; t.tm_min = 0; t.tm_sec = 0;  // noon: safe against daylight-saving shifts
    t.tm_mday += offset;
    std::mktime(&t);
    char month[16];
    std::strftime(month, sizeof month, "%b", &t);
    return std::string(dayName(dayIndex)).substr(0, 3) + " " + str(t.tm_mday) + " " + month;
}

void WorkoutPlanner::rebuildQueue(std::time_t now) {
    if (now == 0) now = std::time(nullptr);
    lastNow_ = now;
    queue.clear();
    PlanNode* week = activeWeek();
    if (!week) return;
    int today = todayIndex(now);
    for (int off = 0; off < 7; ++off) {  // chronological: today, tomorrow, ... +6 days
        int idx = (today + off) % 7;
        PlanNode* day = tree.dayOf(week, idx);
        if (!day || day->rest) continue;
        DayStats s = dayStats(day);
        int pending = s.exercises - s.done;
        if (pending <= 0) continue;
        Upcoming u;
        u.day = day;
        u.dayIndex = idx;
        u.offset = off;
        u.label = labelFor(now, off, idx);
        u.pending = pending;
        u.minutes = s.pendingMinutes;
        queue.enqueue(u);
    }
}

bool WorkoutPlanner::completeNext(Upcoming* completed) {
    Upcoming u;
    if (!queue.dequeue(u)) return false;
    if (completed) *completed = u;
    for (PlanNode* ex : u.day->children) ex->done = true;
    rebuildQueue(lastNow_);
    return true;
}

}  // namespace ft
