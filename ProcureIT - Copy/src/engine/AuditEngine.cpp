#include "engine/AuditEngine.h"
#include "Utils.h"
#include <fstream>
#include <sstream>

AuditEngine::AuditEngine(const std::string& logPath)
    : logPath_(logPath) {}

void AuditEngine::logAction(const std::string& username,
                              const std::string& role,
                              const std::string& action) {
    std::ofstream f(logPath_, std::ios::app);
    if (!f.is_open()) return;
    f << "[" << getCurrentTimestamp() << "]"
      << " USER:"   << username
      << " ROLE:"   << role
      << " ACTION:" << action
      << "\n";
}

std::vector<AuditEntry> AuditEngine::readLog() const {
    std::vector<AuditEntry> entries;
    std::ifstream f(logPath_);
    if (!f.is_open()) return entries;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        AuditEntry e;
        e.raw = line;
        // Parse: [timestamp] USER:x ROLE:y ACTION:z
        size_t tsEnd = line.find(']');
        if (tsEnd != std::string::npos)
            e.timestamp = line.substr(1, tsEnd - 1);

        auto extract = [&](const std::string& key) -> std::string {
            size_t pos = line.find(key);
            if (pos == std::string::npos) return "";
            pos += key.size();
            size_t end = line.find(' ', pos);
            if (end == std::string::npos) return line.substr(pos);
            return line.substr(pos, end - pos);
        };
        e.username = extract("USER:");
        e.role     = extract("ROLE:");
        e.action   = extract("ACTION:");
        entries.push_back(e);
    }
    return entries;
}

int AuditEngine::categorise(const std::string& action) {
    // 2 = red (error), 1 = yellow (warn), 0 = green (success)
    if (action.find("FAILED")    != std::string::npos) return 2;
    if (action.find("DENIED")    != std::string::npos) return 2;
    if (action.find("ERROR")     != std::string::npos) return 2;
    if (action.find("REQUEST")   != std::string::npos) return 1;
    if (action.find("DRAFT")     != std::string::npos) return 1;
    if (action.find("PENDING")   != std::string::npos) return 1;
    if (action.find("URGENT")    != std::string::npos) return 1;
    return 0;
}

void AuditEngine::addEvaluator(int userId) {
    if (!evalQueue_.full())
        evalQueue_.enqueue(userId);
}

int AuditEngine::nextEvaluator() {
    if (evalQueue_.empty()) return -1;
    return evalQueue_.rotate();
}

int AuditEngine::popReviewTender() {
    if (reviewDeque_.empty()) return -1;
    int id = reviewDeque_.front();
    reviewDeque_.popFront();
    return id;
}
