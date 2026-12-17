// =====================================================================
//  Family Tree Management System  -  CS-222 Data Structures & Algorithms
//  main.cpp: login, role-based menus and the features of the system.
//
//  Build :  g++ -std=c++17 -O2 -o family_tree src/*.cpp
//  Run   :  ./family_tree            (run from the project folder)
// =====================================================================
#define _CRT_SECURE_NO_WARNINGS     // lets Visual Studio accept localtime()
#include <iostream>
#include <fstream>
#include <sstream>
#include <ctime>
#include <cstdio>
#include "DataStructures.h"
#include "Person.h"
#include "Algorithms.h"
#include "FamilyTree.h"
#include "RelationGraph.h"
#include "Users.h"

using namespace std;

// All runtime files live in the "data" folder. If that folder cannot be
// written (for example the program is run from another directory), the
// files are kept next to the program instead.
static string DATA_DIR = "data/";
static string DATA_FILE, USERS_FILE, REQUESTS_FILE, LOG_FILE, REPORT_FILE;
const string DEMO_FILE = "demo_data.txt";

static void setupPaths() {
    ofstream test(DATA_DIR + ".write_test");
    if (!test) DATA_DIR = "";
    test.close();
    remove((DATA_DIR + ".write_test").c_str());
    DATA_FILE     = DATA_DIR + "family_data.txt";
    USERS_FILE    = DATA_DIR + "users.txt";
    REQUESTS_FILE = DATA_DIR + "requests.txt";
    LOG_FILE      = DATA_DIR + "activity_log.txt";
    REPORT_FILE   = DATA_DIR + "family_report.txt";
}

struct EndOfInput {};   // thrown when input runs out (e.g. piped test input)

// ---------------------------------------------------------------------
// input helpers
// ---------------------------------------------------------------------
static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
static string clean(const string& s) {          // '|' is the file separator
    string r;
    for (char c : s) if (c != '|') r += c;
    return trim(r);
}
static string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw EndOfInput();
    return trim(s);
}
static bool parseInt(const string& s, int& v) {
    if (s.empty()) return false;
    size_t i = (s[0] == '-') ? 1 : 0;
    if (i == s.size()) return false;
    for (size_t k = i; k < s.size(); k++) if (s[k] < '0' || s[k] > '9') return false;
    if (s.size() > 9) return false;
    v = stoi(s);
    return true;
}
static int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        int v;
        if (parseInt(s, v) && v >= lo && v <= hi) return v;
        cout << "  Please enter a number from " << lo << " to " << hi << ".\n";
    }
}
static char readGender() {
    while (true) {
        string s = readLine("  Gender (M/F): ");
        if (s == "M" || s == "m") return 'M';
        if (s == "F" || s == "f") return 'F';
        cout << "  Enter M or F.\n";
    }
}
static string readRequired(const string& prompt) {
    while (true) {
        string s = clean(readLine(prompt));
        if (!s.empty()) return s;
        cout << "  This field cannot be empty.\n";
    }
}
static string nowText() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&t));
    return buf;
}

// ---------------------------------------------------------------------
// pending membership requests (queue)
// ---------------------------------------------------------------------
struct Request {
    int id;
    string from, name, city, occ, note;
    char gender;
    int birth, fatherId, motherId;
};

struct UndoEntry {
    string description;
    string snapshot;     // serialized tree before the change
};

// =====================================================================
class App {
    FamilyTree tree_;
    UserManager users_;
    const User* me_;
    LinkedQueue<Request> requests_;         // FIFO queue of requests
    int nextRequestId_;
    LinkedStack<UndoEntry> undo_;           // undo stack
    DoublyLinkedList<string> log_;          // activity log
    DoublyLinkedList<int> history_;         // profile browser back/forward
    CircularLinkedList<int> rotation_;      // gathering host rotation

public:
    App() : users_(USERS_FILE), me_(nullptr), nextRequestId_(1) {}
    void saveAll() { saveTree(); saveRequests(); users_.save(); }

