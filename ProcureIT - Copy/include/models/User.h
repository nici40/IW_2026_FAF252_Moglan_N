#pragma once
#include <string>

enum class Role { REGULAR = 0, CERTIFIED = 1, ADMIN = 2 };

struct User {
    int         id                  = 0;
    std::string name;
    std::string email;
    std::string passwordHash;       // djb2 hash stored as decimal string
    Role        role                = Role::REGULAR;
    bool        certificationPending= false;
    std::string registrationDate;
};
