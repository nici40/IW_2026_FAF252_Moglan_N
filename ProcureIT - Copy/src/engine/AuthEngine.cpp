#include "engine/AuthEngine.h"
#include "Utils.h"
#include <fstream>
#include <sstream>

AuthEngine::AuthEngine() {
    loadUsers();
}

bool AuthEngine::login(const std::string& email, const std::string& pwd) {
    std::string hash = hashPassword(pwd);
    auto* node = users_.findIf([&](const User& u) {
        return u.email == email && u.passwordHash == hash;
    });
    if (!node) return false;
    current_  = &node->data;
    loggedIn_ = true;
    return true;
}

bool AuthEngine::registerUser(const std::string& name,
                               const std::string& email,
                               const std::string& pwd) {
    // Check for duplicate email
    if (users_.findIf([&](const User& u) { return u.email == email; }))
        return false;

    User u;
    u.id                   = nextId_++;
    u.name                 = name;
    u.email                = email;
    u.passwordHash         = hashPassword(pwd);
    u.role                 = Role::REGULAR;
    u.certificationPending = false;
    u.registrationDate     = getCurrentDate();

    users_.insertBack(u);
    saveUsers();
    return true;
}

void AuthEngine::logout() {
    current_  = nullptr;
    loggedIn_ = false;
}

User* AuthEngine::findByEmail(const std::string& email) {
    auto* node = users_.findIf([&](const User& u) { return u.email == email; });
    return node ? &node->data : nullptr;
}

User* AuthEngine::findById(int id) {
    auto* node = users_.findIf([&](const User& u) { return u.id == id; });
    return node ? &node->data : nullptr;
}

bool AuthEngine::requestCertification(int userId) {
    User* u = findById(userId);
    if (!u || u->role != Role::REGULAR) return false;
    u->certificationPending = true;
    saveUsers();
    return true;
}

bool AuthEngine::approveCertification(int userId) {
    User* u = findById(userId);
    if (!u || !u->certificationPending) return false;
    u->role                 = Role::CERTIFIED;
    u->certificationPending = false;
    // If this is the current user, update the session pointer data
    if (current_ && current_->id == userId) current_ = u;
    saveUsers();
    return true;
}

bool AuthEngine::rejectCertification(int userId) {
    User* u = findById(userId);
    if (!u || !u->certificationPending) return false;
    u->certificationPending = false;
    saveUsers();
    return true;
}

void AuthEngine::loadUsers() {
    std::ifstream f("users.dat");
    if (!f.is_open()) { createDemoUsers(); return; }

    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        auto fields = csvSplit(line);
        User u = deserializeUser(fields);
        if (u.id > 0) {
            users_.insertBack(u);
            if (u.id >= nextId_) nextId_ = u.id + 1;
        }
    }
    if (users_.empty()) createDemoUsers();
}

void AuthEngine::saveUsers() const {
    std::ofstream f("users.dat", std::ios::trunc);
    users_.forEach([&](const User& u) {
        f << serializeUser(u) << "\n";
    });
}

void AuthEngine::createDemoUsers() {
    // Admin
    User admin;
    admin.id                   = nextId_++;
    admin.name                 = "System Admin";
    admin.email                = "admin@procureit.gov";
    admin.passwordHash         = hashPassword("Admin123");
    admin.role                 = Role::ADMIN;
    admin.certificationPending = false;
    admin.registrationDate     = "2024-01-01";
    users_.insertBack(admin);

    // Certified
    User cert;
    cert.id                   = nextId_++;
    cert.name                 = "Alice Certified";
    cert.email                = "alice@procureit.gov";
    cert.passwordHash         = hashPassword("Cert123");
    cert.role                 = Role::CERTIFIED;
    cert.certificationPending = false;
    cert.registrationDate     = "2024-01-02";
    users_.insertBack(cert);

    // Regular
    User reg;
    reg.id                   = nextId_++;
    reg.name                 = "Bob Regular";
    reg.email                = "bob@procureit.gov";
    reg.passwordHash         = hashPassword("User123");
    reg.role                 = Role::REGULAR;
    reg.certificationPending = false;
    reg.registrationDate     = "2024-01-03";
    users_.insertBack(reg);

    saveUsers();
}
