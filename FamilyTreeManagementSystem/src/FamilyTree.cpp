// =====================================================================
//  FamilyTree.cpp - implementation of the family tree.
// =====================================================================
#include "FamilyTree.h"
#include "Algorithms.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

string describe(const Person* p) {
    if (!p) return "-";
    return p->name + " (#" + to_string(p->id) + ")";
}

static string years(const Person* p) {
    string s = to_string(p->birthYear) + "-";
    if (!p->isAlive()) s += to_string(p->deathYear);
    return s;
}

static string greats(int n) {          // "great-" repeated n times
    string s;
    for (int i = 0; i < n; i++) s += "great-";
    return s;
}

static string ordinal(int n) {
    switch (n) {
        case 1: return "first";
        case 2: return "second";
        case 3: return "third";
        case 4: return "fourth";
        default: return to_string(n) + "th";
    }
}

static string times(int n) {
    if (n == 1) return "once";
    if (n == 2) return "twice";
    return to_string(n) + " times";
}

// ---------------------------------------------------------------------
// construction / indexing
// ---------------------------------------------------------------------
FamilyTree::FamilyTree() : nextId_(1) {}
FamilyTree::~FamilyTree() { clear(); }

void FamilyTree::clear() {
    for (SNode<Person*>* n = people_.head(); n; n = n->next) delete n->data;
    people_.clear();
    byId_.clear();
    byName_.clear();
    nextId_ = 1;
}

void FamilyTree::indexName(Person* p) {
    string key = toLower(p->name);
    SinglyLinkedList<int>* ids = byName_.get(key);
    if (ids) ids->pushBack(p->id);
    else {
        SinglyLinkedList<int> list;
        list.pushBack(p->id);
        byName_.put(key, list);
    }
}

void FamilyTree::unindexName(Person* p) {
    string key = toLower(p->name);
    SinglyLinkedList<int>* ids = byName_.get(key);
    if (!ids) return;
    ids->remove(p->id);
    if (ids->empty()) byName_.remove(key);
}

Person* FamilyTree::find(int id) const {
    Person** p = byId_.get(id);
    return p ? *p : nullptr;
}

SinglyLinkedList<int>* FamilyTree::findByExactName(const string& name) const {
    return byName_.get(toLower(name));
}

// ---------------------------------------------------------------------
// add / link / edit / delete
// ---------------------------------------------------------------------
Person* FamilyTree::addPerson(const string& name, char gender, int birth, int death,
                              const string& city, const string& occ, int forcedId) {
    if (name.empty() || (gender != 'M' && gender != 'F')) return nullptr;
    if (birth < 1800 || birth > CURRENT_YEAR) return nullptr;
    if (death != 0 && (death < birth || death > CURRENT_YEAR)) return nullptr;
    int id = forcedId > 0 ? forcedId : nextId_;
    if (byId_.contains(id)) return nullptr;
    if (id >= nextId_) nextId_ = id + 1;

    Person* p = new Person(id, name, gender, birth, death, city, occ);
    byId_.put(id, p);
    people_.pushBack(p);
    indexName(p);
    return p;
}

// Recursive: is target somewhere below ancestor?
bool FamilyTree::isDescendant(Person* ancestor, Person* target) const {
    for (SNode<Person*>* c = ancestor->children.head(); c; c = c->next) {
        if (c->data == target) return true;
        if (isDescendant(c->data, target)) return true;
    }
    return false;
}

string FamilyTree::setParent(int childId, int parentId) {
    Person* child = find(childId);
    Person* parent = find(parentId);
    if (!child || !parent) return "Person not found.";
    if (child == parent) return "A person cannot be their own parent.";
    if (parent->birthYear + 12 > child->birthYear)
        return "Parent must be born at least 12 years before the child.";
    if (isDescendant(child, parent))
        return "Not allowed: " + parent->name + " is a descendant of " + child->name + " (would create a cycle).";

    Person*& slot = (parent->gender == 'M') ? child->father : child->mother;
    if (slot == parent) return "This parent link already exists.";
    if (slot) slot->children.remove(child);      // replace an old parent link
    slot = parent;
    parent->children.pushBack(child);
    return "";
}

