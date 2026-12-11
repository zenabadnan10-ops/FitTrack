// ExerciseCatalog.h - the list of exercises offered in the planner drop-downs (Member 3)
//
// Sources: data/planner_exercises.txt (Category|Name|sets|reps|duration seconds) and every exercise that
// appears in data/workout_templates.txt (category "From my plans"), so a recommended plan can always be edited.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "../../member1/core/Models.h"

namespace ft {

struct CatalogEntry {
    std::string category, name;
    int sets = 3, reps = 10, durationSec = 0;  // sensible defaults when the exercise is picked
};

class ExerciseCatalog {
    std::vector<CatalogEntry> items_;

public:
    void clear() { items_.clear(); }
    bool add(const CatalogEntry& e);                    // false for empty / duplicate names (case-insensitive)
    bool loadFile(const std::string& path);             // false if the file cannot be opened
    void addFromTemplates(const std::map<std::string, WorkoutTemplate>& templates);

    const std::vector<CatalogEntry>& items() const { return items_; }
    std::vector<std::string> categories() const;        // distinct, in file order
    std::vector<int> indicesIn(const std::string& category) const;  // "" = every exercise
    const CatalogEntry* find(const std::string& name) const;        // case-insensitive

    // choices offered for the number drop-downs
    static std::vector<int> setsOptions();
    static std::vector<int> repsOptions();      // 0 = not used
    static std::vector<int> durationOptions();  // seconds, 0 = not used
    static std::string numberLabel(int v);          // "3", or "None" for 0
    static std::string durationLabel(int seconds);  // "30 sec", "5 min", or "None" for 0
};

}  // namespace ft
