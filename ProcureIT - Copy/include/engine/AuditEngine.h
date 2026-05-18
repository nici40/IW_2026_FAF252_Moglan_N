#pragma once
#include <string>
#include <vector>
#include "models/User.h"
#include "models/Tender.h"
#include "structures/CircularQueue.h"
#include "structures/Deque.h"

struct AuditEntry {
    std::string timestamp;
    std::string username;
    std::string role;
    std::string action;
    std::string raw;        // original formatted log line
};

// Audit log writer + evaluator rotation + urgent review queue.
// DSA used:
//   CircularQueue — round-robin evaluator rotation (capacity 5)
//   Deque         — admin urgent-review queue (front = urgent, back = normal)
class AuditEngine {
public:
    explicit AuditEngine(const std::string& logPath = "audit.log");

    // --- Audit logging ------------------------------------------
    void logAction(const std::string& username,
                   const std::string& role,
                   const std::string& action);

    // Read all log entries from disk (UI usage)
    std::vector<AuditEntry> readLog() const;

    // Colour category: 0=green(success), 1=yellow(warn), 2=red(error)
    static int   categorise(const std::string& action);

    // --- Evaluator rotation (CircularQueue<int> of user IDs) ----
    void addEvaluator   (int userId);
    int  nextEvaluator  ();         // rotate and return user ID
    int  evaluatorCount () const { return evalQueue_.size(); }
    void clearEvaluators()       { evalQueue_.clear();       }
    const CircularQueue<int>& evaluatorQueue() const { return evalQueue_; }

    // --- Urgent review queue (Deque<int> of tender IDs) ---------
    void pushUrgentTender(int tenderId) { reviewDeque_.pushFront(tenderId); }
    void pushNormalTender(int tenderId) { reviewDeque_.pushBack(tenderId);  }
    int  popReviewTender();
    int  reviewQueueSize() const { return reviewDeque_.size(); }
    const Deque<int>& reviewDeque() const { return reviewDeque_; }

private:
    std::string           logPath_;
    CircularQueue<int, 5> evalQueue_;
    Deque<int>            reviewDeque_;
};