string FamilyTree::setSpouse(int a, int b) {
    Person* x = find(a);
    Person* y = find(b);
    if (!x || !y) return "Person not found.";
    if (x == y) return "A person cannot marry themselves.";
    if (x->gender == y->gender) return "Spouses must be one male and one female in this system.";
    if (x->spouse && x->spouse != y) return x->name + " is already married to " + x->spouse->name + ".";
    if (y->spouse && y->spouse != x) return y->name + " is already married to " + y->spouse->name + ".";
    if (isDescendant(x, y) || isDescendant(y, x)) return "Direct ancestors and descendants cannot be linked as spouses.";
    // close blood relatives (siblings, uncle/aunt and niece/nephew) cannot marry
    HashMap<int, int> ax, ay;
    ancestorDepths(x, ax);
    ancestorDepths(y, ay);
    int closest = -1;
    ax.forEach([&](const int& id, const int& d1) {
        int* d2 = ay.get(id);
        if (d2 && (closest < 0 || d1 + *d2 < closest)) closest = d1 + *d2;
    });
    if (closest >= 0 && closest <= 3) return x->name + " and " + y->name + " are close blood relatives.";
    x->spouse = y;
    y->spouse = x;
    return "";
}

string FamilyTree::removeSpouse(int a) {
    Person* x = find(a);
    if (!x) return "Person not found.";
    if (!x->spouse) return x->name + " has no spouse recorded.";
    x->spouse->spouse = nullptr;
    x->spouse = nullptr;
    return "";
}

string FamilyTree::editPerson(int id, const string& name, int birth, int death,
                              const string& city, const string& occ) {
    Person* p = find(id);
    if (!p) return "Person not found.";
    if (birth < 1800 || birth > CURRENT_YEAR) return "Invalid birth year.";
    if (death != 0 && (death < birth || death > CURRENT_YEAR)) return "Invalid death year.";
    if (p->father && p->father->birthYear + 12 > birth) return "Birth year conflicts with father's birth year.";
    if (p->mother && p->mother->birthYear + 12 > birth) return "Birth year conflicts with mother's birth year.";
    for (SNode<Person*>* c = p->children.head(); c; c = c->next)
        if (birth + 12 > c->data->birthYear) return "Birth year conflicts with child " + c->data->name + ".";
    if (!name.empty() && name != p->name) {
        unindexName(p);
        p->name = name;
        indexName(p);
    }
    p->birthYear = birth;
    p->deathYear = death;
    p->city = city;
    p->occupation = occ;
    return "";
}

bool FamilyTree::deletePerson(int id) {
    Person* p = find(id);
    if (!p) return false;
    if (p->father) p->father->children.remove(p);
    if (p->mother) p->mother->children.remove(p);
    if (p->spouse) p->spouse->spouse = nullptr;
    for (SNode<Person*>* c = p->children.head(); c; c = c->next) {
        if (c->data->father == p) c->data->father = nullptr;
        if (c->data->mother == p) c->data->mother = nullptr;
    }
    unindexName(p);
    byId_.remove(id);
    people_.remove(p);
    delete p;
    return true;
}

// ---------------------------------------------------------------------
// traversals
// ---------------------------------------------------------------------
int FamilyTree::toArray(Person** out) const {
    int i = 0;
    for (SNode<Person*>* n = people_.head(); n; n = n->next) out[i++] = n->data;
    return i;
}

// A root is the eldest known member of a line: no parents recorded, and
// not someone who married into a family that is already shown.
void FamilyTree::listRoots(SinglyLinkedList<Person*>& out) const {
    for (SNode<Person*>* n = people_.head(); n; n = n->next) {
        Person* p = n->data;
        if (p->father || p->mother) continue;
        if (p->spouse) {
            if (p->spouse->father || p->spouse->mother) continue;  // shown under spouse's family
            if (p->spouse->id < p->id) continue;                   // couple shown once
        }
        out.pushBack(p);
    }
}

void FamilyTree::printTreeRec(Person* p, const string& prefix, bool last, int depth, int maxDepth) const {
    cout << prefix << (depth == 0 ? "" : (last ? "`-- " : "|-- "))
         << p->name << " (#" << p->id << ", " << p->gender << ", " << years(p) << ")";
    if (p->spouse) cout << "  & " << p->spouse->name << " (#" << p->spouse->id << ")";
    cout << "\n";
    if (depth >= maxDepth) return;

    // children of the couple are listed once, under this person
    string childPrefix = prefix + (depth == 0 ? "" : (last ? "    " : "|   "));
    SinglyLinkedList<Person*> kids;
    for (SNode<Person*>* c = p->children.head(); c; c = c->next) kids.pushBack(c->data);
    if (p->spouse)
        for (SNode<Person*>* c = p->spouse->children.head(); c; c = c->next)
            if (!kids.contains(c->data)) kids.pushBack(c->data);

    for (SNode<Person*>* c = kids.head(); c; c = c->next)
        printTreeRec(c->data, childPrefix, c->next == nullptr, depth + 1, maxDepth);   // recursion
}