    // -------------------------------------------------- persistence
    void logAction(const string& what) {
        string entry = nowText() + " | " + (me_ ? me_->username : "system") + " | " + what;
        log_.pushBack(entry);
        if (log_.size() > 500) log_.popFront();
        ofstream out(LOG_FILE, ios::app);
        if (out) out << entry << "\n";
    }
    void saveTree() {
        if (!tree_.saveToFile(DATA_FILE)) cout << "  Warning: could not write " << DATA_FILE << "\n";
    }
    void saveRequests() {
        ofstream out(REQUESTS_FILE);
        if (!out) return;
        out << "# id|from|name|gender|birth|city|occupation|fatherId|motherId|note\n";
        for (SNode<Request>* n = requests_.frontNode(); n; n = n->next) {
            const Request& r = n->data;
            out << r.id << '|' << r.from << '|' << r.name << '|' << r.gender << '|' << r.birth << '|'
                << r.city << '|' << r.occ << '|' << r.fatherId << '|' << r.motherId << '|' << r.note << "\n";
        }
    }
    void loadRequests() {
        ifstream in(REQUESTS_FILE);
        string line;
        while (in && getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            string f[10];
            stringstream ss(line);
            for (int i = 0; i < 10; i++) getline(ss, f[i], '|');
            Request r;
            if (!parseInt(f[0], r.id) || !parseInt(f[4], r.birth) || !parseInt(f[7], r.fatherId) ||
                !parseInt(f[8], r.motherId) || f[3].empty()) continue;
            r.from = f[1]; r.name = f[2]; r.gender = f[3][0]; r.city = f[5]; r.occ = f[6]; r.note = trim(f[9]);
            requests_.enqueue(r);
            if (r.id >= nextRequestId_) nextRequestId_ = r.id + 1;
        }
    }
    void loadLogTail() {
        ifstream in(LOG_FILE);
        string line;
        while (in && getline(in, line)) {
            log_.pushBack(line);
            if (log_.size() > 500) log_.popFront();
        }
    }

    void snapshot(const string& desc) {
        undo_.push(UndoEntry{ desc, tree_.serialize() });
    }
    void changed(const string& what) {
        saveTree();
        logAction(what);
        rebuildRotation();
    }

    // -------------------------------------------------- startup
    void start() {
        cout << "==============================================\n";
        cout << "        FAMILY TREE MANAGEMENT SYSTEM\n";
        cout << "     CS-222 Data Structures & Algorithms\n";
        cout << "==============================================\n";
        if (!users_.load()) {
            users_.createDefaults();
            cout << "Created default accounts: admin/admin123, editor/editor123, guest/guest123\n";
        }
        string err;
        if (tree_.loadFromFile(DATA_FILE, err)) {
            cout << "Loaded " << tree_.count() << " family members from " << DATA_FILE << "\n";
            if (!err.empty()) cout << "Warnings:\n" << err;
        } else {
            cout << "No saved family data found.\n";
            string a = readLine("Load the demo family from " + DEMO_FILE + "? (y/n): ");
            if (a == "y" || a == "Y") {
                if (tree_.loadFromFile(DEMO_FILE, err)) {
                    cout << "Loaded " << tree_.count() << " members from " << DEMO_FILE << "\n";
                    if (!err.empty()) cout << "Warnings:\n" << err;
                    saveTree();
                } else cout << "Could not load demo data: " << err << "\n";
            }
        }
        loadRequests();
        loadLogTail();
        rebuildRotation();

        while (true) {
            if (!loginScreen()) return;
            mainMenu();
            if (!me_) continue;          // logged out
            return;                      // exit chosen
        }
    }

    bool loginScreen() {
        cout << "\n------------------ LOGIN -------------------\n";
        for (int attempt = 1; attempt <= 3; attempt++) {
            string u = readLine("Username (or 'exit'): ");
            if (u == "exit") return false;
            string p = readLine("Password: ");
            const User* user = users_.login(u, p);
            if (user) {
                me_ = user;
                cout << "\nWelcome, " << me_->username << "! Role: " << roleName(me_->role) << "\n";
                logAction("Logged in");
                return true;
            }
            cout << "  Wrong username or password (" << (3 - attempt) << " attempts left).\n";
        }
        cout << "Too many failed attempts. Exiting.\n";
        return false;
    }

    // -------------------------------------------------- menu
    struct MenuItem { int code; const char* label; Role lowest; };   // lowest role allowed

