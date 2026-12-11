#include "PlanStorage.h"
#include <cstdlib>
#include <fstream>
#include "../../member1/core/Models.h"  // toLower()

namespace ft {
namespace planstore {

static std::string g_dir;

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

static std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == d) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

static std::string clean(std::string s) {  // '|' is the field separator
    for (char& c : s) if (c == '|' || c == '\n' || c == '\r') c = '/';
    return s;
}

static std::string fileFor(const std::string& user) {
    return g_dir + "/users/" + toLower(trim(user)) + "_weekplan.txt";
}

void init(const std::string& dataDir) { g_dir = dataDir; }
std::string dataDir() { return g_dir; }

bool savePlan(const std::string& user, WorkoutPlanner& planner) {
    if (trim(user).empty()) return false;
    std::ofstream out(fileFor(user).c_str());
    if (!out) return false;
    out << "# FitTrack weekly plan\n";
    out << "ACTIVE|" << planner.activeIndex() << "\n";
    for (const PlanNode* week : planner.tree.root()->children) {
        out << "W|" << clean(week->name) << "\n";
        for (size_t d = 0; d < week->children.size(); ++d) {
            const PlanNode* day = week->children[d];
            out << "D|" << d << "|" << (day->rest ? 1 : 0) << "\n";
            for (const PlanNode* ex : day->children) {
                out << "E|" << clean(ex->name) << "|" << PlanTree::sets(ex) << "|" << PlanTree::reps(ex) << "|"
                    << PlanTree::durationSec(ex) << "|" << (ex->done ? 1 : 0) << "\n";
            }
        }
    }
    return true;
}

bool loadPlan(const std::string& user, WorkoutPlanner& planner) {
    planner.reset();
    if (trim(user).empty()) return false;
    std::ifstream in(fileFor(user).c_str());
    if (!in) return false;

    PlanNode* week = nullptr;
    PlanNode* day = nullptr;
    int active = 0;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f = split(line, '|');
        if (f[0] == "ACTIVE" && f.size() >= 2) {
            active = std::atoi(f[1].c_str());
        } else if (f[0] == "W" && f.size() >= 2) {
            week = planner.tree.addWeek(f[1]);  // creates the 7 days
            day = nullptr;
        } else if (f[0] == "D" && f.size() >= 3 && week) {
            day = planner.tree.dayOf(week, std::atoi(f[1].c_str()));
            if (day) day->rest = (f[2] == "1");
        } else if (f[0] == "E" && f.size() >= 6 && day) {
            PlanNode* ex = planner.tree.addExercise(day, f[1], std::atoi(f[2].c_str()), std::atoi(f[3].c_str()),
                                                    std::atoi(f[4].c_str()));
            if (ex) ex->done = (f[5] == "1");
        }
    }
    if (active >= 0 && active < planner.weekCount()) planner.setActiveWeek(planner.weeks()[active]);
    planner.rebuildQueue();
    return true;
}

}  // namespace planstore
}  // namespace ft
