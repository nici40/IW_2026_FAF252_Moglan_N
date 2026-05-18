#pragma once
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <string>
#include "AppContext.h"
#include "Utils.h"

using namespace ftxui;

// --- Colour palette --------------------------------------------------
inline Element statusBadge(const std::string& s) {
    if (s == "DRAFT")      return text(" DRAFT ")      | color(Color::GrayLight);
    if (s == "PUBLISHED")  return text(" PUBLISHED ")  | color(Color::Green);
    if (s == "EVALUATION") return text(" EVALUATION ") | color(Color::Yellow);
    if (s == "AWARDED")    return text(" AWARDED ")    | color(Color::Blue);
    if (s == "ARCHIVED")   return text(" ARCHIVED ")   | color(Color::GrayDark);
    return text(s);
}

inline Element roleBadge(Role r) {
    switch (r) {
        case Role::ADMIN:     return text("[ADMIN]")     | color(Color::Red);
        case Role::CERTIFIED: return text("[CERTIFIED]") | color(Color::Yellow);
        default:              return text("[REGULAR]")   | color(Color::GrayLight);
    }
}

// --- Top bar ---------------------------------------------------------
inline Element makeTopBar(const AppContext& ctx) {
    auto logo    = text(" ProcureIT ") | bold | color(Color::Cyan);
    std::string userInfo;
    if (ctx.isLoggedIn) {
        userInfo = " " + ctx.currentUser.name + "  "
                   + roleToString(ctx.currentUser.role) + " ";
    }
    auto user    = text(userInfo) | color(Color::White);
    auto clock   = text(" " + getCurrentTimestamp() + " ") | color(Color::GrayLight);
    return hbox({
        logo,
        separator(),
        filler(),
        user,
        filler(),
        separator(),
        clock,
    }) | bgcolor(Color::Black) | bold;
}

// --- Bottom bar ------------------------------------------------------
inline Element makeBottomBar(const std::string& shortcuts) {
    return hbox({
        text(" " + shortcuts + " ") | color(Color::GrayLight),
        filler(),
    }) | bgcolor(Color::Black);
}

// --- Section title ---------------------------------------------------
inline Element sectionTitle(const std::string& title) {
    return text(" " + title + " ") | bold | color(Color::Cyan);
}

// --- Error / success banners ----------------------------------------
inline Element errorBox(const std::string& msg) {
    if (msg.empty()) return text("");
    return hbox({ text(" ✗ " + msg + " ") | color(Color::Red) });
}

inline Element successBox(const std::string& msg) {
    if (msg.empty()) return text("");
    return hbox({ text(" ✓ " + msg + " ") | color(Color::Green) });
}

// --- Table helpers ---------------------------------------------------
inline Element tableHeader(const std::vector<std::pair<std::string,int>>& cols) {
    Elements cells;
    for (auto& [label, w] : cols)
        cells.push_back(text(padRight(label, w)) | bold | color(Color::Cyan));
    return hbox(cells) | bgcolor(Color::Black);
}

inline std::string fmtRow(const std::vector<std::pair<std::string,int>>& cols) {
    std::string row;
    for (auto& [val, w] : cols) row += padRight(val, w);
    return row;
}