void FamilyTree::printTree(Person* root, int maxDepth) const {
    if (!root) return;
    printTreeRec(root, "", true, 0, maxDepth);
}

void FamilyTree::printWholeFamily() const {
    SinglyLinkedList<Person*> roots;
    listRoots(roots);
    if (roots.empty()) { cout << "  (no family members yet)\n"; return; }
    int k = 1;
    for (SNode<Person*>* r = roots.head(); r; r = r->next) {
        cout << "\n--- Family line " << k++ << " ---\n";
        printTree(r->data);
    }
}

void FamilyTree::printAncestorsRec(Person* p, int level) const {
    if (!p) return;                                       // base case
    string label;
    if (level == 1) label = (p->gender == 'M') ? "Father" : "Mother";
    else if (level == 2) label = (p->gender == 'M') ? "Grandfather" : "Grandmother";
    else {
        label = greats(level - 2) + ((p->gender == 'M') ? "grandfather" : "grandmother");
        label[0] = 'G';
    }
    cout << string(level * 2, ' ') << label << ": " << describe(p) << ", " << years(p) << "\n";
    printAncestorsRec(p->father, level + 1);
    printAncestorsRec(p->mother, level + 1);
}

void FamilyTree::printAncestors(Person* p) const {
    if (!p) return;
    cout << "Ancestors of " << describe(p) << ":\n";
    if (!p->father && !p->mother) { cout << "  (no parents recorded)\n"; return; }
    printAncestorsRec(p->father, 1);
    printAncestorsRec(p->mother, 1);
}

int FamilyTree::countDescendants(Person* p) const {
    if (!p) return 0;
    int total = 0;
    for (SNode<Person*>* c = p->children.head(); c; c = c->next)
        total += 1 + countDescendants(c->data);          // recursion
    return total;
}

int FamilyTree::generations(Person* p) const {
    if (!p) return 0;
    int best = 0;
    for (SNode<Person*>* c = p->children.head(); c; c = c->next) {
        int g = generations(c->data);                     // recursion
        if (g > best) best = g;
    }
    return best + 1;
}

// Breadth-first search: one line per generation (level-order traversal)
void FamilyTree::generationView(Person* root) const {
    if (!root) return;
    ArrayQueue<Person*> q;
    ArrayQueue<int> lvl;
    HashMap<int, int> seen;
    q.enqueue(root); lvl.enqueue(1); seen.put(root->id, 1);
    int current = 0;
    while (!q.empty()) {
        Person* p = q.dequeue();
        int l = lvl.dequeue();
        if (l != current) { current = l; cout << "\n  Generation " << l << ": "; }
        else cout << ", ";
        cout << p->name;
        if (p->spouse) cout << " & " << p->spouse->name;
        for (int side = 0; side < 2; side++) {
            Person* src = side == 0 ? p : p->spouse;
            if (!src) continue;
            for (SNode<Person*>* c = src->children.head(); c; c = c->next)
                if (!seen.contains(c->data->id)) {
                    seen.put(c->data->id, 1);
                    q.enqueue(c->data);
                    lvl.enqueue(l + 1);
                }
        }
    }
    cout << "\n";
}

// Depth-first search without recursion, using an array-based stack
void FamilyTree::listDescendantsIterative(Person* root) const {
    if (!root) return;
    ArrayStack<Person*> st;
    ArrayStack<int> depth;
    for (SNode<Person*>* c = root->children.head(); c; c = c->next) { st.push(c->data); depth.push(1); }
    if (st.empty()) { cout << "  (no descendants recorded)\n"; return; }
    int n = 0;
    while (!st.empty()) {
        Person* p = st.pop();
        int d = depth.pop();
        cout << "  " << string((d - 1) * 2, ' ') << "- " << describe(p) << "  [generation +" << d << "]\n";
        n++;
        for (SNode<Person*>* c = p->children.head(); c; c = c->next) { st.push(c->data); depth.push(d + 1); }
    }
    cout << "  Total descendants: " << n << "\n";
}