    void mainMenu() {
        static const MenuItem items[] = {
            {1,  "View the whole family tree", VIEWER},
            {2,  "View the tree below one person", VIEWER},
            {3,  "View a person's profile", VIEWER},
            {4,  "Profile browser (move through relatives, back/forward)", VIEWER},
            {5,  "Search members by name", VIEWER},
            {6,  "Find a member by ID (binary search)", VIEWER},
            {7,  "Filter members by city or birth-year range", VIEWER},
            {8,  "List members sorted (name / birth year / age)", VIEWER},
            {9,  "Show ancestors of a person", VIEWER},
            {10, "Show descendants of a person", VIEWER},
            {11, "Generation-by-generation view", VIEWER},
            {12, "Show siblings and cousins", VIEWER},
            {13, "Relationship finder (how are two people related?)", VIEWER},
            {14, "Separate family groups", VIEWER},
            {15, "Family statistics", VIEWER},
            {16, "Family gathering host rotation", VIEWER},
            {17, "Request to add a new member", VIEWER},
            {18, "Time complexity of operations", VIEWER},
            {19, "Change my password", VIEWER},
            {20, "Add a new person", EDITOR},
            {21, "Edit a person's details", EDITOR},
            {22, "Link parent and child", EDITOR},
            {23, "Link or unlink spouses", EDITOR},
            {24, "Delete a person", EDITOR},
            {25, "Undo the last change", EDITOR},
            {26, "Process pending member requests", EDITOR},
            {27, "Export a family report to a file", EDITOR},
            {30, "Manage user accounts", ADMIN},
            {31, "View activity log", ADMIN},
            {32, "Import family data from a file", ADMIN},
        };
        const int N = sizeof(items) / sizeof(items[0]);

        while (true) {
            int map[40], shown = 0;
            cout << "\n================ MAIN MENU (" << me_->username << ", " << roleName(me_->role) << ") ================\n";
            string section;
            for (int i = 0; i < N; i++) {
                if (me_->role > items[i].lowest) continue;
                string sec = items[i].lowest == VIEWER ? "VIEW & SEARCH" : (items[i].lowest == EDITOR ? "MANAGE THE TREE" : "ADMINISTRATION");
                if (sec != section) { section = sec; cout << " -- " << section << " --\n"; }
                map[++shown] = items[i].code;
                cout << "  " << (shown < 10 ? " " : "") << shown << ". " << items[i].label << "\n";
            }
            cout << "   0. Log out\n  -1. Save and exit\n";
            int c = readInt("Choose: ", -1, shown);
            if (c == 0) { logAction("Logged out"); me_ = nullptr; return; }
            if (c == -1) { saveTree(); saveRequests(); users_.save(); logAction("Exited"); cout << "Data saved. Goodbye!\n"; return; }
            handle(map[c]);
        }
    }

    void handle(int code) {
        switch (code) {
            case 1:  cout << "\nWHOLE FAMILY TREE\n"; tree_.printWholeFamily(); break;
            case 2:  { Person* p = askPerson("Show tree below (ID or name): "); if (p) { cout << "\n"; tree_.printTree(p); } break; }
            case 3:  { Person* p = askPerson("Person (ID or name): "); if (p) tree_.printProfile(p); break; }
            case 4:  profileBrowser(); break;
            case 5:  searchByName(); break;
            case 6:  findById(); break;
            case 7:  filterMembers(); break;
            case 8:  sortedList(); break;
            case 9:  { Person* p = askPerson("Ancestors of (ID or name): "); if (p) tree_.printAncestors(p); break; }
            case 10: descendants(); break;
            case 11: { Person* p = askPerson("Start from (ID or name): "); if (p) { cout << "Generations from " << p->name << ":"; tree_.generationView(p); } break; }
            case 12: { Person* p = askPerson("Person (ID or name): "); if (p) { tree_.printSiblings(p); tree_.printCousins(p); } break; }
            case 13: relationshipFinder(); break;
            case 14: { RelationGraph g(tree_); cout << "Graph: " << g.vertexCount() << " people, " << g.edgeCount() << " relation links\n"; g.components(); break; }
            case 15: cout << "\nFAMILY STATISTICS\n"; tree_.printStatistics(); break;
            case 16: hostRotation(); break;
            case 17: submitRequest(); break;
            case 18: complexityTable(); break;
            case 19: changeMyPassword(); break;
            case 20: addPerson(); break;
            case 21: editPerson(); break;
            case 22: linkParent(); break;
            case 23: linkSpouse(); break;
            case 24: deletePerson(); break;
            case 25: undoLast(); break;
            case 26: processRequests(); break;
            case 27: if (tree_.exportReport(REPORT_FILE)) { cout << "Report written to " << REPORT_FILE << "\n"; logAction("Exported report"); } else cout << "Could not write report.\n"; break;
            case 30: manageUsers(); break;
            case 31: viewLog(); break;
            case 32: importData(); break;
        }
    }

