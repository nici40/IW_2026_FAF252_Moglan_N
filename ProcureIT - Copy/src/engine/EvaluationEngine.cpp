#include "engine/EvaluationEngine.h"

int EvaluationEngine::loadBids(const Bid* bids, int count) {
    heap_.clear();
    for (int i = 0; i < count; ++i)
        heap_.push(bids[i]);
    return count;
}

void EvaluationEngine::getRankedBids(Bid* out, int count) {
    for (int i = 0; i < count && !heap_.empty(); ++i) {
        out[i] = heap_.top();
        heap_.pop();
    }
}

std::vector<Bid> EvaluationEngine::evaluateTender(const Bid* bids, int count) {
    loadBids(bids, count);
    std::vector<Bid> result;
    result.reserve(static_cast<size_t>(count));
    while (!heap_.empty()) {
        result.push_back(heap_.top());
        heap_.pop();
    }
    return result;
}
