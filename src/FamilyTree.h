// =====================================================================
//  FamilyTree.h - the core of the system.
//  Stores every Person, links them as an N-ary family tree, and offers
//  recursive / iterative traversals, relationship finding, statistics,
//  searching, sorting and file handling.
// =====================================================================
#ifndef FAMILY_TREE_H
#define FAMILY_TREE_H

#include <string>
#include "DataStructures.h"
#include "Person.h"

class FamilyTree {
    HashMap<int, Person*> byId_;                          // id -> person        O(1)
    HashMap<std::string, SinglyLinkedList<int>> byName_;  // lower name -> ids   O(1)
    SinglyLinkedList<Person*> people_;                    // master list (insertion order)
    int nextId_;

    void indexName(Person* p);
    void unindexName(Person* p);
    bool isDescendant(Person* ancestor, Person* target) const;           // recursive
    void printTreeRec(Person* p, const std::string& prefix, bool last, int depth, int maxDepth) const;
    void printAncestorsRec(Person* p, int level) const;
    int  ancestorDepths(Person* p, HashMap<int, int>& depth) const;       // BFS upwards

public:
    FamilyTree();
    ~FamilyTree();
    FamilyTree(const FamilyTree&) = delete;
    FamilyTree& operator=(const FamilyTree&) = delete;

    // ---------- basic management ----------
    int count() const { return people_.size(); }
    Person* find(int id) const;
    SinglyLinkedList<int>* findByExactName(const std::string& name) const;
    Person* addPerson(const std::string& name, char gender, int birth, int death,
                      const std::string& city, const std::string& occ, int forcedId = -1);
    std::string setParent(int childId, int parentId);     // "" on success, else error message
    std::string setSpouse(int a, int b);
    std::string removeSpouse(int a);
    std::string editPerson(int id, const std::string& name, int birth, int death,
                           const std::string& city, const std::string& occ);
    bool deletePerson(int id);
    void clear();

    // ---------- traversals & views ----------
    int  toArray(Person** out) const;                      // copy all pointers into an array
    void listRoots(SinglyLinkedList<Person*>& out) const;
    void printTree(Person* root, int maxDepth = 100) const;   // recursive pre-order
    void printWholeFamily() const;
    void printAncestors(Person* p) const;                     // recursive
    int  countDescendants(Person* p) const;                   // recursive
    int  generations(Person* p) const;                        // recursive height
    void generationView(Person* root) const;                  // BFS with ArrayQueue
    void listDescendantsIterative(Person* root) const;        // DFS with ArrayStack
    void printSiblings(Person* p) const;
    void printCousins(Person* p) const;
    std::string relationship(Person* a, Person* b) const;     // "b is a's ...", "" if not related
    void printProfile(Person* p) const;
    void printStatistics() const;

    // ---------- file handling ----------
    std::string serialize() const;
    bool deserialize(const std::string& text, std::string& error);
    bool saveToFile(const std::string& file) const;
    bool loadFromFile(const std::string& file, std::string& error);
    bool exportReport(const std::string& file) const;

    const SinglyLinkedList<Person*>& people() const { return people_; }
};

std::string describe(const Person* p);   // "Name (#id)"

#endif