    // Accepts an ID, an exact name (hash lookup) or part of a name (linear search)
    Person* askPerson(const string& prompt) {
        string s = clean(readLine(prompt));
        int id;
        if (parseInt(s, id)) {
            Person* p = tree_.find(id);
            if (!p) cout << "  No member with ID " << id << ".\n";
            return p;
        }
        if (s.empty()) return nullptr;
        SinglyLinkedList<int>* exact = tree_.findByExactName(s);
        if (exact && exact->size() == 1) return tree_.find(exact->head()->data);

        int n = tree_.count();
        Person** all = new Person*[n + 1];
        Person** hits = new Person*[n + 1];
        tree_.toArray(all);
        int k = linearSearchByName(all, n, s, hits);
        Person* result = nullptr;
        if (k == 0) cout << "  Nobody matches \"" << s << "\".\n";
        else if (k == 1) result = hits[0];
        else {
            cout << "  Several matches:\n";
            for (int i = 0; i < k; i++) cout << "   #" << hits[i]->id << "  " << hits[i]->name << " (" << hits[i]->birthYear << ")\n";
            int pick = readInt("  Enter the ID you mean: ", 1, 1000000000);
            result = tree_.find(pick);
            if (!result) cout << "  No member with ID " << pick << ".\n";
        }
        delete[] all;
        delete[] hits;
        return result;
    }

    // -------------------------------------------------- viewer features
    void profileBrowser() {
        Person* start = askPerson("Start at (ID or name): ");
        if (!start) return;
        history_.visit(start->id);
        while (true) {
            Person* p = tree_.find(history_.current());
            if (!p) { cout << "  This person no longer exists.\n"; return; }
            tree_.printProfile(p);
            cout << "  [f] father  [m] mother  [s] spouse  [c N] child N  [b] back  [n] forward  [j ID] jump  [q] quit\n";
            string cmd = readLine("  > ");
            Person* next = nullptr;
            if (cmd == "q") return;
            else if (cmd == "b") { if (!history_.back()) cout << "  (no earlier profile)\n"; continue; }
            else if (cmd == "n") { if (!history_.forward()) cout << "  (no later profile)\n"; continue; }
            else if (cmd == "f") next = p->father;
            else if (cmd == "m") next = p->mother;
            else if (cmd == "s") next = p->spouse;
            else if (cmd.size() > 2 && cmd[0] == 'c') {
                int k;
                if (parseInt(trim(cmd.substr(1)), k)) {
                    SNode<Person*>* c = p->children.head();
                    for (int i = 1; c && i < k; i++) c = c->next;
                    if (c && k >= 1) next = c->data;
                }
            } else if (cmd.size() > 2 && cmd[0] == 'j') {
                int id;
                if (parseInt(trim(cmd.substr(1)), id)) next = tree_.find(id);
            }
            if (next) history_.visit(next->id);
            else cout << "  Not available.\n";
        }
    }

    void searchByName() {
        string s = clean(readLine("Name or part of a name: "));
        if (s.empty()) return;
        SinglyLinkedList<int>* exact = tree_.findByExactName(s);
        if (exact) {
            cout << "Exact match (hash table lookup, O(1)):\n";
            for (SNode<int>* n = exact->head(); n; n = n->next) cout << "  " << describe(tree_.find(n->data)) << "\n";
        }
        int n = tree_.count();
        Person** all = new Person*[n + 1];
        Person** hits = new Person*[n + 1];
        tree_.toArray(all);
        int k = linearSearchByName(all, n, s, hits);
        cout << "Partial matches (linear search, O(n)): " << k << "\n";
        for (int i = 0; i < k; i++)
            cout << "  #" << hits[i]->id << "  " << hits[i]->name << ", born " << hits[i]->birthYear << ", " << hits[i]->city << "\n";
        delete[] all;
        delete[] hits;
    }

    void findById() {
        int id = readInt("ID to find: ", 1, 1000000000);
        int n = tree_.count();
        Person** a = new Person*[n + 1];
        tree_.toArray(a);
        mergeSort(a, n, [](Person* x, Person* y) { return x->id < y->id; });   // sort by id
        int pos = binarySearchById(a, 0, n - 1, id);
        if (pos < 0) cout << "  Not found (binary search over " << n << " sorted IDs).\n";
        else { cout << "  Found at position " << pos << " of the sorted array.\n"; tree_.printProfile(a[pos]); }
        delete[] a;
    }

