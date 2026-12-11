// ExerciseParser.h - turns template text such as "Bodyweight squats 3x12" into sets / reps / duration.
// Handles: "NxM", "NxM sec|min", "N min|sec", "N to failure", "N rounds"; otherwise 3 x 10.
#pragma once
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>

namespace ft {

struct ParsedExercise {
    std::string name;
    int sets = 3;
    int reps = 10;
    int durationSec = 0;
};

namespace detail {

inline std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (std::isspace((unsigned char)c)) { if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
        else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

inline std::string join(const std::vector<std::string>& w, size_t from, size_t to) {  // [from, to)
    std::string out;
    for (size_t i = from; i < to && i < w.size(); ++i) {
        if (!out.empty()) out += " ";
        out += w[i];
    }
    return out;
}

inline bool allDigits(const std::string& s) {
    if (s.empty() || s.size() > 5) return false;
    for (char c : s) if (!std::isdigit((unsigned char)c)) return false;
    return true;
}

inline std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// "3x12" -> a=3, b=12
inline bool setsByReps(const std::string& tok, int& a, int& b) {
    size_t x = tok.find_first_of("xX");
    if (x == std::string::npos || x == 0 || x + 1 >= tok.size()) return false;
    std::string l = tok.substr(0, x), r = tok.substr(x + 1);
    if (!allDigits(l) || !allDigits(r)) return false;
    a = std::atoi(l.c_str());
    b = std::atoi(r.c_str());
    return true;
}

inline int unitSeconds(const std::string& unit) {  // 0 = not a time unit
    std::string u = lower(unit);
    if (u == "sec" || u == "secs" || u == "second" || u == "seconds") return 1;
    if (u == "min" || u == "mins" || u == "minute" || u == "minutes") return 60;
    return 0;
}

}  // namespace detail

inline ParsedExercise parseExercise(const std::string& text) {
    using namespace detail;
    ParsedExercise p;
    std::vector<std::string> w = words(text);
    std::string whole = join(w, 0, w.size());
    p.name = whole;
    int a = 0, b = 0;

    for (size_t i = 0; i < w.size(); ++i) {
        // "3x12", "4x30 sec", "3x1 min"
        if (setsByReps(w[i], a, b)) {
            size_t end = i + 1;
            int unit = (i + 1 < w.size()) ? unitSeconds(w[i + 1]) : 0;
            p.sets = a;
            if (unit > 0) { p.reps = 0; p.durationSec = b * unit; end = i + 2; }
            else { p.reps = b; p.durationSec = 0; }
            std::string name = join(w, 0, i);
            std::string tail = join(w, end, w.size());
            if (!tail.empty()) name += (name.empty() ? "" : " ") + tail;
            if (!name.empty()) p.name = name;
            return p;
        }
    }
    for (size_t i = 0; i + 1 < w.size(); ++i) {
        if (!allDigits(w[i])) continue;
        int unit = unitSeconds(w[i + 1]);
        std::string next = lower(w[i + 1]);
        if (unit > 0) {  // "20 min", "Rest 20 sec between rounds"
            p.sets = 1; p.reps = 0; p.durationSec = std::atoi(w[i].c_str()) * unit;
            std::string name = join(w, 0, i), tail = join(w, i + 2, w.size());
            if (!tail.empty()) name += (name.empty() ? "" : " ") + tail;
            if (!name.empty()) p.name = name;
            return p;
        }
        if (next == "to" && i + 2 < w.size() && lower(w[i + 2]) == "failure") {  // "Pull-ups 4 to failure"
            p.sets = std::atoi(w[i].c_str()); p.reps = 0; p.durationSec = 0;
            std::string name = join(w, 0, i);
            p.name = (name.empty() ? whole : name) + " (to failure)";
            return p;
        }
        if (next == "rounds" || next == "round") {  // "Full body strength circuit 3 rounds"
            p.sets = std::atoi(w[i].c_str()); p.reps = 0; p.durationSec = 0;
            std::string name = join(w, 0, i);
            if (!name.empty()) p.name = name;
            return p;
        }
    }
    return p;  // no numbers found: whole text is the name, 3 x 10
}

}  // namespace ft
