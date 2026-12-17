// =====================================================================
//  RelationGraph.h - the family as an undirected graph.
//  Vertices = people, edges = parent/child and spouse links.
//  Stored as an adjacency list: HashMap<id, SinglyLinkedList<Edge>>.
//    - BFS  : shortest chain of relations between two people   O(V + E)
//    - DFS  : connected family groups (recursive)               O(V + E)
// =====================================================================
#ifndef RELATION_GRAPH_H
#define RELATION_GRAPH_H

#include <iostream>
#include <string>
#include "FamilyTree.h"

struct Edge {
    int to;
    std::string label;      // how "to" is related to the vertex that owns this edge
};

class RelationGraph {
    HashMap<int, SinglyLinkedList<Edge>> adj_;
    const FamilyTree& tree_;
    int edges_;

    void addEdge(int from, int to, const std::string& label) {
        SinglyLinkedList<Edge>* list = adj_.get(from);
        if (!list) { adj_.put(from, SinglyLinkedList<Edge>()); list = adj_.get(from); }
        list->pushBack(Edge{to, label});
        edges_++;
    }

    void dfs(int v, HashMap<int, int>& comp, int c, int& size) const {   // recursive DFS
        comp.put(v, c);
        size++;
        SinglyLinkedList<Edge>* list = adj_.get(v);
        if (!list) return;
        for (SNode<Edge>* e = list->head(); e; e = e->next)
            if (!comp.contains(e->data.to)) dfs(e->data.to, comp, c, size);
    }

public:
    explicit RelationGraph(const FamilyTree& t) : tree_(t), edges_(0) {
        for (SNode<Person*>* n = t.people().head(); n; n = n->next) {
            Person* p = n->data;
            if (!adj_.contains(p->id)) adj_.put(p->id, SinglyLinkedList<Edge>());
            Person* par[2] = { p->father, p->mother };
            for (Person* q : par) {
                if (!q) continue;
                addEdge(p->id, q->id, q->gender == 'M' ? "father" : "mother");
                addEdge(q->id, p->id, p->gender == 'M' ? "son" : "daughter");
            }
            if (p->spouse && p->id < p->spouse->id) {
                addEdge(p->id, p->spouse->id, p->spouse->gender == 'M' ? "husband" : "wife");
                addEdge(p->spouse->id, p->id, p->gender == 'M' ? "husband" : "wife");
            }
        }
    }

    int vertexCount() const { return adj_.size(); }
    int edgeCount() const { return edges_ / 2; }

    // Breadth-first search for the shortest chain of relations
    void shortestPath(int from, int to) const {
        Person* a = tree_.find(from);
        Person* b = tree_.find(to);
        if (!a || !b) { std::cout << "  Person not found.\n"; return; }
        HashMap<int, int> parent;          // vertex -> previous vertex
        HashMap<int, std::string> how;     // vertex -> label of edge used to reach it
        ArrayQueue<int> q;
        parent.put(from, -1);
        q.enqueue(from);
        while (!q.empty()) {
            int v = q.dequeue();
            if (v == to) break;
            SinglyLinkedList<Edge>* list = adj_.get(v);
            if (!list) continue;
            for (SNode<Edge>* e = list->head(); e; e = e->next) {
                if (parent.contains(e->data.to)) continue;
                parent.put(e->data.to, v);
                how.put(e->data.to, e->data.label);
                q.enqueue(e->data.to);
            }
        }
        if (!parent.contains(to)) {
            std::cout << "  No connection between " << describe(a) << " and " << describe(b) << ".\n";
            return;
        }
        // rebuild the path backwards using a stack, then print it forwards
        LinkedStack<int> path;
        for (int v = to; v != -1; v = *parent.get(v)) path.push(v);
        int steps = path.size() - 1;
        int prev = path.pop();
        std::cout << "  " << tree_.find(prev)->name;
        while (!path.empty()) {
            int v = path.pop();
            std::cout << "\n    -> whose " << *how.get(v) << " is " << tree_.find(v)->name;
        }
        std::cout << "\n  Degrees of separation: " << steps << "\n";
    }

    // Count separate family groups using recursive DFS
    void components() const {
        HashMap<int, int> comp;
        int c = 0;
        adj_.forEach([&](const int& v, const SinglyLinkedList<Edge>&) {
            if (comp.contains(v)) return;
            int size = 0;
            dfs(v, comp, ++c, size);
            std::cout << "  Group " << c << ": " << size << " members (contains "
                      << describe(tree_.find(v)) << ")\n";
        });
        std::cout << "  Total separate family groups: " << c << "\n";
    }
};

#endif