    void filterMembers() {
        cout << "  1. By city\n  2. By birth-year range\n  3. Living members only\n";
        int c = readInt("Choose: ", 1, 3);
        string city;
        int from = 0, to = 0;
        if (c == 1) city = toLower(readRequired("City: "));
        if (c == 2) { from = readInt("From year: ", 1800, CURRENT_YEAR); to = readInt("To year: ", from, CURRENT_YEAR); }
        int k = 0;
        for (SNode<Person*>* n = tree_.people().head(); n; n = n->next) {
            Person* p = n->data;
            bool ok = (c == 1 && toLower(p->city) == city) || (c == 2 && p->birthYear >= from && p->birthYear <= to) ||
                      (c == 3 && p->isAlive());
            if (ok) { cout << "  " << describe(p) << ", born " << p->birthYear << ", " << p->city << "\n"; k++; }
        }
        cout << "  " << k << " member(s) found.\n";
    }

    void sortedList() {
        cout << "  1. By name, A to Z      (bubble sort)\n";
        cout << "  2. By birth year        (insertion sort)\n";
        cout << "  3. By age, oldest first (merge sort)\n";
        int c = readInt("Choose: ", 1, 3);
        int n = tree_.count();
        if (n == 0) { cout << "  No members.\n"; return; }
        Person** a = new Person*[n];
        tree_.toArray(a);
        clock_t t0 = clock();
        if (c == 1) bubbleSortByName(a, n);
        else if (c == 2) insertionSortByBirthYear(a, n);
        else mergeSort(a, n, [](Person* x, Person* y) { return x->age() > y->age(); });
        double ms = 1000.0 * (clock() - t0) / CLOCKS_PER_SEC;
        for (int i = 0; i < n; i++)
            cout << "  " << (i + 1) << ". " << a[i]->name << " (#" << a[i]->id << "), born " << a[i]->birthYear
                 << ", age " << a[i]->age() << (a[i]->isAlive() ? "" : " (deceased)") << "\n";
        cout << "  Sorted " << n << " members in " << ms << " ms.\n";
        delete[] a;
    }

    void descendants() {
        Person* p = askPerson("Descendants of (ID or name): ");
        if (!p) return;
        cout << "Recursive count: " << tree_.countDescendants(p) << " descendants across "
             << tree_.generations(p) - 1 << " generation(s) below " << p->name << "\n";
        cout << "Listed with an iterative depth-first search (stack):\n";
        tree_.listDescendantsIterative(p);
    }

    void relationshipFinder() {
        Person* a = askPerson("First person (ID or name): ");
        if (!a) return;
        Person* b = askPerson("Second person (ID or name): ");
        if (!b) return;
        if (a == b) { cout << "  You chose the same person twice.\n"; return; }
        string ab = tree_.relationship(a, b), ba = tree_.relationship(b, a);
        if (ab.empty()) cout << "\n  " << a->name << " and " << b->name << " are not related (no common ancestor or marriage link recorded).\n";
        else {
            cout << "\n  " << b->name << " is " << a->name << "'s " << ab << ".\n";
            cout << "  " << a->name << " is " << b->name << "'s " << ba << ".\n";
        }
        cout << "\n  Shortest chain of relations (graph BFS):\n";
        RelationGraph g(tree_);
        g.shortestPath(a->id, b->id);
    }

    // Circular linked list: living married couples take turns hosting
    void rebuildRotation() {
        int keep = rotation_.empty() ? -1 : rotation_.current();
        rotation_.clear();
        for (SNode<Person*>* n = tree_.people().head(); n; n = n->next) {
            Person* p = n->data;
            if (p->spouse && p->id < p->spouse->id && p->isAlive() && p->spouse->isAlive())
                rotation_.insert(p->id);
        }
        if (keep < 0 || rotation_.empty()) return;
        for (int i = 0; i < rotation_.size(); i++) {
            if (rotation_.current() == keep) return;
            rotation_.rotate();
        }
    }
    string household(int id) {
        Person* p = tree_.find(id);
        if (!p) return "?";
        return p->name + " & " + (p->spouse ? p->spouse->name : string("?"));
    }
    void hostRotation() {
        if (rotation_.empty()) { cout << "  No living married couples recorded.\n"; return; }
        cout << "  This month's host: " << household(rotation_.current()) << "\n";
        cout << "  Full rotation order (circular list):\n";
        SNode<int>* n = rotation_.currentNode();
        for (int i = 0; i < rotation_.size(); i++, n = n->next)
            cout << "   " << (i + 1) << ". " << household(n->data) << (i == 0 ? "   <- current" : "") << "\n";
        if (me_->role <= EDITOR) {
            string a = readLine("  Move to the next host? (y/n): ");
            if (a == "y" || a == "Y") {
                rotation_.rotate();
                cout << "  Next host: " << household(rotation_.current()) << "\n";
                logAction("Rotated host to " + household(rotation_.current()));
            }
        }
    }

