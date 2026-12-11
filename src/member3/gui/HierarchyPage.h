// HierarchyPage.h - Hierarchy Visualizer for the General Tree (Member 3)
// Shows the complete Plan > Week > Day > Exercise > Sets/Reps/Duration tree. Days (and any other node)
// can be expanded / collapsed, nodes can be selected, and insertion, searching, updating, deletion and
// the three traversals are demonstrated on the real tree.
#pragma once
#include <set>
#include "Common3.h"
#include "../core/ExerciseParser.h"  // fallback for exercises that are not in the catalog

namespace ft {

class HierarchyPage : public Page {
    enum { ROWS = 15 };
    HWND search_ = nullptr, choice_ = nullptr;
    HWND find_ = nullptr, clear_ = nullptr, insert_ = nullptr, update_ = nullptr, delete_ = nullptr;
    HWND expAll_ = nullptr, colAll_ = nullptr, up_ = nullptr, down_ = nullptr;
    HWND pre_ = nullptr, post_ = nullptr, level_ = nullptr;
    HWND row_[ROWS] = {};

    std::vector<std::pair<PlanNode*, int> > rows_;  // visible rows: node + depth
    std::set<int> expanded_, known_, hits_;         // node ids
    int selId_ = 0;                                 // selected node id (0 = none)
    int choiceFor_ = -1;                            // node id the choice drop-down was last filled for
    int choiceKind_ = 0;                            // 0 none, 1 exercise, 2 sets, 3 reps, 4 duration
    std::vector<std::string> choiceNames_;          // exercise names offered (kind 1)
    std::vector<int> choiceVals_;                   // numbers offered (kinds 2-4)
    int scroll_ = 0;
    int travMode_ = 0;                              // 0 none, 1 pre, 2 post, 3 level
    std::string travTitle_, travText_;
    std::string msg_;
    bool msgError_ = false;

    PlanTree& tree_() { return app.planner.tree; }
    PlanNode* selected_() { return selId_ ? tree_().findById(selId_) : nullptr; }
    void say_(const std::string& m, bool err = false) { msg_ = m; msgError_ = err; }

    // Text shown for a node: left label, right detail.
    void label_(PlanNode* n, std::string& left, std::string& right) {
        right.clear();
        switch (n->type) {
        case NT_PLAN: left = n->name; right = m3::plural(app.planner.weekCount(), "week", "weeks"); break;
        case NT_WEEK: left = n->name; right = m3::plural(app.planner.weekStats(n).exercises, "exercise", "exercises"); break;
        case NT_DAY:
            left = n->name;
            right = n->rest ? "Rest day" : m3::plural((int)n->children.size(), "exercise", "exercises");
            break;
        case NT_EXERCISE:
            left = n->name;
            right = describeExercise(PlanTree::sets(n), PlanTree::reps(n), PlanTree::durationSec(n));
            break;
        case NT_SETS: left = "Sets: " + str(n->value); break;
        case NT_REPS: left = "Repetitions: " + (n->value > 0 ? str(n->value) : std::string("-")); break;
        case NT_DURATION: left = "Duration: " + (n->value > 0 ? formatDuration(n->value) : std::string("-")); break;
        }
    }

public:
    using Page::Page;

