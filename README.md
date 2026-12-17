

**CS-222 Data Structures & Algorithms – Semester Project (GIKI, Fall 2026)**

A console application in C++ that stores a family's members, links them as parents, children and spouses, and lets different types of users browse, search, analyse and maintain the family tree. Every data structure is written by hand (no STL containers), so the project shows how each DSA topic from the course solves a real problem.

---

## 1. How to build and run

The project uses standard C++ only (C++11 or newer) and has no external libraries.

### g++ (Linux, macOS, MinGW on Windows)

```bash
g++ -std=c++11 -O2 -o family_tree src/*.cpp
./family_tree            # Windows: family_tree.exe
```

### Visual Studio / Code::Blocks / Dev-C++

Create an empty console project, add every file from `src/`, then build and run. Set the working directory to the project folder so the program finds `demo_data.txt` and the `data/` folder.

### First run

1. The program creates three default accounts (listed below).
2. It asks whether to load the demo family. Type `y` to load the 30 people in `demo_data.txt`.
3. Log in and use the menu. Everything is saved automatically to the `data/` folder after every change.

| Username | Password    | Role   |
|----------|-------------|--------|
| admin    | admin123    | Admin  |
| editor   | editor123   | Editor |
| guest    | guest123    | Viewer |

`TEST_CASES.txt` contains step-by-step tests with the expected results for the demo data.

---

## 2. Project structure

```
FamilyTreeManagementSystem/
├── src/
│   ├── DataStructures.h   linked lists, stacks, queues, hash map (all hand-written)
│   ├── Person.h           Person node class
│   ├── Algorithms.h       bubble, insertion and merge sort; linear and binary search
│   ├── FamilyTree.h/.cpp  the family tree: add, link, traverse, relationships, files
│   ├── RelationGraph.h    the family as a graph: BFS shortest path, DFS components
│   ├── Users.h            user accounts, roles, login, password hashing
│   └── main.cpp           menus, user features, undo, requests, log, rotation
├── data/                  runtime files (created automatically)
├── demo_data.txt          demo family to test the project
├── TEST_CASES.txt         test scenarios with expected output
└── README.md
```

---

## 3. Users of the system

| User   | Who they are                      | What they can do |
|--------|-----------------------------------|------------------|
| Admin  | Owner of the family records       | Everything an Editor can do, plus: add / remove users, change roles, reset passwords, view the activity log, import a whole family file |
| Editor | A family member who maintains the tree | Everything a Viewer can do, plus: add, edit and delete people, link parents and spouses, undo changes, approve or reject member requests, rotate the gathering host, export reports |
| Viewer | A guest or relative               | View the tree and profiles, search, sort, filter, see ancestors, descendants, siblings, cousins, relationships and statistics, send a request to add a new member |

### User-specific rules

- Only an Admin can create, delete or change user accounts, and the last Admin cannot be demoted.
- An Admin cannot delete their own account.
- Viewers cannot change the tree directly; they send a request, which waits in a queue for an Editor or Admin.
- Only Editors and Admins can move the gathering rotation forward.
- Every user can change their own password.
- The menu only shows the options a user is allowed to use.

---

## 4. Features and their requirements

Each requirement maps to one or more functions in the code.

### Feature 1: User registration and login

- **Req 1.1:** Store accounts in a hash map (username → user). `UserManager` in `Users.h`
- **Req 1.2:** Save passwords as a hash, never as plain text. `hashPassword()`
- **Req 1.3:** Log in with at most 3 attempts. `App::loginScreen()`
- **Req 1.4:** Show a menu based on the user's role. `App::mainMenu()`
- **Req 1.5:** Admin adds, removes, re-roles users and resets passwords. `App::manageUsers()`
- **Req 1.6:** Save and load accounts from `data/users.txt`. `UserManager::save()`, `load()`

### Feature 2: Managing family members

- **Req 2.1:** Add a person with name, gender, birth / death year, city, occupation. `FamilyTree::addPerson()`
- **Req 2.2:** Give every person a unique ID and index them in hash maps by ID and by name. `indexName()`
- **Req 2.3:** Edit a person's details, with checks against parents' and children's birth years. `FamilyTree::editPerson()`
- **Req 2.4:** Delete a person and remove every link to them. `FamilyTree::deletePerson()`
- **Req 2.5:** Validate input (years, gender, empty fields). `readInt()`, `readGender()`, `readRequired()`

### Feature 3: Building relationships

