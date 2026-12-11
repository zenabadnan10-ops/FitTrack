#include "PlanTree.h"
#include "../../member1/core/Models.h"  // str(), dayName(), toLower() (header-only helpers)

namespace ft {

const char* nodeTypeName(NodeType t) {
    switch (t) {
    case NT_PLAN: return "Plan";
    case NT_WEEK: return "Weekly plan";
    case NT_DAY: return "Day";
    case NT_EXERCISE: return "Exercise";
    case NT_SETS: return "Sets";
    case NT_REPS: return "Repetitions";
    case NT_DURATION: return "Duration";
    }
    return "?";
}

std::string formatDuration(int s) {
    if (s <= 0) return "";
    if (s < 60) return str(s) + " sec";
    int m = s / 60, r = s % 60;
    return r == 0 ? str(m) + " min" : str(m) + " min " + str(r) + " sec";
}

std::string describeExercise(int sets, int reps, int durationSec) {
    if (durationSec > 0) {
        if (sets <= 1) return formatDuration(durationSec);
        return str(sets) + " x " + formatDuration(durationSec);
    }
    if (reps > 0) return str(sets) + " x " + str(reps);
    return str(sets) + (sets == 1 ? " set" : " sets");
}

// ---------------------------------------------------------------- construction / destruction
PlanTree::PlanTree() : root_(nullptr) { root_ = makeNode(NT_PLAN, "Health and Fitness Plan", 0); }

PlanTree::~PlanTree() { destroy(root_); }

PlanNode* PlanTree::makeNode(NodeType type, const std::string& name, int value) {
    PlanNode* n = new PlanNode();
    n->id = nextId_++;
    n->type = type;
    n->name = name;
    n->value = value;
    return n;
}

// Post-order delete: every child subtree is freed before the node itself.
int PlanTree::destroy(PlanNode* n) {
    if (!n) return 0;
    int count = 1;
    for (PlanNode* c : n->children) count += destroy(c);
    delete n;
    return count;
}

void PlanTree::clear() { clearChildren(root_); }

// ---------------------------------------------------------------- insertion
static bool canContain(NodeType parent, NodeType child) {
    switch (parent) {
    case NT_PLAN: return child == NT_WEEK;
    case NT_WEEK: return child == NT_DAY;
    case NT_DAY: return child == NT_EXERCISE;
    case NT_EXERCISE: return child == NT_SETS || child == NT_REPS || child == NT_DURATION;
    default: return false;
    }
}

PlanNode* PlanTree::insertChild(PlanNode* parent, NodeType type, const std::string& name, int value, int position) {
    if (!parent || !canContain(parent->type, type)) return nullptr;
    // an exercise has exactly one Sets / Repetitions / Duration leaf, a week has at most 7 days
    if (parent->type == NT_EXERCISE) {
        for (const PlanNode* c : parent->children) if (c->type == type) return nullptr;
    }
    if (parent->type == NT_WEEK && parent->children.size() >= 7) return nullptr;

    PlanNode* n = makeNode(type, name, value);
    n->parent = parent;
    int count = (int)parent->children.size();
    if (position < 0 || position >= count) parent->children.push_back(n);
    else parent->children.insert(parent->children.begin() + position, n);
    return n;
}

PlanNode* PlanTree::addWeek(const std::string& name) {
    PlanNode* week = insertChild(root_, NT_WEEK, name);
    if (!week) return nullptr;
    for (int i = 0; i < 7; ++i) insertChild(week, NT_DAY, dayName(i));
    return week;
}

PlanNode* PlanTree::addExercise(PlanNode* day, const std::string& name, int sets, int reps, int durationSec) {
    PlanNode* ex = insertChild(day, NT_EXERCISE, name);
    if (!ex) return nullptr;
    insertChild(ex, NT_SETS, "Sets", sets);
    insertChild(ex, NT_REPS, "Repetitions", reps);
    insertChild(ex, NT_DURATION, "Duration", durationSec);
    return ex;
}

// ---------------------------------------------------------------- deletion
int PlanTree::removeNode(PlanNode* n) {
    if (!n || n == root_ || !n->parent) return 0;
    std::vector<PlanNode*>& sib = n->parent->children;
    for (size_t i = 0; i < sib.size(); ++i) {
        if (sib[i] == n) { sib.erase(sib.begin() + i); break; }
    }
    return destroy(n);
}

int PlanTree::clearChildren(PlanNode* n) {
    if (!n) return 0;
    int count = 0;
    for (PlanNode* c : n->children) count += destroy(c);
    n->children.clear();
    return count;
}

// ---------------------------------------------------------------- searching
PlanNode* PlanTree::findById(int id) const {
    std::vector<PlanNode*> all = preorder();
    for (PlanNode* n : all) if (n->id == id) return n;
    return nullptr;
}

std::vector<PlanNode*> PlanTree::findByName(const std::string& text, int* visited) const {
    std::vector<PlanNode*> hits;
    std::string needle = toLower(text);
    std::vector<PlanNode*> all = preorder();
    if (visited) *visited = (int)all.size();
    if (needle.empty()) return hits;
    for (PlanNode* n : all) {
        std::string hay = toLower(n->name);
        if (n->type == NT_SETS || n->type == NT_REPS || n->type == NT_DURATION) hay += " " + str(n->value);
        if (hay.find(needle) != std::string::npos) hits.push_back(n);
    }
    return hits;
}

std::vector<PlanNode*> PlanTree::findByType(NodeType type) const {
    std::vector<PlanNode*> out;
    std::vector<PlanNode*> all = preorder();
    for (PlanNode* n : all) if (n->type == type) out.push_back(n);
    return out;
}

// ---------------------------------------------------------------- updating
bool PlanTree::rename(PlanNode* n, const std::string& name) {
    if (!n || name.empty()) return false;
    n->name = name;
    return true;
}

bool PlanTree::setValue(PlanNode* leafNode, int value) {
    if (!leafNode || value < 0) return false;
    if (leafNode->type != NT_SETS && leafNode->type != NT_REPS && leafNode->type != NT_DURATION) return false;
    leafNode->value = value;
    return true;
}

bool PlanTree::updateExercise(PlanNode* ex, const std::string& name, int sets, int reps, int durationSec) {
    if (!ex || ex->type != NT_EXERCISE || name.empty()) return false;
    ex->name = name;
    PlanNode* s = leaf(ex, NT_SETS);
    PlanNode* r = leaf(ex, NT_REPS);
    PlanNode* d = leaf(ex, NT_DURATION);
    if (s) s->value = sets;
    if (r) r->value = reps;
    if (d) d->value = durationSec;
    return true;
}

// ---------------------------------------------------------------- reading helpers
PlanNode* PlanTree::dayOf(const PlanNode* week, int index) const {
    if (!week || week->type != NT_WEEK || index < 0 || index >= (int)week->children.size()) return nullptr;
    return week->children[index];
}

PlanNode* PlanTree::leaf(const PlanNode* ex, NodeType type) {
    if (!ex) return nullptr;
    for (PlanNode* c : ex->children) if (c->type == type) return c;
    return nullptr;
}
int PlanTree::sets(const PlanNode* ex) { const PlanNode* l = leaf(ex, NT_SETS); return l ? l->value : 0; }
int PlanTree::reps(const PlanNode* ex) { const PlanNode* l = leaf(ex, NT_REPS); return l ? l->value : 0; }
int PlanTree::durationSec(const PlanNode* ex) { const PlanNode* l = leaf(ex, NT_DURATION); return l ? l->value : 0; }

// ---------------------------------------------------------------- traversals
void PlanTree::preorderRec(PlanNode* n, std::vector<PlanNode*>& out) const {
    out.push_back(n);
    for (PlanNode* c : n->children) preorderRec(c, out);
}

void PlanTree::postorderRec(PlanNode* n, std::vector<PlanNode*>& out) const {
    for (PlanNode* c : n->children) postorderRec(c, out);
    out.push_back(n);
}

std::vector<PlanNode*> PlanTree::preorder(PlanNode* start) const {
    std::vector<PlanNode*> out;
    preorderRec(start ? start : root_, out);
    return out;
}

std::vector<PlanNode*> PlanTree::postorder(PlanNode* start) const {
    std::vector<PlanNode*> out;
    postorderRec(start ? start : root_, out);
    return out;
}

std::vector<PlanNode*> PlanTree::levelOrder(PlanNode* start) const {
    std::vector<PlanNode*> out;
    Queue<PlanNode*> q;
    q.enqueue(start ? start : root_);
    PlanNode* cur = nullptr;
    while (q.dequeue(cur)) {
        out.push_back(cur);
        for (PlanNode* c : cur->children) q.enqueue(c);
    }
    return out;
}

int PlanTree::countNodes(const PlanNode* start) const {
    const PlanNode* n = start ? start : root_;
    int total = 1;
    for (const PlanNode* c : n->children) total += countNodes(c);
    return total;
}

int PlanTree::height(const PlanNode* start) const {
    const PlanNode* n = start ? start : root_;
    int best = 0;
    for (const PlanNode* c : n->children) {
        int h = height(c);
        if (h > best) best = h;
    }
    return best + 1;
}

int PlanTree::depthOf(const PlanNode* n) const {
    int d = 0;
    while (n && n->parent) { ++d; n = n->parent; }
    return d;
}

std::string PlanTree::pathOf(const PlanNode* n) const {
    std::vector<std::string> parts;
    for (; n; n = n->parent) parts.push_back(n->name);
    std::string out;
    for (size_t i = parts.size(); i-- > 0;) {
        out += parts[i];
        if (i > 0) out += " > ";
    }
    return out;
}

void PlanTree::describeRec(const PlanNode* n, int depth, std::vector<std::string>& out) const {
    std::string line(depth * 2, ' ');
    switch (n->type) {
    case NT_DAY: line += n->name + (n->rest ? "  (rest day)" : ""); break;
    case NT_EXERCISE: line += std::string(n->done ? "[x] " : "[ ] ") + n->name; break;
    case NT_SETS:
    case NT_REPS: line += n->name + ": " + str(n->value); break;
    case NT_DURATION: line += n->name + ": " + (n->value > 0 ? formatDuration(n->value) : std::string("0")); break;
    default: line += n->name; break;
    }
    out.push_back(line);
    for (const PlanNode* c : n->children) describeRec(c, depth + 1, out);
}

std::vector<std::string> PlanTree::describe() const {
    std::vector<std::string> out;
    describeRec(root_, 0, out);
    return out;
}

}  // namespace ft