    void create() override {
        using namespace layout;
        HWND p = app.hwnd;
        for (int i = 0; i < ROWS; ++i)
            row_[i] = add(ui::button(p, ID_HI_ROW0 + i, "", CX + 16, 140 + i * 29, 558, 26, app.fontSmall, ui::BTN_ROW));
        expAll_ = add(ui::button(p, ID_HI_EXPALL, "Expand all", CX + 16, 628, 112, 34, app.fontSmall, ui::BTN_SECONDARY));
        colAll_ = add(ui::button(p, ID_HI_COLALL, "Collapse all", CX + 136, 628, 124, 34, app.fontSmall, ui::BTN_SECONDARY));
        up_ = add(ui::button(p, ID_HI_UP, "Up", CX + 404, 628, 80, 34, app.fontSmall, ui::BTN_SECONDARY));
        down_ = add(ui::button(p, ID_HI_DOWN, "Down", CX + 492, 628, 82, 34, app.fontSmall, ui::BTN_SECONDARY));

        int x = CX + 630;
        search_ = add(m3::editBox(p, ID_HI_SEARCH_EDIT, x, 134, 228, app.fontNormal));
        find_ = add(ui::button(p, ID_HI_FIND, "Find", x, 180, 110, 34, app.fontBold, ui::BTN_PRIMARY));
        clear_ = add(ui::button(p, ID_HI_CLEAR, "Clear", x + 118, 180, 110, 34, app.fontBold, ui::BTN_SECONDARY));
        choice_ = add(m3::combo(p, ID_HI_CHOICE, x, 370, 228, 300, app.fontNormal));
        insert_ = add(ui::button(p, ID_HI_INSERT, "Insert exercise into day", x, 414, 228, 34, app.fontSmall, ui::BTN_PRIMARY));
        update_ = add(ui::button(p, ID_HI_UPDATE, "Update selected node", x, 454, 228, 34, app.fontSmall, ui::BTN_SECONDARY));
        delete_ = add(ui::button(p, ID_HI_DELETE, "Delete selected subtree", x, 494, 228, 34, app.fontSmall, ui::BTN_SECONDARY));
        pre_ = add(ui::button(p, ID_HI_PRE, "Preorder", x, 560, 72, 28, app.fontCaption, ui::BTN_CHIP));
        post_ = add(ui::button(p, ID_HI_POST, "Postorder", x + 78, 560, 72, 28, app.fontCaption, ui::BTN_CHIP));
        level_ = add(ui::button(p, ID_HI_LEVEL, "Level", x + 156, 560, 72, 28, app.fontCaption, ui::BTN_CHIP));
    }

    void onEnter() override {
        m3::ensurePlanner(app);
        m3::ensureCatalog(app);
        msg_.clear();
        if (selId_ && !selected_()) selId_ = 0;
        choiceFor_ = -1;  // refill the drop-down
        hits_.clear();
        travMode_ = 0;
        travTitle_.clear();
        travText_.clear();
        sync_();
    }

    bool onCommand(int id) override {
        if (id >= ID_HI_ROW0 && id < ID_HI_ROW0 + ROWS) return clickRow_(scroll_ + (id - ID_HI_ROW0));
        if (id == ID_HI_CHOICE) return true;  // the choice is read when Insert / Update is pressed
        switch (id) {
        case ID_HI_EXPALL:
            for (PlanNode* n : tree_().preorder()) if (!n->children.empty()) expanded_.insert(n->id);
            say_("Expanded every node.");
            return refresh_();
        case ID_HI_COLALL:
            expanded_.clear();
            expanded_.insert(tree_().root()->id);  // keep the root open so the tree is not empty
            say_("Collapsed everything except the root.");
            return refresh_();
        case ID_HI_UP: --scroll_; return refresh_();
        case ID_HI_DOWN: ++scroll_; return refresh_();
        case ID_HI_FIND: return doFind_();
        case ID_HI_CLEAR:
            hits_.clear();
            SetWindowTextA(search_, "");
            say_("Search cleared.");
            return refresh_();
        case ID_HI_INSERT: return insert();
        case ID_HI_UPDATE: return update();
        case ID_HI_DELETE: return remove();
        case ID_HI_PRE: return traverse_(1);
        case ID_HI_POST: return traverse_(2);
        case ID_HI_LEVEL: return traverse_(3);
        }
        return false;
    }