    void submitRequest() {
        cout << "Request a new member to be added (an editor or admin will review it).\n";
        Request r;
        r.id = nextRequestId_++;
        r.from = me_->username;
        r.name = readRequired("  Full name: ");
        r.gender = readGender();
        r.birth = readInt("  Birth year: ", 1800, CURRENT_YEAR);
        r.city = readRequired("  City: ");
        r.occ = readRequired("  Occupation: ");
        r.fatherId = readInt("  Father's ID (0 if unknown): ", 0, 1000000000);
        r.motherId = readInt("  Mother's ID (0 if unknown): ", 0, 1000000000);
        r.note = clean(readLine("  Note for the reviewer: "));
        requests_.enqueue(r);
        saveRequests();
        logAction("Submitted request #" + to_string(r.id) + " to add " + r.name);
        cout << "  Request #" << r.id << " submitted. Position in queue: " << requests_.size() << "\n";
    }

    void changeMyPassword() {
        string oldp = readLine("Current password: ");
        if (!users_.login(me_->username, oldp)) { cout << "  Wrong password.\n"; return; }
        string p = readLine("New password (min 4 characters): ");
        if (users_.changePassword(me_->username, p)) { users_.save(); cout << "  Password changed.\n"; logAction("Changed own password"); }
        else cout << "  Password too short.\n";
    }

    void complexityTable() {
        cout << "\n  Operation                             Structure / algorithm         Time\n";
        cout << "  ------------------------------------------------------------------------------\n";
        cout << "  Find person by ID                     Hash map (chaining)           O(1) average\n";
        cout << "  Find person by exact name             Hash map                      O(1) average\n";
        cout << "  Search by part of a name              Linear search on array        O(n)\n";
        cout << "  Find by ID after sorting              Merge sort + binary search    O(n log n) + O(log n)\n";
        cout << "  Sort by name                          Bubble sort                   O(n^2), best O(n)\n";
        cout << "  Sort by birth year                    Insertion sort                O(n^2), best O(n)\n";
        cout << "  Sort by age                           Merge sort (recursive)        O(n log n)\n";
        cout << "  Add person                            Hash map + list append        O(1) average\n";
        cout << "  Link parent (with cycle check)        Recursive tree search         O(d), d = descendants\n";
        cout << "  Delete person                         Lists + hash map              O(n)\n";
        cout << "  Print tree / count descendants        Recursive pre-order DFS       O(n)\n";
        cout << "  Ancestors                             Recursion                     O(a), a = ancestors\n";
        cout << "  Generation view                       BFS with array queue          O(n)\n";
        cout << "  Descendant list                       Iterative DFS, array stack    O(n)\n";
        cout << "  Relationship finder                   Two BFS passes + hash map     O(a1 + a2)\n";
        cout << "  Shortest relation chain               Graph BFS                     O(V + E)\n";
        cout << "  Family groups                         Graph DFS (recursive)         O(V + E)\n";
        cout << "  Undo                                  Linked stack of snapshots     O(n) per change\n";
        cout << "  Member requests                       Linked queue                  O(1) enqueue/dequeue\n";
        cout << "  Profile back / forward                Doubly linked list            O(1)\n";
        cout << "  Host rotation                         Circular linked list          O(1) per rotation\n";
        cout << "  Save / load                           File handling                 O(n)\n";
    }

    // -------------------------------------------------- editor features
    void addPerson() {
        cout << "Add a new person\n";
        string name = readRequired("  Full name: ");
        char g = readGender();
        int birth = readInt("  Birth year: ", 1800, CURRENT_YEAR);
        int death = readInt("  Death year (0 if living): ", 0, CURRENT_YEAR);
        if (death != 0 && death < birth) { cout << "  Death year cannot be before birth year.\n"; return; }
        string city = readRequired("  City: ");
        string occ = readRequired("  Occupation: ");
        snapshot("add " + name);
        Person* p = tree_.addPerson(name, g, birth, death, city, occ);
        if (!p) { undo_.pop(); cout << "  Could not add this person.\n"; return; }
        cout << "  Added " << describe(p) << "\n";
        int f = readInt("  Father's ID (0 to skip): ", 0, 1000000000);
        if (f) { string e = tree_.setParent(p->id, f); if (!e.empty()) cout << "  " << e << "\n"; }
        int m = readInt("  Mother's ID (0 to skip): ", 0, 1000000000);
        if (m) { string e = tree_.setParent(p->id, m); if (!e.empty()) cout << "  " << e << "\n"; }
        changed("Added " + describe(p));
    }

