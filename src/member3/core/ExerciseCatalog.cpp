#include "ExerciseCatalog.h"
#include <cstdlib>
#include <fstream>
#include "ExerciseParser.h"
#include "PlanTree.h"

namespace ft {

static std::string trimStr(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

bool ExerciseCatalog::add(const CatalogEntry& e) {
    if (trimStr(e.name).empty() || find(e.name)) return false;
    items_.push_back(e);
    return true;
}

bool ExerciseCatalog::loadFile(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = trimStr(line);
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        std::string cur;
        for (char c : line) { if (c == '|') { f.push_back(cur); cur.clear(); } else cur += c; }
        f.push_back(cur);
        if (f.size() < 5) continue;
        CatalogEntry e;
        e.category = trimStr(f[0]);
        e.name = trimStr(f[1]);
        e.sets = std::atoi(f[2].c_str());
        e.reps = std::atoi(f[3].c_str());
        e.durationSec = std::atoi(f[4].c_str());
        if (e.sets < 1) e.sets = 1;
        if (e.category.empty()) e.category = "Other";
        add(e);
    }
    return true;
}

void ExerciseCatalog::addFromTemplates(const std::map<std::string, WorkoutTemplate>& templates) {
    for (const auto& kv : templates) {
        for (const std::string& text : kv.second.exercises) {
            ParsedExercise p = parseExercise(text);
            CatalogEntry e;
            e.category = "From my plans";
            e.name = p.name; e.sets = p.sets; e.reps = p.reps; e.durationSec = p.durationSec;
            add(e);
        }
    }
}

std::vector<std::string> ExerciseCatalog::categories() const {
    std::vector<std::string> out;
    for (const CatalogEntry& e : items_) {
        bool seen = false;
        for (const std::string& c : out) if (c == e.category) { seen = true; break; }
        if (!seen) out.push_back(e.category);
    }
    return out;
}

std::vector<int> ExerciseCatalog::indicesIn(const std::string& category) const {
    std::vector<int> out;
    for (size_t i = 0; i < items_.size(); ++i)
        if (category.empty() || items_[i].category == category) out.push_back((int)i);
    return out;
}

const CatalogEntry* ExerciseCatalog::find(const std::string& name) const {
    std::string key = toLower(trimStr(name));
    for (const CatalogEntry& e : items_) if (toLower(e.name) == key) return &e;
    return nullptr;
}

std::vector<int> ExerciseCatalog::setsOptions() {
    std::vector<int> v;
    for (int i = 1; i <= 10; ++i) v.push_back(i);
    return v;
}

std::vector<int> ExerciseCatalog::repsOptions() {
    static const int r[] = {0, 5, 6, 8, 10, 12, 15, 20, 25, 30};
    return std::vector<int>(r, r + sizeof r / sizeof r[0]);
}

std::vector<int> ExerciseCatalog::durationOptions() {
    static const int d[] = {0, 10, 15, 20, 30, 45, 60, 90, 120, 180, 300, 600, 900, 1200, 1500, 1800, 2700, 3600};
    return std::vector<int>(d, d + sizeof d / sizeof d[0]);
}

std::string ExerciseCatalog::numberLabel(int v) { return v == 0 ? "None" : str(v); }
std::string ExerciseCatalog::durationLabel(int s) { return s <= 0 ? "None" : formatDuration(s); }

}  // namespace ft
