// =====================================================================
//  Algorithms.h - sorting and searching on arrays of Person pointers.
//    Bubble sort      - by name           O(n^2)
//    Insertion sort   - by birth year     O(n^2), fast on nearly sorted data
//    Merge sort       - by id or by age   O(n log n)  (recursive)
//    Linear search    - partial name      O(n)
//    Binary search    - by id on a sorted array, recursive  O(log n)
// =====================================================================
#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <string>
#include "Person.h"

inline std::string toLower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    return s;
}

// ---- Bubble sort by name (A to Z) ----
inline void bubbleSortByName(Person** a, int n) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            if (toLower(a[j]->name) > toLower(a[j + 1]->name)) {
                Person* t = a[j]; a[j] = a[j + 1]; a[j + 1] = t;
                swapped = true;
            }
        }
        if (!swapped) break;   // already sorted: best case O(n)
    }
}

// ---- Insertion sort by birth year (oldest first) ----
inline void insertionSortByBirthYear(Person** a, int n) {
    for (int i = 1; i < n; i++) {
        Person* key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j]->birthYear > key->birthYear) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

// ---- Merge sort (recursive), generic comparator ----
template <typename Cmp>
void mergeParts(Person** a, Person** tmp, int lo, int mid, int hi, Cmp less) {
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) tmp[k++] = less(a[j], a[i]) ? a[j++] : a[i++];
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (int x = lo; x <= hi; x++) a[x] = tmp[x];
}
template <typename Cmp>
void mergeSortRec(Person** a, Person** tmp, int lo, int hi, Cmp less) {
    if (lo >= hi) return;                       // base case
    int mid = (lo + hi) / 2;
    mergeSortRec(a, tmp, lo, mid, less);        // sort left half
    mergeSortRec(a, tmp, mid + 1, hi, less);    // sort right half
    mergeParts(a, tmp, lo, mid, hi, less);      // merge
}
template <typename Cmp>
void mergeSort(Person** a, int n, Cmp less) {
    if (n < 2) return;
    Person** tmp = new Person*[n];
    mergeSortRec(a, tmp, 0, n - 1, less);
    delete[] tmp;
}

// ---- Linear search: every person whose name contains the text ----
// Returns how many matches were written into out[]
inline int linearSearchByName(Person** a, int n, const std::string& text, Person** out) {
    std::string t = toLower(text);
    int found = 0;
    for (int i = 0; i < n; i++)
        if (toLower(a[i]->name).find(t) != std::string::npos) out[found++] = a[i];
    return found;
}

// ---- Binary search by id (array must be sorted by id), recursive ----
inline int binarySearchById(Person** a, int lo, int hi, int id) {
    if (lo > hi) return -1;                     // base case: not found
    int mid = lo + (hi - lo) / 2;
    if (a[mid]->id == id) return mid;
    if (a[mid]->id < id) return binarySearchById(a, mid + 1, hi, id);
    return binarySearchById(a, lo, mid - 1, id);
}

#endif
