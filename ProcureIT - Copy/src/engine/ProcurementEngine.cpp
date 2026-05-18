#include "engine/ProcurementEngine.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <cstring>

ProcurementEngine::ProcurementEngine() {
    loadTenders();
    loadBids();
}

ProcurementEngine::~ProcurementEngine() {}

int ProcurementEngine::createTender(const Tender& t) {
    Tender nt  = t;
    nt.id      = nextTenderId_++;
    nt.createdAt = getCurrentTimestamp();
    tenders_.insertBack(nt);
    saveTenders();
    return nt.id;
}

bool ProcurementEngine::updateTender(const Tender& t) {
    auto* node = tenders_.findIf([&](const Tender& x) { return x.id == t.id; });
    if (!node) return false;
    node->data = t;
    saveTenders();
    return true;
}

bool ProcurementEngine::changeStatus(int id, TenderStatus newStatus) {
    auto* node = tenders_.findIf([&](const Tender& x) { return x.id == id; });
    if (!node) return false;

    StatusChange sc;
    sc.tenderId  = id;
    sc.oldStatus = node->data.status;
    sc.newStatus = newStatus;
    sc.timestamp = getCurrentTimestamp();

    node->data.status = newStatus;
    history_.push(sc);
    saveTenders();
    return true;
}

bool ProcurementEngine::undoLastStatusChange() {
    if (history_.empty()) return false;
    StatusChange sc = history_.top();
    history_.pop();

    auto* node = tenders_.findIf([&](const Tender& x) { return x.id == sc.tenderId; });
    if (node) {
        node->data.status = sc.oldStatus;
        saveTenders();
    }
    return true;
}

void ProcurementEngine::submitBid(const Bid& b) {
    Bid nb         = b;
    nb.id          = nextBidId_++;
    nb.submittedAt = getCurrentTimestamp();
    bidQueue_.enqueue(nb);
    // Process immediately so bids persist
    processBidQueue();
}

void ProcurementEngine::processBidQueue() {
    while (!bidQueue_.empty()) {
        bids_.insertBack(bidQueue_.front());
        bidQueue_.dequeue();
    }
    saveBids();
}

Tender* ProcurementEngine::findTenderById(int id) {
    auto* node = tenders_.findIf([&](const Tender& t) { return t.id == id; });
    return node ? &node->data : nullptr;
}

// Returns heap-allocated array; caller must delete[]
Bid* ProcurementEngine::getBidsForTender(int tenderId, int& count) const {
    count = 0;
    bids_.forEach([&](const Bid& b) { if (b.tenderId == tenderId) ++count; });
    if (count == 0) return nullptr;
    Bid* arr = new Bid[count];
    int  i   = 0;
    bids_.forEach([&](const Bid& b) { if (b.tenderId == tenderId) arr[i++] = b; });
    return arr;
}

// Returns heap-allocated array; caller must delete[]
Tender* ProcurementEngine::getTenderArray(int& count) const {
    count     = tenders_.size();
    if (count == 0) return nullptr;
    Tender* a = new Tender[count];
    int i     = 0;
    tenders_.forEach([&](const Tender& t) { a[i++] = t; });
    return a;
}

// ------------------------------------------------------------------ //
//  QuickSort — rank bids by offeredPrice (ascending)
// ------------------------------------------------------------------ //
static int partitionByPrice(Bid* arr, int low, int high) {
    double pivot = arr[high].offeredPrice;
    int    i     = low - 1;
    for (int j = low; j < high; ++j) {
        if (arr[j].offeredPrice <= pivot) {
            Bid tmp   = arr[++i];
            arr[i]    = arr[j];
            arr[j]    = tmp;
        }
    }
    Bid tmp      = arr[i + 1];
    arr[i + 1]   = arr[high];
    arr[high]    = tmp;
    return i + 1;
}

void ProcurementEngine::quickSortByPrice(Bid* arr, int low, int high) {
    if (low < high) {
        int p = partitionByPrice(arr, low, high);
        quickSortByPrice(arr, low,     p - 1);
        quickSortByPrice(arr, p + 1,   high);
    }
}

// ------------------------------------------------------------------ //
//  MergeSort — rank bids by compositeScore (descending)
// ------------------------------------------------------------------ //
void ProcurementEngine::mergeByScore(Bid* arr, int l, int m, int r) {
    int  n1 = m - l + 1, n2 = r - m;
    Bid* L  = new Bid[n1];
    Bid* R  = new Bid[n2];
    for (int i = 0; i < n1; ++i) L[i] = arr[l + i];
    for (int j = 0; j < n2; ++j) R[j] = arr[m + 1 + j];
    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        // descending: larger score first
        if (L[i].compositeScore >= R[j].compositeScore) arr[k++] = L[i++];
        else                                             arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    delete[] L;
    delete[] R;
}

void ProcurementEngine::mergeSortByScore(Bid* arr, int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        mergeSortByScore(arr, left,    mid);
        mergeSortByScore(arr, mid + 1, right);
        mergeByScore(arr, left, mid, right);
    }
}

// ------------------------------------------------------------------ //
//  BinarySearch — find tender by ID in sorted array
// ------------------------------------------------------------------ //
int ProcurementEngine::binarySearchById(const Tender* arr, int n, int id) const {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr[mid].id == id) return mid;
        if (arr[mid].id <  id) lo = mid + 1;
        else                   hi = mid - 1;
    }
    return -1;
}