    void editPerson() {
        Person* p = askPerson("Edit whom (ID or name): ");
        if (!p) return;
        cout << "  Press Enter to keep the current value.\n";
        string name = clean(readLine("  Name [" + p->name + "]: "));
        string b = readLine("  Birth year [" + to_string(p->birthYear) + "]: ");
        string d = readLine("  Death year, 0 = living [" + to_string(p->deathYear) + "]: ");
        string city = clean(readLine("  City [" + p->city + "]: "));
        string occ = clean(readLine("  Occupation [" + p->occupation + "]: "));
        int birth = p->birthYear, death = p->deathYear;
        if (!b.empty() && !parseInt(b, birth)) { cout << "  Invalid birth year.\n"; return; }
        if (!d.empty() && !parseInt(d, death)) { cout << "  Invalid death year.\n"; return; }
        string who = describe(p);
        snapshot("edit " + who);
        string e = tree_.editPerson(p->id, name, birth, death, city.empty() ? p->city : city, occ.empty() ? p->occupation : occ);
        if (!e.empty()) { undo_.pop(); cout << "  " << e << "\n"; return; }
        cout << "  Updated.\n";
        changed("Edited " + who);
    }

    void linkParent() {
        Person* c = askPerson("Child (ID or name): ");
        if (!c) return;
        Person* p = askPerson("Parent (ID or name): ");
        if (!p) return;
        snapshot("link parent");
        string e = tree_.setParent(c->id, p->id);
        if (!e.empty()) { undo_.pop(); cout << "  " << e << "\n"; return; }
        cout << "  " << p->name << " is now recorded as " << c->name << "'s " << (p->gender == 'M' ? "father" : "mother") << ".\n";
        changed("Linked parent " + describe(p) + " -> child " + describe(c));
    }

    void linkSpouse() {
        cout << "  1. Link two people as spouses\n  2. Remove a spouse link\n";
        int ch = readInt("Choose: ", 1, 2);
        Person* a = askPerson("Person (ID or name): ");
        if (!a) return;
        if (ch == 2) {
            snapshot("unlink spouse");
            string e = tree_.removeSpouse(a->id);
            if (!e.empty()) { undo_.pop(); cout << "  " << e << "\n"; return; }
            cout << "  Spouse link removed.\n";
            changed("Removed spouse link of " + describe(a));
            return;
        }
        Person* b = askPerson("Spouse (ID or name): ");
        if (!b) return;
        snapshot("link spouse");
        string e = tree_.setSpouse(a->id, b->id);
        if (!e.empty()) { undo_.pop(); cout << "  " << e << "\n"; return; }
        cout << "  " << a->name << " and " << b->name << " are now linked as spouses.\n";
        changed("Linked spouses " + describe(a) + " & " + describe(b));
    }

    void deletePerson() {
        Person* p = askPerson("Delete whom (ID or name): ");
        if (!p) return;
        tree_.printProfile(p);
        string a = readLine("  Delete this person? Their children stay in the tree. (y/n): ");
        if (a != "y" && a != "Y") return;
        string who = describe(p);
        snapshot("delete " + who);
        tree_.deletePerson(p->id);
        cout << "  Deleted. (Use 'Undo' to bring them back.)\n";
        changed("Deleted " + who);
    }

    void undoLast() {
        if (undo_.empty()) { cout << "  Nothing to undo.\n"; return; }
        UndoEntry u = undo_.pop();
        string err;
        tree_.deserialize(u.snapshot, err);
        cout << "  Undone: " << u.description << "  (" << undo_.size() << " more change(s) can be undone)\n";
        changed("Undo: " + u.description);
    }