void FamilyTree::printSiblings(Person* p) const {
    if (!p) return;
    HashMap<int, int> seen;
    int n = 0;
    cout << "Siblings of " << describe(p) << ":\n";
    Person* parents[2] = { p->father, p->mother };
    for (Person* par : parents) {
        if (!par) continue;
        for (SNode<Person*>* c = par->children.head(); c; c = c->next) {
            Person* s = c->data;
            if (s == p || seen.contains(s->id)) continue;
            seen.put(s->id, 1);
            bool full = s->father == p->father && s->mother == p->mother && p->father && p->mother;
            cout << "  - " << describe(s) << "  " << (s->gender == 'M' ? "brother" : "sister")
                 << (full ? "" : " (half)") << "\n";
            n++;
        }
    }
    if (n == 0) cout << "  (none recorded)\n";
}

void FamilyTree::printCousins(Person* p) const {
    if (!p) return;
    HashMap<int, int> seen;
    int n = 0;
    cout << "First cousins of " << describe(p) << ":\n";
    Person* parents[2] = { p->father, p->mother };
    for (Person* par : parents) {
        if (!par) continue;
        Person* grand[2] = { par->father, par->mother };
        for (Person* g : grand) {
            if (!g) continue;
            for (SNode<Person*>* u = g->children.head(); u; u = u->next) {
                if (u->data == p->father || u->data == p->mother) continue;   // skip own parents
                for (SNode<Person*>* c = u->data->children.head(); c; c = c->next) {
                    if (c->data == p || seen.contains(c->data->id)) continue;
                    seen.put(c->data->id, 1);
                    cout << "  - " << describe(c->data) << "  (child of " << u->data->name << ")\n";
                    n++;
                }
            }
        }
    }
    if (n == 0) cout << "  (none recorded)\n";
}

// BFS upwards: distance (in generations) from p to each of its ancestors
int FamilyTree::ancestorDepths(Person* p, HashMap<int, int>& depth) const {
    ArrayQueue<Person*> q;
    depth.put(p->id, 0);
    q.enqueue(p);
    while (!q.empty()) {
        Person* x = q.dequeue();
        int d = *depth.get(x->id);
        Person* par[2] = { x->father, x->mother };
        for (Person* y : par)
            if (y && !depth.contains(y->id)) { depth.put(y->id, d + 1); q.enqueue(y); }
    }
    return depth.size();
}

// Name of b's relationship to a, given generations from each to their
// lowest common ancestor (da for a, db for b).
static string bloodName(int da, int db, char g) {
    bool m = (g == 'M');
    if (da == 0) {                                   // b is a descendant of a
        if (db == 1) return m ? "son" : "daughter";
        return greats(db - 2) + (m ? "grandson" : "granddaughter");
    }
    if (db == 0) {                                   // b is an ancestor of a
        if (da == 1) return m ? "father" : "mother";
        return greats(da - 2) + (m ? "grandfather" : "grandmother");
    }
    if (da == 1 && db == 1) return m ? "brother" : "sister";
    if (da == 1) {                                   // b descends from a's sibling
        if (db == 2) return m ? "nephew" : "niece";
        return greats(db - 3) + (m ? "grand-nephew" : "grand-niece");
    }
    if (db == 1) {                                   // b is a sibling of a's ancestor
        if (da == 2) return m ? "uncle" : "aunt";
        return greats(da - 3) + (m ? "grand-uncle" : "grand-aunt");
    }
    int degree = (da < db ? da : db) - 1;
    int removed = da > db ? da - db : db - da;
    string s = ordinal(degree) + " cousin";
    if (removed) s += " " + times(removed) + " removed";
    return s;
}

string FamilyTree::relationship(Person* a, Person* b) const {
    if (!a || !b) return "unknown";
    if (a == b) return "the same person";
    if (a->spouse == b) return b->gender == 'M' ? "husband" : "wife";

    // Blood relation: lowest common ancestor via two upward BFS passes
    auto blood = [this](Person* x, Person* y, int& dx, int& dy) -> bool {
        HashMap<int, int> ax, ay;
        ancestorDepths(x, ax);
        ancestorDepths(y, ay);
        int best = -1;
        ax.forEach([&](const int& id, const int& d1) {
            int* d2 = ay.get(id);
            if (d2 && (best < 0 || d1 + *d2 < best)) { best = d1 + *d2; dx = d1; dy = *d2; }
        });
        return best >= 0;
    };

    int da, db;
    if (blood(a, b, da, db)) {
        string r = bloodName(da, db, b->gender);
        if (da == 1 && db == 1 && !(a->father == b->father && a->mother == b->mother)) r = "half-" + r;
        return r;
    }
    // Relations by marriage
    if (b->spouse && blood(a, b->spouse, da, db)) {
        string r = bloodName(da, db, b->spouse->gender);
        if (da == 0 && db == 1) return b->gender == 'M' ? "son-in-law" : "daughter-in-law";
        if (da == 1 && db == 1) return b->gender == 'M' ? "brother-in-law" : "sister-in-law";
        return r + "'s " + (b->gender == 'M' ? "husband" : "wife");
    }
    if (a->spouse && blood(a->spouse, b, da, db)) {
        string r = bloodName(da, db, b->gender);
        if (db == 0 && da == 1) return b->gender == 'M' ? "father-in-law" : "mother-in-law";
        if (da == 1 && db == 1) return b->gender == 'M' ? "brother-in-law" : "sister-in-law";
        return "spouse's " + r;
    }
    return "";   // not related
}

