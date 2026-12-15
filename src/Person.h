// =====================================================================
//  Person.h - the node class of the family tree.
//  Each Person is a node in an N-ary tree: it points up to its father and
//  mother, sideways to its spouse, and down to its children through a
//  singly linked list of child pointers.
// =====================================================================
#ifndef PERSON_H
#define PERSON_H

#include <string>
#include "DataStructures.h"

const int CURRENT_YEAR = 2026;

class Person {
public:
    int id;
    std::string name;
    char gender;             // 'M' or 'F'
    int birthYear;
    int deathYear;           // 0 = living
    std::string city;
    std::string occupation;

    Person* father;
    Person* mother;
    Person* spouse;
    SinglyLinkedList<Person*> children;

    Person(int id_, const std::string& name_, char gender_, int birth_, int death_,
           const std::string& city_, const std::string& occ_)
        : id(id_), name(name_), gender(gender_), birthYear(birth_), deathYear(death_),
          city(city_), occupation(occ_), father(nullptr), mother(nullptr), spouse(nullptr) {}

    bool isAlive() const { return deathYear == 0; }
    // Age today, or age at death
    int age() const { return (isAlive() ? CURRENT_YEAR : deathYear) - birthYear; }
};

#endif
