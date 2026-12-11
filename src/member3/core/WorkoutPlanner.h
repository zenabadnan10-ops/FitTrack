// WorkoutPlanner.h - weekly planning logic on top of the General Tree and the Queue (Member 3)
//
//   tree   : Health and Fitness Plan > Weekly plans > Days > Exercises > Sets / Reps / Duration
//   queue  : upcoming workouts in chronological order (front = next workout)
#pragma once
#include <ctime>
#include <string>
#include <vector>
#include "PlanTree.h"
#include "Queue.h"

namespace ft {

struct DayStats {
    int exercises = 0;
    int done = 0;
    int minutes = 0;         // planned minutes for the whole day
    int pendingMinutes = 0;  // minutes still to do
};

struct WeekStats {
    int workoutDays = 0;
    int restDays = 0;
    int exercises = 0;
    int done = 0;
    int minutes = 0;
};

// One entry of the upcoming-workouts queue
struct Upcoming {
    PlanNode* day = nullptr;
    int dayIndex = 0;        // 0 = Monday
    int offset = 0;          // days from today (0 = today)
    std::string label;       // "Today", "Tomorrow", "Fri 11 Dec"
    int pending = 0;         // exercises still to do
    int minutes = 0;         // minutes still to do
};

class WorkoutPlanner {
public:
    PlanTree tree;
    Queue<Upcoming> queue;

    void reset();  // forget everything (used when another user logs in)

    // ---- weeks ----
    std::vector<PlanNode*>& weeks() { return tree.root()->children; }
    PlanNode* activeWeek();
    void setActiveWeek(PlanNode* week);
    int activeIndex();    // -1 when there is no week
    int weekCount() const { return (int)tree.root()->children.size(); }
    std::string nextWeekName() const;
    PlanNode* newWeek(const std::string& name);  // empty week (7 workout days, no exercises)
    // trainingDays[i] = true -> that day receives every exercise text, other days become rest days
    PlanNode* newWeekFromPlan(const std::string& name, const std::vector<std::string>& exerciseTexts, const bool trainingDays[7]);
    bool deleteWeek(PlanNode* week);

    // ---- days / exercises ----
    int setRestDay(PlanNode* day, bool rest);  // resting clears the exercises; returns how many were removed
    PlanNode* addExercise(PlanNode* day, const std::string& name, int sets, int reps, int durationSec);
    bool updateExercise(PlanNode* ex, const std::string& name, int sets, int reps, int durationSec);
    bool removeExercise(PlanNode* ex);

    // ---- completion ----
    void setDone(PlanNode* ex, bool done);
    int markDayDone(PlanNode* day);  // returns how many exercises were newly completed
    void resetWeek(PlanNode* week);  // everything back to "pending"

    // ---- statistics ----
    static int estimateMinutes(int sets, int reps, int durationSec);
    int exerciseMinutes(const PlanNode* ex) const;
    DayStats dayStats(const PlanNode* day) const;
    WeekStats weekStats(const PlanNode* week) const;

    // ---- upcoming workouts (Queue) ----
    static int todayIndex(std::time_t now);  // 0 = Monday
    // Rebuilds the queue for the next 7 days starting at `now` (0 = current time).
    void rebuildQueue(std::time_t now = 0);
    // Dequeues the next workout and marks all of its exercises done. false when the queue is empty.
    bool completeNext(Upcoming* completed = nullptr);

private:
    PlanNode* active_ = nullptr;
    std::time_t lastNow_ = 0;
    void validateActive();
};

}  // namespace ft
