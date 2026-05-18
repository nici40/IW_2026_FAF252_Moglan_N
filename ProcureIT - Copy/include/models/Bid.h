#pragma once
#include <string>

struct Bid {
    int         id             = 0;
    int         tenderId       = 0;
    int         bidderId       = 0;
    double      offeredPrice   = 0.0;
    double      qualityScore   = 0.0;
    double      deliveryDays   = 1.0;
    double      compositeScore = 0.0;
    std::string submittedAt;
    bool        isWinner       = false;
};

// Comparator for the max-heap (highest compositeScore has highest priority)
struct BidScoreCompare {
    bool operator()(const Bid& a, const Bid& b) const {
        return a.compositeScore < b.compositeScore;
    }
};