    void processRequests() {
        if (requests_.empty()) { cout << "  No pending requests.\n"; return; }
        cout << "  " << requests_.size() << " request(s) waiting (first come, first served).\n";
        while (!requests_.empty()) {
            const Request& r = requests_.peek();
            cout << "\n  Request #" << r.id << " from " << r.from << ": add " << r.name << " (" << r.gender << ", born "
                 << r.birth << ", " << r.city << ", " << r.occ << ")\n";
            cout << "    father: " << describe(tree_.find(r.fatherId)) << ", mother: " << describe(tree_.find(r.motherId)) << "\n";
            if (!r.note.empty()) cout << "    note: " << r.note << "\n";
            cout << "    1. Approve   2. Reject   3. Stop for now\n";
            int c = readInt("    Choose: ", 1, 3);
            if (c == 3) break;
            Request req = requests_.dequeue();
            if (c == 2) { logAction("Rejected request #" + to_string(req.id)); cout << "    Rejected.\n"; continue; }
            snapshot("approve request #" + to_string(req.id));
            Person* p = tree_.addPerson(req.name, req.gender, req.birth, 0, req.city, req.occ);
            if (!p) { undo_.pop(); cout << "    Invalid data, request dropped.\n"; continue; }
            if (req.fatherId) { string e = tree_.setParent(p->id, req.fatherId); if (!e.empty()) cout << "    " << e << "\n"; }
            if (req.motherId) { string e = tree_.setParent(p->id, req.motherId); if (!e.empty()) cout << "    " << e << "\n"; }
            cout << "    Approved: added " << describe(p) << "\n";
            changed("Approved request #" + to_string(req.id) + ", added " + describe(p));
        }
        saveRequests();
    }

    // -------------------------------------------------- admin features
    void manageUsers() {
        while (true) {
            cout << "\nUser accounts:\n";
            users_.list();
            cout << "  1. Add user  2. Remove user  3. Change role  4. Reset password  0. Back\n";
            int c = readInt("Choose: ", 0, 4);
            if (c == 0) return;
            string name = readRequired("  Username: ");
            if (c == 1) {
                string pw = readLine("  Password (min 4 characters): ");
                int r = readInt("  Role (0=Admin, 1=Editor, 2=Viewer): ", 0, 2);
                if (users_.addUser(name, pw, (Role)r)) { cout << "  User added.\n"; logAction("Added user " + name); }
                else cout << "  Could not add (name taken or password too short).\n";
            } else if (c == 2) {
                if (name == me_->username) { cout << "  You cannot remove your own account.\n"; continue; }
                if (users_.removeUser(name)) { cout << "  User removed.\n"; logAction("Removed user " + name); }
                else cout << "  No such user.\n";
            } else if (c == 3) {
                int r = readInt("  New role (0=Admin, 1=Editor, 2=Viewer): ", 0, 2);
                const User* u = users_.get(name);
                if (u && u->role == ADMIN && r != ADMIN && users_.countAdmins() == 1) { cout << "  At least one admin must remain.\n"; continue; }
                if (users_.changeRole(name, (Role)r)) { cout << "  Role changed.\n"; logAction("Changed role of " + name); }
                else cout << "  No such user.\n";
            } else {
                string pw = readLine("  New password (min 4 characters): ");
                if (users_.changePassword(name, pw)) { cout << "  Password reset.\n"; logAction("Reset password of " + name); }
                else cout << "  No such user or password too short.\n";
            }
            users_.save();
        }
    }

    void viewLog() {
        cout << "  1. Newest first   2. Oldest first\n";
        int c = readInt("Choose: ", 1, 2);
        int k = readInt("How many entries (1-500): ", 1, 500);
        if (log_.size() == 0) { cout << "  Log is empty.\n"; return; }
        DNode<string>* n = (c == 1) ? log_.tail() : log_.head();
        for (int i = 0; n && i < k; i++, n = (c == 1 ? n->prev : n->next)) cout << "  " << n->data << "\n";
    }

    void importData() {
        string file = readLine("File to import [" + DEMO_FILE + "]: ");
        if (file.empty()) file = DEMO_FILE;
        string a = readLine("This replaces the current tree (" + to_string(tree_.count()) + " members). Continue? (y/n): ");
        if (a != "y" && a != "Y") return;
        snapshot("import " + file);
        string err;
        if (!tree_.loadFromFile(file, err)) {
            UndoEntry u = undo_.pop();
            string e2;
            tree_.deserialize(u.snapshot, e2);
            cout << "  Import failed: " << err << "\n";
            return;
        }
        cout << "  Imported " << tree_.count() << " members.\n";
        if (!err.empty()) cout << "  Warnings:\n" << err;
        changed("Imported " + file);
    }
};

int main() {
    setupPaths();
    App app;
    try {
        app.start();
    } catch (const EndOfInput&) {
        app.saveAll();
        cout << "\n[input ended - data has been saved]\n";
    }
    return 0;
}
