// PlanStorage.h - text-file persistence for weekly plans (Member 3)
//
// data/users/<user>_weekplan.txt
//   ACTIVE|<index of the active week>
//   W|<week name>
//   D|<day 0..6>|<rest 0/1>
//   E|<exercise name>|<sets>|<reps>|<duration seconds>|<done 0/1>
// A "D" line belongs to the last "W", an "E" line to the last "D" (the order IS the hierarchy).
#pragma once
#include <string>
#include "../core/WorkoutPlanner.h"

namespace ft {
namespace planstore {

void init(const std::string& dataDir);
std::string dataDir();                  // the folder given to init()  // same folder as Member 1's storage::init (the "data" folder)
bool savePlan(const std::string& user, WorkoutPlanner& planner);
bool loadPlan(const std::string& user, WorkoutPlanner& planner);  // false when the user has no saved plan yet

}  // namespace planstore
}  // namespace ft
