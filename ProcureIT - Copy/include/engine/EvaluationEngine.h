#pragma once
#include "models/Bid.h"
#include "models/Tender.h"
#include "structures/PriorityQueue.h"
#include <vector>

// Loads all bids for a tender into a max-heap by compositeScore,
// extracts them in ranked order, assigns the winner flag to the top bid,
// and triggers the tender status change to AWARDED.
class EvaluationEngine {
public:
    EvaluationEngine() = default;

    // Load bids into internal heap. Returns number of bids loaded.
    int  loadBids(const Bid* bids, int count);

    // Extract all bids in descending-score order (heap pop loop).
    // Caller provides a pre-allocated array of size >= count.
    void getRankedBids(Bid* out, int count);

    // Convenience: fully rank and return via std::vector (uses STL only for
    // returning results to UI layer — internal heap is custom structure)
    std::vector<Bid> evaluateTender(const Bid* bids, int count);

    void clear() { heap_.clear(); }
    int  size()  const { return heap_.size(); }

private:
    PriorityQueue<Bid, BidScoreCompare> heap_;
};
