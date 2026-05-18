#pragma once
#include <string>
#include <vector>
#include "models/User.h"
#include "structures/LinkedList.h"

// Manages authentication, registration, session, and certification workflow.
// Persists all user records to users.dat on every mutation.
class AuthEngine {
public:
    AuthEngine();
    ~AuthEngine() = default;

    // --- Authentication ------------------------------------------
    bool        login(const std::string& email, const std::string& pwd);
    bool        registerUser(const std::string& name,
                             const std::string& email,
                             const std::string& pwd);
    void        logout();

    // --- Session -------------------------------------------------
    bool        isLoggedIn()    const { return loggedIn_; }
    const User& currentUser()   const { return *current_; }
    User*       currentUserPtr()      { return current_;  }

    // --- User queries -------------------------------------------
    User*       findByEmail(const std::string& email);
    User*       findById(int id);
    LinkedList<User>& users()   { return users_; }

    // --- Certification ------------------------------------------
    bool        requestCertification(int userId);
    bool        approveCertification(int userId);
    bool        rejectCertification(int userId);

    // --- Persistence --------------------------------------------
    void        loadUsers();
    void        saveUsers() const;
    void        createDemoUsers();

    int         userCount() const { return users_.size(); }

private:
    LinkedList<User> users_;
    User*            current_  = nullptr;
    bool             loggedIn_ = false;
    int              nextId_   = 1;
};