void FamilyTree::printProfile(Person* p) const {
    if (!p) return;
    cout << "\n+------------------------------------------------+\n";
    cout << "  " << p->name << "   (ID #" << p->id << ")\n";
    cout << "+------------------------------------------------+\n";
    cout << "  Gender      : " << (p->gender == 'M' ? "Male" : "Female") << "\n";
    cout << "  Born        : " << p->birthYear << "\n";
    if (p->isAlive()) cout << "  Status      : Living, age " << p->age() << "\n";
    else cout << "  Died        : " << p->deathYear << " (aged " << p->age() << ")\n";
    cout << "  City        : " << p->city << "\n";
    cout << "  Occupation  : " << p->occupation << "\n";
    cout << "  Father      : " << describe(p->father) << "\n";
    cout << "  Mother      : " << describe(p->mother) << "\n";
    cout << "  Spouse      : " << describe(p->spouse) << "\n";
    cout << "  Children    : ";
    if (p->children.empty()) cout << "-";
    for (SNode<Person*>* c = p->children.head(); c; c = c->next)
        cout << describe(c->data) << (c->next ? ", " : "");
    cout << "\n  Descendants : " << countDescendants(p) << "\n";
}

void FamilyTree::printStatistics() const {
    int n = count();
    if (n == 0) { cout << "  No data.\n"; return; }
    int living = 0, male = 0, couples = 0, ageSum = 0;
    Person* oldest = nullptr;
    Person* youngest = nullptr;
    HashMap<string, int> cities;
    for (SNode<Person*>* x = people_.head(); x; x = x->next) {
        Person* p = x->data;
        if (p->gender == 'M') male++;
        if (p->spouse && p->id < p->spouse->id) couples++;
        if (p->isAlive()) {
            living++;
            ageSum += p->age();
            if (!oldest || p->birthYear < oldest->birthYear) oldest = p;
            if (!youngest || p->birthYear > youngest->birthYear) youngest = p;
        }
        int* c = cities.get(p->city);
        if (c) (*c)++; else cities.put(p->city, 1);
    }
    string topCity;
    int topCount = 0;
    cities.forEach([&](const string& k, const int& v) { if (v > topCount) { topCount = v; topCity = k; } });

    SinglyLinkedList<Person*> roots;
    listRoots(roots);
    int maxGen = 0;
    for (SNode<Person*>* r = roots.head(); r; r = r->next) {
        int g = generations(r->data);
        if (g > maxGen) maxGen = g;
    }

    cout << "  Total members        : " << n << "\n";
    cout << "  Living / deceased    : " << living << " / " << (n - living) << "\n";
    cout << "  Male / female        : " << male << " / " << (n - male) << "\n";
    cout << "  Married couples      : " << couples << "\n";
    cout << "  Family lines (roots) : " << roots.size() << "\n";
    cout << "  Deepest line         : " << maxGen << " generations\n";
    if (living) {
        cout << "  Average living age   : " << fixed << setprecision(1) << (double)ageSum / living << "\n";
        cout << "  Oldest living        : " << describe(oldest) << ", age " << oldest->age() << "\n";
        cout << "  Youngest             : " << describe(youngest) << ", age " << youngest->age() << "\n";
    }
    cout << "  Most common city     : " << topCity << " (" << topCount << " members)\n";
    cout << "  Hash table           : " << byId_.size() << " entries in " << byId_.capacity() << " buckets\n";
}