// Returns indices of tenders in [minB, maxB] budget range via result vector
void ProcurementEngine::binarySearchBudget(const Tender* arr, int n,
                                            double minB, double maxB,
                                            std::vector<int>& out) const {
    // Find leftmost index where budget >= minB
    int lo = 0, hi = n - 1, start = n;
    while (lo <= hi) {
        int m = lo + (hi - lo) / 2;
        if (arr[m].budget >= minB) { start = m; hi = m - 1; }
        else                        lo = m + 1;
    }
    for (int i = start; i < n && arr[i].budget <= maxB; ++i)
        out.push_back(i);
}

// ------------------------------------------------------------------ //
//  Persistence
// ------------------------------------------------------------------ //
void ProcurementEngine::loadTenders() {
    std::ifstream f("tenders.dat");
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        auto fields = csvSplit(line);
        Tender t = deserializeTender(fields);
        if (t.id > 0) {
            tenders_.insertBack(t);
            if (t.id >= nextTenderId_) nextTenderId_ = t.id + 1;
        }
    }
}

void ProcurementEngine::saveTenders() const {
    std::ofstream f("tenders.dat", std::ios::trunc);
    tenders_.forEach([&](const Tender& t) { f << serializeTender(t) << "\n"; });
}

void ProcurementEngine::loadBids() {
    std::ifstream f("bids.dat");
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        auto fields = csvSplit(line);
        Bid b = deserializeBid(fields);
        if (b.id > 0) {
            bids_.insertBack(b);
            if (b.id >= nextBidId_) nextBidId_ = b.id + 1;
        }
    }
}

void ProcurementEngine::saveBids() const {
    std::ofstream f("bids.dat", std::ios::trunc);
    bids_.forEach([&](const Bid& b) { f << serializeBid(b) << "\n"; });
}

void ProcurementEngine::createDemoData(int certUserId, int regularUserId) {
    // Tender 1 — DRAFT
    {
        Tender t;
        t.title         = "Office Supplies Procurement";
        t.description   = "Annual procurement of office supplies including paper, pens, and folders.";
        t.budget        = 15000.0;
        t.deadline      = "2025-06-30";
        t.status        = TenderStatus::DRAFT;
        t.creatorId     = certUserId;
        t.weightPrice   = 0.5;
        t.weightQuality = 0.3;
        t.weightDelivery= 0.2;
        createTender(t);
    }
    // Tender 2 — PUBLISHED
    {
        Tender t;
        t.title         = "IT Infrastructure Upgrade";
        t.description   = "Upgrade of servers, networking equipment, and workstations for all departments.";
        t.budget        = 250000.0;
        t.deadline      = "2025-07-15";
        t.status        = TenderStatus::PUBLISHED;
        t.creatorId     = certUserId;
        t.weightPrice   = 0.4;
        t.weightQuality = 0.4;
        t.weightDelivery= 0.2;
        createTender(t);
    }
    // Tender 3 — EVALUATION
    {
        Tender t;
        t.title         = "Security Systems Installation";
        t.description   = "Installation of CCTV cameras, access control systems, and alarm systems.";
        t.budget        = 80000.0;
        t.deadline      = "2025-05-31";
        t.status        = TenderStatus::EVALUATION;
        t.creatorId     = certUserId;
        t.weightPrice   = 0.35;
        t.weightQuality = 0.45;
        t.weightDelivery= 0.20;
        createTender(t);
    }

    // Bids for Tender 2 (PUBLISHED) — id=2
    {
        Bid b;
        b.tenderId      = 2;
        b.bidderId      = regularUserId;
        b.offeredPrice  = 230000.0;
        b.qualityScore  = 78.0;
        b.deliveryDays  = 45.0;
        b.compositeScore= computeCompositeScore(b.offeredPrice, b.qualityScore, b.deliveryDays,
                                                 0.4, 0.4, 0.2);
        submitBid(b);
    }
    {
        Bid b;
        b.tenderId      = 2;
        b.bidderId      = regularUserId;
        b.offeredPrice  = 215000.0;
        b.qualityScore  = 72.0;
        b.deliveryDays  = 60.0;
        b.compositeScore= computeCompositeScore(b.offeredPrice, b.qualityScore, b.deliveryDays,
                                                 0.4, 0.4, 0.2);
        submitBid(b);
    }
    // Bids for Tender 3 (EVALUATION) — id=3
    {
        Bid b;
        b.tenderId      = 3;
        b.bidderId      = regularUserId;
        b.offeredPrice  = 72000.0;
        b.qualityScore  = 85.0;
        b.deliveryDays  = 30.0;
        b.compositeScore= computeCompositeScore(b.offeredPrice, b.qualityScore, b.deliveryDays,
                                                 0.35, 0.45, 0.20);
        submitBid(b);
    }
    {
        Bid b;
        b.tenderId      = 3;
        b.bidderId      = regularUserId;
        b.offeredPrice  = 78000.0;
        b.qualityScore  = 90.0;
        b.deliveryDays  = 25.0;
        b.compositeScore= computeCompositeScore(b.offeredPrice, b.qualityScore, b.deliveryDays,
                                                 0.35, 0.45, 0.20);
        submitBid(b);
    }
}
