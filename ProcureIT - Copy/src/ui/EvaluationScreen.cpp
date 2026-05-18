#include "ui/EvaluationScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <vector>
#include <sstream>

using namespace ftxui;

Component makeEvaluationScreen(AppContext& ctx,
                                 ProcurementEngine& procurement,
                                 EvaluationEngine& evaluation,
                                 AuditEngine& audit) {
    struct S {
        int              tenderSel = 0;
        std::vector<int> evalIds;    // IDs of EVALUATION tenders
        std::vector<Bid> ranked;
        bool             loaded    = false;
        int              lastTender= -1;
        std::string      msg;
        bool             msgIsErr  = false;
    };
    auto s = std::make_shared<S>();

    auto loadBids = [s, &procurement, &evaluation]() {
        s->evalIds.clear();
        procurement.tenders().forEach([&](const Tender& t) {
            if (t.status == TenderStatus::EVALUATION)
                s->evalIds.push_back(t.id);
        });
        if (s->tenderSel >= (int)s->evalIds.size() && !s->evalIds.empty())
            s->tenderSel = 0;
        if (s->evalIds.empty()) { s->loaded = false; s->ranked.clear(); return; }
        int tid = s->evalIds[s->tenderSel];
        if (tid == s->lastTender && s->loaded) return;
        s->lastTender = tid;
        int count = 0;
        Bid* bids = procurement.getBidsForTender(tid, count);
        s->ranked  = evaluation.evaluateTender(bids, count);
        delete[] bids;
        s->loaded = true;
    };

    auto awardBtn = Button("  Award Winner  ", [s, &ctx, &procurement, &audit] {
        if (s->evalIds.empty() || s->ranked.empty()) {
            s->msg = "No bids to evaluate."; s->msgIsErr = true; return;
        }
        int tid = s->evalIds[s->tenderSel];
        Tender* t = procurement.findTenderById(tid);
        if (!t) { s->msg = "Tender not found."; s->msgIsErr = true; return; }

        Bid& winner = s->ranked[0];
        winner.isWinner = true;

        // Update bid in archive
        procurement.bids().forEach([&](Bid& b) {
            if (b.id == winner.id) { b.isWinner = true; }
        });
        procurement.saveBids();
        procurement.changeStatus(tid, TenderStatus::AWARDED);
        audit.logAction(ctx.currentUser.name,
                        roleToString(ctx.currentUser.role),
                        "AWARD_WINNER tender=" + std::to_string(tid)
                        + " bid=" + std::to_string(winner.id)
                        + " score=" + fmtDouble(winner.compositeScore));
        s->msg = "Winner awarded! Tender moved to AWARDED status.";
        s->msgIsErr = false;
        s->loaded   = false; // Force reload
        s->lastTender = -1;
    }, ButtonOption::Simple());

    auto root = Container::Vertical({ awardBtn });

    return Renderer(root, [=, &ctx, &procurement]() -> Element {
        if (!ctx.isLoggedIn) return text("");
        if (ctx.currentUser.role == Role::REGULAR)
            return vbox({ text(""), text("  Only Certified users can evaluate tenders.") | color(Color::Red) });

        loadBids();

        if (s->evalIds.empty()) {
            return vbox({
                text(""),
                sectionTitle("Evaluate Bids"),
                separator(),
                text(""),
                text("  No tenders are currently in EVALUATION status.") | color(Color::Yellow),
                text("  Move a PUBLISHED tender to EVALUATION from the Browse Tenders screen."),
            });
        }

        int tid = s->evalIds[s->tenderSel];
        Tender* t = procurement.findTenderById(tid);

        // Build ranked table
        Elements rows;
        rows.push_back(
            hbox({
                text(padRight("Rank", 6))           | bold | color(Color::Cyan),
                text(padRight("Bidder ID", 12))      | bold | color(Color::Cyan),
                text(padRight("Price ($)",14))        | bold | color(Color::Cyan),
                text(padRight("Quality",  10))        | bold | color(Color::Cyan),
                text(padRight("Days",      8))        | bold | color(Color::Cyan),
                text(padRight("Score",    12))        | bold | color(Color::Cyan),
                text("Winner") | bold | color(Color::Cyan),
            }) | bgcolor(Color::Black)
        );
        rows.push_back(separator());

        int rank = 1;
        for (auto& b : s->ranked) {
            bool win = (rank == 1);
            auto row = hbox({
                text(padRight("#" + std::to_string(rank), 6)),
                text(padRight(std::to_string(b.bidderId), 12)),
                text(padRight(fmtDouble(b.offeredPrice),  14)),
                text(padRight(fmtDouble(b.qualityScore),  10)),
                text(padRight(std::to_string((int)b.deliveryDays), 8)),
                text(padRight(fmtDouble(b.compositeScore, 4), 12)),
                win ? text(" WINNER ") | color(Color::Green) | bold : text(""),
            });
            rows.push_back(win ? (row | color(Color::Green)) : row);
            ++rank;
        }
        if (s->ranked.empty())
            rows.push_back(text("  No bids submitted for this tender.") | color(Color::GrayLight));

        return vbox({
                text(""),
                sectionTitle("Evaluate Bids"),
                t ? hbox({
                    text("  Tender: ") | color(Color::Cyan),
                    text("[#" + std::to_string(tid) + "] " + (t ? t->title : "?")) | bold,
                    text("  Bids: " + std::to_string(s->ranked.size())) | color(Color::GrayLight),
                }) : text(""),
                text("  Sorted by composite score (descending) via max-heap.") | color(Color::GrayLight),
                separator(),
                vbox(rows) | vscroll_indicator | yframe | flex,
                text(""),
                hbox({
                    awardBtn->Render(),
                }),
                text(""),
                s->msg.empty() ? text("") :
                    (s->msgIsErr ? errorBox(s->msg) : successBox(s->msg)),
        });
    });
}
