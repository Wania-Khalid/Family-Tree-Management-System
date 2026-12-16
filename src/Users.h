// =====================================================================
//  Users.h - user accounts, roles and login.
//  Three types of users:
//    ADMIN   - full control, manages user accounts and approves requests
//    EDITOR  - family member who maintains the tree (add / edit / link)
//    VIEWER  - guest who can browse, search and send requests
//  Accounts are kept in a HashMap<username, User> and saved to a file.
//  Passwords are stored as a djb2 hash, never as plain text.
// =====================================================================
#ifndef USERS_H
#define USERS_H

#include <string>
#include <fstream>
#include <iostream>
#include "DataStructures.h"

enum Role { ADMIN = 0, EDITOR = 1, VIEWER = 2 };

inline std::string roleName(Role r) {
    return r == ADMIN ? "Admin" : (r == EDITOR ? "Editor" : "Viewer");
}

inline std::string hashPassword(const std::string& pw) {
    return std::to_string(hashKey("ftms-salt:" + pw));
}

struct User {
    std::string username;
    std::string passHash;
    Role role;
};

class UserManager {
    HashMap<std::string, User> users_;
    std::string file_;

public:
    explicit UserManager(const std::string& file) : file_(file) {}

    // users.txt line: username|passwordHash|role(0,1,2)
    bool load() {
        std::ifstream in(file_);
        if (!in) return false;
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            size_t a = line.find('|'), b = line.find('|', a + 1);
            if (a == std::string::npos || b == std::string::npos) continue;
            User u{ line.substr(0, a), line.substr(a + 1, b - a - 1), (Role)(line[b + 1] - '0') };
            if (u.role < ADMIN || u.role > VIEWER) continue;
            users_.put(u.username, u);
        }
        return users_.size() > 0;
    }

    bool save() const {
        std::ofstream out(file_);
        if (!out) return false;
        out << "# username|passwordHash|role (0=Admin, 1=Editor, 2=Viewer)\n";
        users_.forEach([&](const std::string&, const User& u) {
            out << u.username << '|' << u.passHash << '|' << (int)u.role << '\n';
        });
        return true;
    }

    // Default accounts, created only if no users file exists yet
    void createDefaults() {
        addUser("admin", "admin123", ADMIN);
        addUser("editor", "editor123", EDITOR);
        addUser("guest", "guest123", VIEWER);
        save();
    }

    const User* login(const std::string& name, const std::string& pw) const {
        User* u = users_.get(name);
        if (u && u->passHash == hashPassword(pw)) return u;
        return nullptr;
    }

    bool addUser(const std::string& name, const std::string& pw, Role r) {
        if (name.empty() || pw.size() < 4 || users_.contains(name)) return false;
        users_.put(name, User{ name, hashPassword(pw), r });
        return true;
    }
    bool removeUser(const std::string& name) { return users_.remove(name); }
    bool changeRole(const std::string& name, Role r) {
        User* u = users_.get(name);
        if (!u) return false;
        u->role = r;
        return true;
    }
    bool changePassword(const std::string& name, const std::string& pw) {
        User* u = users_.get(name);
        if (!u || pw.size() < 4) return false;
        u->passHash = hashPassword(pw);
        return true;
    }
    int countAdmins() const {
        int n = 0;
        users_.forEach([&](const std::string&, const User& u) { if (u.role == ADMIN) n++; });
        return n;
    }
    const User* get(const std::string& name) const { return users_.get(name); }
    void list() const {
        users_.forEach([](const std::string&, const User& u) {
            std::cout << "  - " << u.username << "  [" << roleName(u.role) << "]\n";
        });
    }
};

#endif
