#pragma once
#include <string>
#include <functional>
#include "models/User.h"

// Page index constants
constexpr int PAGE_LOGIN           = 0;
constexpr int PAGE_DASHBOARD       = 1;
constexpr int PAGE_TENDERS         = 2;
constexpr int PAGE_SUBMIT_BID      = 3;
constexpr int PAGE_CREATE_TENDER   = 4;
constexpr int PAGE_EVALUATE        = 5;
constexpr int PAGE_ADMIN           = 6;
constexpr int PAGE_AUDIT           = 7;

// Shared application state passed (by reference) to all screens
struct AppContext {
    // --- Session ---
    User        currentUser;
    bool        isLoggedIn      = false;

    // --- Navigation ---
    int         currentPage     = PAGE_LOGIN;
    int         sidebarSelected = 0;
    int         selectedTenderId= -1;   // tender chosen in browse view

    // --- Status messages ---
    std::string statusMsg;
    bool        statusIsError   = false;

    // Callbacks set in main.cpp
    std::function<void(int)> navigate;   // change page
    std::function<void()>    refresh;    // post a UI refresh event
};