- **Req 3.1:** Link a parent to a child (father or mother chosen from the parent's gender). `FamilyTree::setParent()`
- **Req 3.2:** Reject a parent who is not at least 12 years older than the child.
- **Req 3.3:** Reject links that would create a cycle (a person becoming their own ancestor), using a recursive search. `isDescendant()`
- **Req 3.4:** Link and unlink spouses. `setSpouse()`, `removeSpouse()`
- **Req 3.5:** Reject marriages between ancestors / descendants and close blood relatives (siblings, uncle / niece).

### Feature 4: Viewing the family tree

- **Req 4.1:** Print the whole family, one block per family line. `printWholeFamily()`, `listRoots()`
- **Req 4.2:** Print the tree below any person, recursively. `printTree()`
- **Req 4.3:** Show a person's full profile. `printProfile()`
- **Req 4.4:** Show the family generation by generation (level-order, BFS). `generationView()`
- **Req 4.5:** Move from relative to relative with back / forward buttons. `App::profileBrowser()`

### Feature 5: Exploring ancestry and relatives

- **Req 5.1:** List all ancestors with labels (father, grandmother, great-grandfather…). `printAncestors()`
- **Req 5.2:** Count descendants recursively and list them with an iterative stack. `countDescendants()`, `listDescendantsIterative()`
- **Req 5.3:** List siblings (including half-siblings) and first cousins. `printSiblings()`, `printCousins()`
- **Req 5.4:** Name the relationship between any two people (cousin, aunt, in-law…). `relationship()`
- **Req 5.5:** Show the shortest chain of relations between two people. `RelationGraph::shortestPath()`
- **Req 5.6:** Find separate, unconnected family groups. `RelationGraph::components()`

### Feature 6: Searching, sorting and filtering

- **Req 6.1:** Find a person by exact name through the hash map. `findByExactName()`
- **Req 6.2:** Find people by part of a name with linear search. `linearSearchByName()`
- **Req 6.3:** Find a person by ID with merge sort followed by recursive binary search. `App::findById()`
- **Req 6.4:** Sort members by name (bubble), birth year (insertion) or age (merge). `App::sortedList()`
- **Req 6.5:** Filter by city, by birth-year range, or living members only. `App::filterMembers()`

### Feature 7: Statistics and reports

- **Req 7.1:** Count members, living / deceased, male / female, couples, family lines. `printStatistics()`
- **Req 7.2:** Find the oldest and youngest living members and the average age.
- **Req 7.3:** Find the most common city using a hash map of counts.
- **Req 7.4:** Export statistics and the whole tree to `data/family_report.txt`. `exportReport()`

### Feature 8: Member requests

- **Req 8.1:** A Viewer submits a request to add a new person. `App::submitRequest()`
- **Req 8.2:** Requests wait in a first-in, first-out queue and are saved to a file. `requests_`, `saveRequests()`
- **Req 8.3:** An Editor or Admin approves (person is added and linked) or rejects each request in order. `App::processRequests()`

### Feature 9: Undo, history and activity log

- **Req 9.1:** Save a snapshot of the tree before every change on a stack. `App::snapshot()`
- **Req 9.2:** Undo the most recent change, repeatedly. `App::undoLast()`
- **Req 9.3:** Record every action with time and user in a log (memory + `data/activity_log.txt`). `logAction()`
- **Req 9.4:** Admin views the log newest-first or oldest-first. `App::viewLog()`

### Feature 10: Family gathering host rotation

- **Req 10.1:** Put every living married couple into a circular rotation. `App::rebuildRotation()`
- **Req 10.2:** Show this month's host and the full order. `App::hostRotation()`
- **Req 10.3:** Editors move to the next host; after the last couple it wraps to the first.

### Feature 11: File handling

- **Req 11.1:** Save the tree to `data/family_data.txt` after every change. `saveToFile()`
- **Req 11.2:** Load the tree on start-up in two passes (people first, then links). `deserialize()`
- **Req 11.3:** Admin imports any family file; on error the previous tree is restored. `App::importData()`
- **Req 11.4:** Report clear error messages for broken files (wrong field count, bad numbers, duplicates).

---

## 5. Where each DSA concept is used

| Course topic | Where it is used | File |
|--------------|------------------|------|
| Arrays | Arrays of `Person*` for sorting and searching; array-based stack and queue | `Algorithms.h`, `main.cpp`, `DataStructures.h` |
| Singly linked list | Each person's list of children; master list of people; hash map buckets; user name index | `DataStructures.h`, `Person.h`, `FamilyTree.cpp` |
| Doubly linked list | Activity log (read forwards or backwards); profile browser back / forward | `main.cpp` |
| Circular linked list | Family gathering host rotation | `main.cpp` |
| Stack (array) | Iterative depth-first listing of descendants | `FamilyTree.cpp` |
| Stack (linked list) | Undo stack; rebuilding the BFS path in order | `main.cpp`, `RelationGraph.h` |
| Queue (array) | Breadth-first generation view; BFS for ancestors and shortest path | `FamilyTree.cpp`, `RelationGraph.h` |
| Queue (linked list) | Pending member requests (first come, first served) | `main.cpp` |
| Recursion | Printing the tree, ancestors, counting descendants, tree height, cycle check, merge sort, binary search, graph DFS | `FamilyTree.cpp`, `Algorithms.h`, `RelationGraph.h` |
| Sorting | Bubble sort (name), insertion sort (birth year), merge sort (age, ID) | `Algorithms.h` |
| Searching | Linear search (part of a name), binary search (ID) | `Algorithms.h` |
| Trees | The family itself is an N-ary tree of `Person` nodes | `Person.h`, `FamilyTree.cpp` |
| Graphs | Family as an undirected graph (adjacency list); BFS shortest chain, DFS connected groups | `RelationGraph.h` |
| Hash maps | ID → person, name → IDs, username → account, city counts, visited sets in BFS | `DataStructures.h` and everywhere |
| File handling | Family data, users, requests, activity log, report | `FamilyTree.cpp`, `Users.h`, `main.cpp` |
| Classes with nodes | `SNode`, `DNode`, `HashEntry`, `Person`, `Edge` | all headers |
| Time complexity | Comments on every function, a table in the program (menu option) and below | all files |

---

## 6. Time complexity analysis

Notation: **n** = number of people, **V/E** = graph vertices/edges, **d** = number of descendants, **a** = number of ancestors, **r** = pending requests, **h** = browsing history length, **c** = number of couples.

| Operation | Data structure / algorithm | Time | Space |
|-----------|----------------------------|------|-------|
| Find person by ID | Hash map with chaining | O(1) average, O(n) worst | O(n) |
| Find by exact name | Hash map | O(1) average | O(n) |
| Search by part of a name | Linear search | O(n) | O(n) |
| Find by ID via sorting | Merge sort + binary search | O(n log n) + O(log n) | O(n) |
| Sort by name | Bubble sort (stops early if sorted) | O(n²), best O(n) | O(1) |
| Sort by birth year | Insertion sort | O(n²), best O(n) | O(1) |
| Sort by age | Merge sort | O(n log n) | O(n) |
| Add person | Hash map insert + list append | O(1) average | O(1) |
| Link parent with cycle check | Recursive tree search | O(d) | O(depth) |
| Delete person | Unlink from lists and hash maps | O(n) | O(1) |
| Print tree / count descendants | Recursive pre-order DFS | O(n) | O(depth) |
| Ancestors | Recursion | O(a) | O(depth) |
| Generation view | BFS with array queue | O(n) | O(n) |
| Descendant listing | Iterative DFS with array stack | O(n) | O(n) |
| Relationship finder | Two upward BFS passes + hash map | O(a₁ + a₂) | O(a₁ + a₂) |
| Shortest relation chain | Graph BFS | O(V + E) | O(V) |
| Family groups | Graph DFS | O(V + E) | O(V) |
| Undo | Stack of snapshots | O(n) per change | O(n) per snapshot |
| Member requests | Linked queue | O(1) enqueue / dequeue | O(r) |
| Back / forward | Doubly linked list | O(1) | O(h) |
| Next host | Circular linked list | O(1) | O(c) |
| Save / load | File handling, two-pass load | O(n) | O(n) |
| Hash map resize | Rehash all entries | O(n), amortised O(1) per insert | O(n) |

---

## 7. File formats

### `demo_data.txt` / `data/family_data.txt`

One person per line, fields separated by `|`:

```
id|name|gender|birthYear|deathYear|city|occupation|fatherId|motherId|spouseId
3|Tariq Khan|M|1955|0|Peshawar|Retired Army Officer|1|2|4
```

- `deathYear` of `0` means living.
- `fatherId`, `motherId` and `spouseId` of `0` mean none.
- Lines starting with `#` are comments.
- People can appear in any order because loading happens in two passes.

### `data/users.txt`

```
username|passwordHash|role
```

Role: `0` = Admin, `1` = Editor, `2` = Viewer.

### `data/requests.txt`

```
id|from|name|gender|birth|city|occupation|fatherId|motherId|note
```

### `data/activity_log.txt`

```
date time | user | action
```

---

## 8. Notes and limitations

- Passwords are hashed with djb2 and a fixed salt to demonstrate hashing. This keeps them out of plain text but is **not** a secure password hash for real systems (that would need bcrypt or Argon2).
- Undo restores a full snapshot of the tree. This is simple and always correct, at the cost of O(n) memory per change.
- Spouse links allow one current spouse per person, of the opposite gender.
- Birth and death are stored as years only.