    void onPaint(HDC dc, const RECT&) override {
        using namespace layout;
        PlanTree& t = tree_();
        ui::drawLine(dc, "Hierarchy visualizer", CX, 18, app.fontHeading, theme::TEXT);
        std::string sub;
        COLORREF subColor = theme::MUTED;
        if (!msg_.empty()) { sub = msg_; subColor = msgError_ ? theme::DANGER : theme::LIME_DARK; }
        else sub = "General tree: plan > weeks > days > exercises > sets, repetitions, duration.";
        RECT sr = {CX, 62, RIGHT, 90};
        ui::drawText(dc, sub, sr, app.fontNormal, subColor, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

        // ---- left card: the tree ----
        RECT lc = {CX, 96, CX + 590, 674};
        ui::card(dc, lc);
        ui::drawLine(dc, "Plan hierarchy", lc.left + 20, 108, app.fontBold, theme::TEXT);
        RECT st = {lc.left + 200, 110, lc.right - 20, 132};
        ui::drawText(dc, str(t.countNodes()) + " nodes  |  height " + str(t.height()), st, app.fontSmall, theme::MUTED,
                     DT_RIGHT | DT_SINGLELINE);
        int total = (int)rows_.size();
        int last = scroll_ + ROWS < total ? scroll_ + ROWS : total;
        ui::drawLine(dc, "Showing rows " + str(total ? scroll_ + 1 : 0) + "-" + str(last) + " of " + str(total), lc.left + 20, 584,
                     app.fontCaption, theme::MUTED);
        ui::drawLine(dc, "Click a node to select it; click it again to expand or collapse.", lc.left + 20, 602, app.fontCaption, theme::MUTED);

        // ---- right card: tools ----
        RECT rc = {CX + 610, 96, RIGHT, 674};
        ui::card(dc, rc);
        int x = CX + 630;
        ui::drawLine(dc, "Search", x, 108, app.fontBold, theme::TEXT);
        m3::drawEditFrame(dc, search_);
        RECT info = {x, 220, x + 228, 252};
        ui::drawWrapped(dc, searchInfo_, info, app.fontCaption, theme::MUTED);

        ui::drawLine(dc, "Selected node", x, 258, app.fontBold, theme::TEXT);
        PlanNode* sel = selected_();
        if (!sel) {
            ui::drawLine(dc, "None - click a row in the tree.", x, 282, app.fontSmall, theme::MUTED);
        } else {
            ui::drawLine(dc, std::string(nodeTypeName(sel->type)) + "  (depth " + str(t.depthOf(sel)) + ")", x, 280, app.fontSmall, theme::TEXT);
            std::string l, r;
            label_(sel, l, r);
            RECT nm = {x, 299, x + 228, 318};
            ui::drawText(dc, l, nm, app.fontSmall, theme::TEXT, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            ui::drawLine(dc, str((int)sel->children.size()) + " children  |  subtree " + str(t.countNodes(sel)) + " nodes", x, 318,
                         app.fontCaption, theme::MUTED);
        }
        const char* choiceLabel[5] = {"Choose (select a node first)", "Choose an exercise", "Choose the number of sets",
                                      "Choose the repetitions", "Choose the duration"};
        ui::drawLine(dc, choiceLabel[choiceKind_], x, 348, app.fontCaption, theme::MUTED);

        ui::drawLine(dc, "Traversal", x, 538, app.fontBold, theme::TEXT);
        RECT out = {x, 594, x + 228, 668};
        if (travMode_ == 0) {
            ui::drawWrapped(dc, "Choose an order to list the selected subtree (or the whole tree).", out, app.fontCaption, theme::MUTED);
        } else {
            ui::drawWrapped(dc, travTitle_ + ": " + travText_, out, app.fontCaption, theme::TEXT);
        }
    }

private:
    std::string searchInfo_;

    bool refresh_() {
        sync_();
        app.refresh();
        return true;
    }

    // ---------- building the visible rows ----------
    void addRows_(PlanNode* n, int depth) {
        if (!known_.count(n->id)) {  // first time we see a node: plan and weeks start open, days start closed
            known_.insert(n->id);
            if (n->type <= NT_WEEK) expanded_.insert(n->id);
        }
        rows_.push_back(std::make_pair(n, depth));
        if (!n->children.empty() && expanded_.count(n->id))
            for (PlanNode* c : n->children) addRows_(c, depth + 1);
    }

    void sync_() {
        rows_.clear();
        addRows_(tree_().root(), 0);
        int n = (int)rows_.size();
        int maxScroll = n > ROWS ? n - ROWS : 0;
        if (scroll_ > maxScroll) scroll_ = maxScroll;
        if (scroll_ < 0) scroll_ = 0;

        for (int i = 0; i < ROWS; ++i) {
            int idx = scroll_ + i;
            if (idx >= n) { ShowWindow(row_[i], SW_HIDE); continue; }
            PlanNode* node = rows_[idx].first;
            std::string l, r;
            label_(node, l, r);
            int flags = ui::ROW_TREE;
            if (!node->children.empty()) flags |= ui::ROW_EXPANDABLE;
            if (expanded_.count(node->id)) flags |= ui::ROW_EXPANDED;
            if (node->type == NT_EXERCISE && node->done) flags |= ui::ROW_DONE;
            if (hits_.count(node->id)) flags |= ui::ROW_HIT;
            if (node->type == NT_DAY && node->rest) flags |= ui::ROW_DIM;
            ui::setRow(row_[i], r.empty() ? l : l + "\t" + r, rows_[idx].second, flags);
            ui::setSelected(row_[i], node->id == selId_);
            ShowWindow(row_[i], SW_SHOW);
        }
        EnableWindow(up_, scroll_ > 0);
        EnableWindow(down_, scroll_ < maxScroll);

        PlanNode* sel = selected_();
        if (choiceFor_ != selId_) { fillChoice_(sel); choiceFor_ = selId_; }
        EnableWindow(choice_, choiceKind_ != 0);
        EnableWindow(insert_, sel != nullptr);
        EnableWindow(update_, sel != nullptr);
        EnableWindow(delete_, sel != nullptr);
        ui::setSelected(pre_, travMode_ == 1);
        ui::setSelected(post_, travMode_ == 2);
        ui::setSelected(level_, travMode_ == 3);
    }

    // The drop-down depends on what is selected: exercises (day / exercise) or a list of numbers (sets / reps / duration).
    void fillChoice_(PlanNode* sel) {
        m3::comboClear(choice_);
        choiceNames_.clear();
        choiceVals_.clear();
        choiceKind_ = 0;
        if (!sel) return;
        if (sel->type == NT_DAY || sel->type == NT_EXERCISE) {
            choiceKind_ = 1;
            for (const CatalogEntry& e : m3::catalog().items()) choiceNames_.push_back(e.name);
            int pick = -1;
            if (sel->type == NT_EXERCISE) {
                for (size_t i = 0; i < choiceNames_.size(); ++i) if (toLower(choiceNames_[i]) == toLower(sel->name)) pick = (int)i;
                if (pick < 0) { choiceNames_.push_back(sel->name); pick = (int)choiceNames_.size() - 1; }
            }
            for (const std::string& n : choiceNames_) m3::comboAdd(choice_, n);
            m3::comboSelect(choice_, pick);
        } else if (sel->type == NT_SETS) {
            choiceKind_ = 2;
            m3::comboFillNumbers(choice_, choiceVals_, ExerciseCatalog::setsOptions(), sel->value, ExerciseCatalog::numberLabel);
        } else if (sel->type == NT_REPS) {
            choiceKind_ = 3;
            m3::comboFillNumbers(choice_, choiceVals_, ExerciseCatalog::repsOptions(), sel->value, ExerciseCatalog::numberLabel);
        } else if (sel->type == NT_DURATION) {
            choiceKind_ = 4;
            m3::comboFillNumbers(choice_, choiceVals_, ExerciseCatalog::durationOptions(), sel->value, ExerciseCatalog::durationLabel);
        }
    }

    void ensureVisible_(int id) {
        sync_();
        for (int i = 0; i < (int)rows_.size(); ++i) {
            if (rows_[i].first->id != id) continue;
            if (i < scroll_) scroll_ = i;
            if (i >= scroll_ + ROWS) scroll_ = i - ROWS + 1;
            break;
        }
    }

    void expandAncestors_(PlanNode* n) {
        for (PlanNode* p = n ? n->parent : nullptr; p; p = p->parent) expanded_.insert(p->id);
    }

    // ---------- selection ----------
    bool clickRow_(int idx) {
        if (idx < 0 || idx >= (int)rows_.size()) return true;
        PlanNode* n = rows_[idx].first;
        if (n->id == selId_) {  // second click on the selected node: expand / collapse
            if (!n->children.empty()) {
                if (expanded_.count(n->id)) expanded_.erase(n->id);
                else expanded_.insert(n->id);
            }
        } else {
            selId_ = n->id;
        }
        msg_.clear();
        return refresh_();
    }

    // ---------- demonstrations ----------
    bool doFind_() {
        std::string text = m3::trimmed(ui::text(search_));
        if (text.empty()) { say_("Type a name to search for.", true); return refresh_(); }
        int visited = 0;
        std::vector<PlanNode*> hits = tree_().findByName(text, &visited);
        hits_.clear();
        for (PlanNode* h : hits) { hits_.insert(h->id); expandAncestors_(h); }
        if (hits.empty()) {
            searchInfo_ = "No match. " + str(visited) + " nodes visited.";
            say_("\"" + text + "\" was not found.", true);
        } else {
            searchInfo_ = m3::plural((int)hits.size(), "match", "matches") + " found, " + str(visited) + " nodes visited (pre-order).";
            selId_ = hits[0]->id;
            say_("Found " + m3::plural((int)hits.size(), "match", "matches") + " for \"" + text + "\" - highlighted in green.");
            ensureVisible_(selId_);
        }
        return refresh_();
    }

    bool insert() {
        PlanNode* sel = selected_();
        if (!sel) { say_("Select a day (or an exercise inside a day) first.", true); return refresh_(); }
        PlanNode* day = sel;
        if (sel->type == NT_EXERCISE) day = sel->parent;
        else if (sel->type == NT_SETS || sel->type == NT_REPS || sel->type == NT_DURATION) day = sel->parent ? sel->parent->parent : nullptr;
        if (!day || day->type != NT_DAY) { say_("Exercises are inserted into a day - select a day first.", true); return refresh_(); }
        int ci = m3::comboIndex(choice_);
        if (choiceKind_ != 1 || ci < 0 || ci >= (int)choiceNames_.size()) {
            say_("Choose an exercise in the drop-down first.", true);
            return refresh_();
        }
        const CatalogEntry* e = m3::catalog().find(choiceNames_[ci]);
        ParsedExercise p = parseExercise(choiceNames_[ci]);  // used only if the exercise is not in the catalog
        std::string name = e ? e->name : p.name;
        int sets = e ? e->sets : p.sets, reps = e ? e->reps : p.reps, dur = e ? e->durationSec : p.durationSec;
        PlanNode* ex = app.planner.addExercise(day, name, sets, reps, dur);
        if (!ex) { say_("Could not insert the exercise.", true); return refresh_(); }
        expanded_.insert(day->id);
        expandAncestors_(day);
        selId_ = ex->id;
        m3::savePlanner(app);
        say_("Inserted \"" + ex->name + "\" under " + day->name + " - the tree now has " + str(tree_().countNodes()) + " nodes.");
        ensureVisible_(ex->id);
        return refresh_();
    }

    bool update() {
        PlanNode* sel = selected_();
        if (!sel) { say_("Select a node first.", true); return refresh_(); }
        if (sel->type == NT_DAY || sel->type == NT_PLAN || sel->type == NT_WEEK) {
            say_("Select an exercise or one of its Sets / Repetitions / Duration nodes to update it.", true);
            return refresh_();
        }
        int ci = m3::comboIndex(choice_);
        if (ci < 0) { say_("Choose a value in the drop-down first.", true); return refresh_(); }
        if (choiceKind_ == 1 && ci < (int)choiceNames_.size()) {
            tree_().rename(sel, choiceNames_[ci]);
            say_("Changed the exercise to \"" + choiceNames_[ci] + "\" (its sets, reps and duration are kept).");
        } else if (choiceKind_ >= 2 && ci < (int)choiceVals_.size()) {
            int v = choiceVals_[ci];
            tree_().setValue(sel, v);
            say_(std::string("Updated ") + nodeTypeName(sel->type) + " to " + (v ? str(v) : std::string("None")) + ".");
        } else {
            return refresh_();
        }
        app.planner.rebuildQueue();
        m3::savePlanner(app);
        return refresh_();
    }

    bool remove() {
        PlanNode* sel = selected_();
        if (!sel) { say_("Select a node first.", true); return refresh_(); }
        if (sel->type != NT_WEEK && sel->type != NT_EXERCISE) {
            say_("You can delete weeks and exercises. (Days and Sets / Reps / Duration are part of their parent.)", true);
            return refresh_();
        }
        int count = tree_().countNodes(sel);
        std::string q = "Delete \"" + sel->name + "\" and its whole subtree (" + m3::plural(count, "node", "nodes") + ")?";
        if (MessageBoxA(app.hwnd, q.c_str(), "FitTrack", MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
        std::string name = sel->name;
        if (sel->type == NT_WEEK) app.planner.deleteWeek(sel);
        else app.planner.removeExercise(sel);
        selId_ = 0;
        hits_.clear();
        travMode_ = 0;
        m3::savePlanner(app);
        say_("Deleted \"" + name + "\": " + m3::plural(count, "node", "nodes") + " freed. " + str(tree_().countNodes()) + " nodes remain.");
        return refresh_();
    }

    bool traverse_(int mode) {
        PlanNode* sel = selected_();
        std::vector<PlanNode*> order = mode == 1 ? tree_().preorder(sel) : mode == 2 ? tree_().postorder(sel) : tree_().levelOrder(sel);
        travMode_ = mode;
        travTitle_ = std::string(mode == 1 ? "Preorder" : mode == 2 ? "Postorder" : "Level order") + " of " + (sel ? sel->name : std::string("whole tree")) +
                     " (" + str((int)order.size()) + ")";
        travText_.clear();
        for (size_t i = 0; i < order.size(); ++i) {
            std::string l, r;
            label_(order[i], l, r);
            if (i) travText_ += ", ";
            travText_ += l;
        }
        say_(std::string(mode == 1 ? "Preorder: node first, then its children." :
                         mode == 2 ? "Postorder: children first, then the node." :
                                     "Level order: row by row from the top (uses the Queue)."));
        return refresh_();
    }
};

}  // namespace ft
