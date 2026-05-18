#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include "models/User.h"
#include "models/Tender.h"
#include "models/Bid.h"

// --- Time ------------------------------------------------------------
inline std::string getCurrentTimestamp() {
    auto now  = std::chrono::system_clock::now();
    auto tt   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

inline std::string getCurrentDate() {
    return getCurrentTimestamp().substr(0, 10);
}

// --- Password hash (djb2) -------------------------------------------
inline uint64_t djb2Hash(const std::string& str) {
    uint64_t hash = 5381;
    for (unsigned char c : str)
        hash = ((hash << 5) + hash) + static_cast<uint64_t>(c);
    return hash;
}

inline std::string hashPassword(const std::string& pwd) {
    return std::to_string(djb2Hash(pwd));
}

// --- String utilities -----------------------------------------------
inline std::string padRight(const std::string& s, int width) {
    if ((int)s.size() >= width) return s.substr(0, width - 1) + " ";
    return s + std::string(width - (int)s.size(), ' ');
}

inline std::string padLeft(const std::string& s, int width) {
    if ((int)s.size() >= width) return s.substr(0, width);
    return std::string(width - (int)s.size(), ' ') + s;
}

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// --- CSV helpers (std::vector allowed for I/O utilities) -----------
inline std::string csvEscape(const std::string& s) {
    bool needsQuoting = s.find_first_of(",\"\n\r") != std::string::npos;
    if (!needsQuoting) return s;
    std::string out = "\"";
    for (char c : s) { if (c == '"') out += '"'; out += c; }
    out += '"';
    return out;
}

inline std::vector<std::string> csvSplit(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQ = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (inQ && i + 1 < line.size() && line[i+1] == '"') { field += '"'; ++i; }
            else inQ = !inQ;
        } else if (c == ',' && !inQ) { fields.push_back(field); field.clear(); }
        else field += c;
    }
    fields.push_back(field);
    return fields;
}

// --- Enum conversions -----------------------------------------------
inline std::string roleToString(Role r) {
    switch (r) {
        case Role::REGULAR:   return "REGULAR";
        case Role::CERTIFIED: return "CERTIFIED";
        case Role::ADMIN:     return "ADMIN";
    }
    return "REGULAR";
}

inline Role stringToRole(const std::string& s) {
    if (s == "CERTIFIED") return Role::CERTIFIED;
    if (s == "ADMIN")     return Role::ADMIN;
    return Role::REGULAR;
}

inline std::string statusToString(TenderStatus s) {
    switch (s) {
        case TenderStatus::DRAFT:      return "DRAFT";
        case TenderStatus::PUBLISHED:  return "PUBLISHED";
        case TenderStatus::EVALUATION: return "EVALUATION";
        case TenderStatus::AWARDED:    return "AWARDED";
        case TenderStatus::ARCHIVED:   return "ARCHIVED";
    }
    return "DRAFT";
}

inline TenderStatus stringToStatus(const std::string& s) {
    if (s == "PUBLISHED")  return TenderStatus::PUBLISHED;
    if (s == "EVALUATION") return TenderStatus::EVALUATION;
    if (s == "AWARDED")    return TenderStatus::AWARDED;
    if (s == "ARCHIVED")   return TenderStatus::ARCHIVED;
    return TenderStatus::DRAFT;
}

// --- Composite score formula ----------------------------------------
inline double computeCompositeScore(double offeredPrice, double qualityScore,
                                    double deliveryDays,
                                    double wPrice, double wQuality, double wDelivery) {
    if (offeredPrice <= 0.0 || deliveryDays <= 0.0) return 0.0;
    return (wPrice / offeredPrice) * 100.0 * wPrice
         + qualityScore * wQuality
         + (1.0 / deliveryDays) * 100.0 * wDelivery;
}

// --- CSV serialization ----------------------------------------------
inline std::string serializeUser(const User& u) {
    std::ostringstream ss;
    ss << u.id << ","
       << csvEscape(u.name) << ","
       << csvEscape(u.email) << ","
       << csvEscape(u.passwordHash) << ","
       << static_cast<int>(u.role) << ","
       << (u.certificationPending ? 1 : 0) << ","
       << csvEscape(u.registrationDate);
    return ss.str();
}

inline User deserializeUser(const std::vector<std::string>& f) {
    User u;
    if (f.size() < 7) return u;
    try { u.id = std::stoi(f[0]); } catch (...) {}
    u.name                = f[1];
    u.email               = f[2];
    u.passwordHash        = f[3];
    try { u.role = static_cast<Role>(std::stoi(f[4])); } catch (...) {}
    u.certificationPending = (f[5] == "1");
    u.registrationDate     = f[6];
    return u;
}

inline std::string serializeTender(const Tender& t) {
    std::ostringstream ss;
    ss << t.id << ","
       << csvEscape(t.title) << ","
       << csvEscape(t.description) << ","
       << t.budget << ","
       << csvEscape(t.deadline) << ","
       << static_cast<int>(t.status) << ","
       << t.creatorId << ","
       << t.weightPrice << ","
       << t.weightQuality << ","
       << t.weightDelivery << ","
       << csvEscape(t.createdAt);
    return ss.str();
}

inline Tender deserializeTender(const std::vector<std::string>& f) {
    Tender t;
    if (f.size() < 11) return t;
    try { t.id           = std::stoi(f[0]); } catch (...) {}
    t.title       = f[1];
    t.description = f[2];
    try { t.budget       = std::stod(f[3]); } catch (...) {}
    t.deadline    = f[4];
    try { t.status       = static_cast<TenderStatus>(std::stoi(f[5])); } catch (...) {}
    try { t.creatorId    = std::stoi(f[6]); } catch (...) {}
    try { t.weightPrice  = std::stod(f[7]); } catch (...) {}
    try { t.weightQuality= std::stod(f[8]); } catch (...) {}
    try { t.weightDelivery= std::stod(f[9]); } catch (...) {}
    t.createdAt   = f[10];
    return t;
}

inline std::string serializeBid(const Bid& b) {
    std::ostringstream ss;
    ss << b.id << ","
       << b.tenderId << ","
       << b.bidderId << ","
       << b.offeredPrice << ","
       << b.qualityScore << ","
       << b.deliveryDays << ","
       << b.compositeScore << ","
       << csvEscape(b.submittedAt) << ","
       << (b.isWinner ? 1 : 0);
    return ss.str();
}

inline Bid deserializeBid(const std::vector<std::string>& f) {
    Bid b;
    if (f.size() < 9) return b;
    try { b.id             = std::stoi(f[0]); } catch (...) {}
    try { b.tenderId       = std::stoi(f[1]); } catch (...) {}
    try { b.bidderId       = std::stoi(f[2]); } catch (...) {}
    try { b.offeredPrice   = std::stod(f[3]); } catch (...) {}
    try { b.qualityScore   = std::stod(f[4]); } catch (...) {}
    try { b.deliveryDays   = std::stod(f[5]); } catch (...) {}
    try { b.compositeScore = std::stod(f[6]); } catch (...) {}
    b.submittedAt = f[7];
    b.isWinner    = (f[8] == "1");
    return b;
}

// Format double with fixed precision
inline std::string fmtDouble(double v, int prec = 2) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(prec) << v;
    return ss.str();
}