// ---------------------------------------------------------------------
// file handling
//   Format, one person per line:
//   id|name|gender|birthYear|deathYear|city|occupation|fatherId|motherId|spouseId
//   (0 = none). Lines starting with '#' are comments.
// ---------------------------------------------------------------------
string FamilyTree::serialize() const {
    ostringstream out;
    out << "# id|name|gender|birthYear|deathYear|city|occupation|fatherId|motherId|spouseId\n";
    for (SNode<Person*>* n = people_.head(); n; n = n->next) {
        Person* p = n->data;
        out << p->id << '|' << p->name << '|' << p->gender << '|' << p->birthYear << '|'
            << p->deathYear << '|' << p->city << '|' << p->occupation << '|'
            << (p->father ? p->father->id : 0) << '|' << (p->mother ? p->mother->id : 0) << '|'
            << (p->spouse ? p->spouse->id : 0) << '\n';
    }
    return out.str();
}

struct RawRecord {
    int id, birth, death, father, mother, spouse;
    string name, city, occ;
    char gender;
    int line;
};

static int splitFields(const string& line, string* f, int maxF) {
    int k = 0;
    string cur;
    for (char c : line) {
        if (c == '|') { if (k < maxF) f[k] = cur; k++; cur.clear(); }
        else if (c != '\r') cur += c;
    }
    if (k < maxF) f[k] = cur;
    return k + 1;
}

static bool toInt(const string& s, int& v) {
    if (s.empty()) return false;
    int i = 0, sign = 1;
    long long r = 0;
    if (s[0] == '-') { sign = -1; i = 1; }
    for (; i < (int)s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        r = r * 10 + (s[i] - '0');
        if (r > 1000000000) return false;
    }
    v = (int)(r * sign);
    return true;
}

bool FamilyTree::deserialize(const string& text, string& error) {
    SinglyLinkedList<RawRecord> recs;
    istringstream in(text);
    string line;
    int lineNo = 0;
    while (getline(in, line)) {
        lineNo++;
        if (line.empty() || line[0] == '#' || line == "\r") continue;
        string f[10];
        if (splitFields(line, f, 10) != 10) {
            error = "Line " + to_string(lineNo) + ": expected 10 fields separated by '|'.";
            return false;
        }
        RawRecord r;
        r.line = lineNo;
        r.name = f[1]; r.city = f[5]; r.occ = f[6];
        r.gender = f[2].empty() ? '?' : (char)toupper(f[2][0]);
        if (!toInt(f[0], r.id) || !toInt(f[3], r.birth) || !toInt(f[4], r.death) ||
            !toInt(f[7], r.father) || !toInt(f[8], r.mother) || !toInt(f[9], r.spouse)) {
            error = "Line " + to_string(lineNo) + ": a number field is invalid.";
            return false;
        }
        recs.pushBack(r);
    }

    clear();
    // pass 1: create people
    for (SNode<RawRecord>* n = recs.head(); n; n = n->next) {
        RawRecord& r = n->data;
        if (!addPerson(r.name, r.gender, r.birth, r.death, r.city, r.occ, r.id)) {
            error = "Line " + to_string(r.line) + ": invalid or duplicate person record.";
            clear();
            return false;
        }
    }
    // pass 2: link relations
    string warnings;
    for (SNode<RawRecord>* n = recs.head(); n; n = n->next) {
        RawRecord& r = n->data;
        if (r.father) { string e = setParent(r.id, r.father); if (!e.empty()) warnings += "  line " + to_string(r.line) + ": " + e + "\n"; }
        if (r.mother) { string e = setParent(r.id, r.mother); if (!e.empty()) warnings += "  line " + to_string(r.line) + ": " + e + "\n"; }
        if (r.spouse && r.id < r.spouse) { string e = setSpouse(r.id, r.spouse); if (!e.empty()) warnings += "  line " + to_string(r.line) + ": " + e + "\n"; }
    }
    error = warnings;   // non-fatal warnings, if any
    return true;
}

bool FamilyTree::saveToFile(const string& file) const {
    ofstream out(file);
    if (!out) return false;
    out << serialize();
    return true;
}

bool FamilyTree::loadFromFile(const string& file, string& error) {
    ifstream in(file);
    if (!in) { error = "Cannot open file: " + file; return false; }
    stringstream ss;
    ss << in.rdbuf();
    return deserialize(ss.str(), error);
}

bool FamilyTree::exportReport(const string& file) const {
    ofstream out(file);
    if (!out) return false;
    streambuf* old = cout.rdbuf(out.rdbuf());     // redirect console output into the file
    cout << "FAMILY TREE REPORT\n==================\n\n";
    printStatistics();
    cout << "\nFAMILY TREE\n";
    printWholeFamily();
    cout.rdbuf(old);
    return true;
}
