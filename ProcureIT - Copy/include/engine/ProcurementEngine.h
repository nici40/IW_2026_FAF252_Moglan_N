#pragma once
#include <string>
#include <vector>
#include "models/Tender.h"
#include "models/Bid.h"
#include "structures/LinkedList.h"
#include "structures/Stack.h"
#include "structures/Queue.h"

struct StatusChange {
    int         tenderId;
    TenderStatus oldStatus;
    TenderStatus newStatus;
    std::string  timestamp;
};

// Full tender lifecycle management.
// DSA used:
//   LinkedList  — tender archive + bid archive
//   Stack       — status-change history (push on every transition, pop to undo)
//   Queue       — incoming bid submission queue (FIFO processing)
//   QuickSort   — rank bids by offeredPrice
//   MergeSort   — rank bids by compositeScore
//   BinarySearch— find tender by ID / budget range
class ProcurementEngine {
public:
    ProcurementEngine();
    ~ProcurementEngine();

    // --- Tender CRUD --------------------------------------------
    int  createTender(const Tender& t);
    bool updateTender(const Tender& t);
    bool changeStatus(int id, TenderStatus newStatus);
    bool undoLastStatusChange();

    // --- Bid submission -----------------------------------------
    void submitBid(const Bid& b);        // enqueue
    void processBidQueue();              // dequeue all → bid archive
    int  pendingBidCount() const { return bidQueue_.size(); }

    // --- Queries ------------------------------------------------
    LinkedList<Tender>& tenders()       { return tenders_; }
    const LinkedList<Tender>& tenders() const { return tenders_; }

    LinkedList<Bid>&    bids()          { return bids_; }
    const LinkedList<Bid>& bids() const { return bids_; }

    Tender* findTenderById(int id);
    const Stack<StatusChange>& history() const { return history_; }

    // Returns bids for a specific tender (caller owns the array)
    // count is set to the number of elements
    Bid*    getBidsForTender(int tenderId, int& count) const;

    // --- Sorting (operate on plain arrays, no STL sort) ---------
    void quickSortByPrice   (Bid* arr, int low, int high);
    void mergeSortByScore   (Bid* arr, int left, int right);

    // --- Binary search (array must be pre-sorted by id) ---------
    int  binarySearchById   (const Tender* arr, int n, int id) const;
    void binarySearchBudget (const Tender* arr, int n,
                             double minB, double maxB,
                             std::vector<int>& resultIndices) const;

    // Helper: extract all tenders into a fresh array (caller owns)
    Tender* getTenderArray(int& count) const;

    // --- Persistence --------------------------------------------
    void loadTenders();
    void saveTenders() const;
    void loadBids();
    void saveBids()    const;
    void createDemoData(int certUserId, int regularUserId);

    int  nextTenderId() const { return nextTenderId_; }
    int  nextBidId()    const { return nextBidId_;    }

private:
    LinkedList<Tender>   tenders_;
    Stack<StatusChange>  history_;
    Queue<Bid>           bidQueue_;
    LinkedList<Bid>      bids_;
    int                  nextTenderId_ = 1;
    int                  nextBidId_    = 1;

    void mergeByScore(Bid* arr, int l, int m, int r);
};
