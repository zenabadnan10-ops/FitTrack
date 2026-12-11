// PlanTree.h - General Tree (any number of children per node), built from scratch (Member 3)
//
//   Health and Fitness Plan            NT_PLAN      (root)
//     Weekly Plan                      NT_WEEK      (several weeks are supported)
//       Day                            NT_DAY       (always 7 per week: Monday .. Sunday)
//         Exercise                     NT_EXERCISE
//           Sets                       NT_SETS      (leaf, value = number of sets)
//           Repetitions                NT_REPS      (leaf, value = repetitions, 0 = not used)
//           Duration                   NT_DURATION  (leaf, value = seconds, 0 = not used)
//
// Every node knows its parent and owns a list of children. Deleting a node deletes its whole
// subtree (post-order, children first) so no memory is leaked.
#pragma once
#include <string>
#include <vector>
#include "Queue.h"

namespace ft {

enum NodeType { NT_PLAN = 0, NT_WEEK, NT_DAY, NT_EXERCISE, NT_SETS, NT_REPS, NT_DURATION };

const char* nodeTypeName(NodeType t);

struct PlanNode {
    int id = 0;                    // unique, never reused while the tree is alive
    NodeType type = NT_PLAN;
    std::string name;
    int value = 0;                 // Sets / Repetitions / Duration leaves only
    bool done = false;             // Exercise: completed?
    bool rest = false;             // Day: rest day?
    PlanNode* parent = nullptr;
    std::vector<PlanNode*> children;
};

class PlanTree {
public:
    PlanTree();
    ~PlanTree();
    PlanTree(const PlanTree&) = delete;
    PlanTree& operator=(const PlanTree&) = delete;

    PlanNode* root() const { return root_; }
    void clear();  // delete everything below the root

    // ---- insertion ----
    // Generic insert. The child type must fit the parent (Plan>Week>Day>Exercise>Sets/Reps/Duration).
    // position = -1 appends, otherwise the child is inserted before that index.
    // Returns nullptr when the hierarchy rules are violated.
    PlanNode* insertChild(PlanNode* parent, NodeType type, const std::string& name, int value = 0, int position = -1);
    PlanNode* addWeek(const std::string& name);  // creates the week and its 7 days
    PlanNode* addExercise(PlanNode* day, const std::string& name, int sets, int reps, int durationSec);

    // ---- deletion (whole subtree) ----
    int removeNode(PlanNode* n);       // returns how many nodes were freed (0 = refused)
    int clearChildren(PlanNode* n);    // removes all children, keeps n itself

    // ---- searching ----
    PlanNode* findById(int id) const;
    // case-insensitive substring search in pre-order; `visited` = how many nodes were examined
    std::vector<PlanNode*> findByName(const std::string& text, int* visited = nullptr) const;
    std::vector<PlanNode*> findByType(NodeType type) const;

    // ---- updating ----
    bool rename(PlanNode* n, const std::string& name);
    bool setValue(PlanNode* leaf, int value);  // Sets / Repetitions / Duration leaves
    bool updateExercise(PlanNode* ex, const std::string& name, int sets, int reps, int durationSec);

    // ---- reading helpers ----
    PlanNode* dayOf(const PlanNode* week, int index) const;  // 0 = Monday
    static PlanNode* leaf(const PlanNode* exercise, NodeType type);
    static int sets(const PlanNode* exercise);
    static int reps(const PlanNode* exercise);
    static int durationSec(const PlanNode* exercise);

    // ---- recursive traversals (start = nullptr means the whole tree) ----
    std::vector<PlanNode*> preorder(PlanNode* start = nullptr) const;    // node, then children
    std::vector<PlanNode*> postorder(PlanNode* start = nullptr) const;   // children, then node
    std::vector<PlanNode*> levelOrder(PlanNode* start = nullptr) const;  // breadth-first (uses Queue)

    int countNodes(const PlanNode* start = nullptr) const;
    int height(const PlanNode* start = nullptr) const;   // a single node has height 1
    int depthOf(const PlanNode* n) const;                // root has depth 0
    std::string pathOf(const PlanNode* n) const;         // "Health and Fitness Plan > Week 1 > Monday"

    // Whole hierarchy as indented text lines
    std::vector<std::string> describe() const;

private:
    PlanNode* root_;
    int nextId_ = 1;

    PlanNode* makeNode(NodeType type, const std::string& name, int value);
    int destroy(PlanNode* n);  // post-order delete, returns node count
    void preorderRec(PlanNode* n, std::vector<PlanNode*>& out) const;
    void postorderRec(PlanNode* n, std::vector<PlanNode*>& out) const;
    void describeRec(const PlanNode* n, int depth, std::vector<std::string>& out) const;
};

// "3 x 12", "3 x 30 sec", "20 min", "4 sets"
std::string formatDuration(int seconds);
std::string describeExercise(int sets, int reps, int durationSec);

}  // namespace ft
