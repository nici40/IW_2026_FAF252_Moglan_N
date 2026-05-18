#include "ui/TenderScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <vector>
#include <sstream>

using namespace ftxui;

Component makeTenderScreen(AppContext& ctx,
                             ProcurementEngine& procurement,
                             AuditEngine& audit) {
    struct S {
        int              selected    = 0;
        bool             showDetail  = false;
        std::vector<int> ids;         // visible tender IDs in display order
    };
    auto s = std::make_shared<S>();

    auto refresh = [s, &procurement]() {
        s->ids.clear();
        procurement.tenders().forEach([&](const Tender& t) {
            s->ids.push_back(t.id);
        });
        if (s->selected >= (int)s->ids.size() && !s->ids.empty())
            s->selected = (int)s->ids.size() - 1;
    };

    auto viewDetailBtn = Button("  View Detail  ", [s, &ctx] {
        s->showDetail = true;
        if (!s->ids.empty())
            ctx.selectedTenderId = s->ids[s->selected];
    }, ButtonOption::Simple());

    auto backBtn = Button("  Back to List  ", [s] {
        s->showDetail = false;
    }, ButtonOption::Simple());

    auto submitBidBtn = Button("  Submit Bid  ", [&ctx] {
        ctx.currentPage = PAGE_SUBMIT_BID;
    }, ButtonOption::Simple());

    auto moveEvalBtn = Button("  Move to Evaluation  ", [s, &ctx, &procurement, &audit] {
        if (s->ids.empty()) return;
        int id = s->ids[s->selected];
        Tender* t = procurement.findTenderById(id);
        if (!t || t->status != TenderStatus::PUBLISHED) return;
        if (ctx.currentUser.role != Role::CERTIFIED &&
            ctx.currentUser.role != Role::ADMIN) return;
        procurement.changeStatus(id, TenderStatus::EVALUATION);
        audit.logAction(ctx.currentUser.name,
                        roleToString(ctx.currentUser.role),
                        "STATUS_CHANGE tender=" + std::to_string(id) + " -> EVALUATION");
    }, ButtonOption::Simple());

    auto archiveBtn = Button("  Archive  ", [s, &ctx, &procurement, &audit] {
        if (s->ids.empty()) return;
        int id = s->ids[s->selected];
        Tender* t = procurement.findTenderById(id);
        if (!t || t->status != TenderStatus::AWARDED) return;
        procurement.changeStatus(id, TenderStatus::ARCHIVED);
        audit.logAction(ctx.currentUser.name,
                        roleToString(ctx.currentUser.role),
                        "STATUS_CHANGE tender=" + std::to_string(id) + " -> ARCHIVED");
    }, ButtonOption::Simple());

    auto listContainer   = Container::Vertical({ viewDetailBtn });
    auto detailContainer = Container::Vertical({
        backBtn,
        Container::Horizontal({ submitBidBtn, moveEvalBtn, archiveBtn }),
    });
    auto root = Container::Stacked({ listContainer, detailContainer });

    return Renderer(root, [=, &ctx, &procurement]() -> Element {
        refresh();
        if (!ctx.isLoggedIn) return text("");

        // ---- Detail view ----
        if (s->showDetail && ctx.selectedTenderId >= 0) {
            Tender* t = procurement.findTenderById(ctx.selectedTenderId);
            if (!t) { s->showDetail = false; return text("Tender not found."); }

            int bidCount = 0;
            procurement.bids().forEach([&](const Bid& b) {
                if (b.tenderId == t->id) ++bidCount;
            });

            auto body = vbox({
                vbox({
                    text(""),
                    sectionTitle("Tender Detail"),
                    separator(),
                    hbox({ text("  ID       : ") | color(Color::Cyan), text(std::to_string(t->id)) }),
                    hbox({ text("  Title    : ") | color(Color::Cyan), text(t->title) | bold }),
                    hbox({ text("  Status   : ") | color(Color::Cyan), statusBadge(statusToString(t->status)) }),
                    hbox({ text("  Budget   : ") | color(Color::Cyan), text("$" + fmtDouble(t->budget)) }),
                    hbox({ text("  Deadline : ") | color(Color::Cyan), text(t->deadline) }),
                    hbox({ text("  Bids     : ") | color(Color::Cyan), text(std::to_string(bidCount)) }),
                    hbox({ text("  Created  : ") | color(Color::Cyan), text(t->createdAt) }),
                    text(""),
                    text("  Weights:"),
                    hbox({
                        text("    Price "    + fmtDouble(t->weightPrice * 100, 0) + "%"),
                        text("   Quality "  + fmtDouble(t->weightQuality * 100, 0) + "%"),
                        text("   Delivery " + fmtDouble(t->weightDelivery * 100, 0) + "%"),
                    }) | color(Color::GrayLight),
                    text(""),
                    text("  Description:"),
                    paragraph("  " + t->description) | color(Color::White),
                    text(""),
                    hbox({
                        backBtn->Render(),
                        text(" "),
                        (t->status == TenderStatus::PUBLISHED &&
                         ctx.currentUser.role == Role::REGULAR)
                            ? submitBidBtn->Render() : text(""),
                        text(" "),
                        (t->status == TenderStatus::PUBLISHED &&
                         (ctx.currentUser.role == Role::CERTIFIED ||
                          ctx.currentUser.role == Role::ADMIN))
                            ? moveEvalBtn->Render() : text(""),
                        text(" "),
                        (t->status == TenderStatus::AWARDED &&
                         ctx.currentUser.role == Role::ADMIN)
                            ? archiveBtn->Render() : text(""),
                    }),
                    text(""),
                }) | flex,
            });
            return body;
        }

        // ---- List view ----
        Elements rows;
        // Header
        rows.push_back(
            hbox({
                text(padRight("ID",     6)) | bold | color(Color::Cyan),
                text(padRight("Title", 32)) | bold | color(Color::Cyan),
                text(padRight("Budget",14)) | bold | color(Color::Cyan),
                text(padRight("Deadline",12))| bold | color(Color::Cyan),
                text(padRight("Status", 12)) | bold | color(Color::Cyan),
            }) | bgcolor(Color::Black)
        );
        rows.push_back(separator());

        int idx = 0;
        procurement.tenders().forEach([&](const Tender& t) {
            bool sel = (idx == s->selected);
            auto row = hbox({
                text(padRight(std::to_string(t.id),   6)),
                text(padRight(t.title,               32)),
                text(padRight("$" + fmtDouble(t.budget), 14)),
                text(padRight(t.deadline,            12)),
                statusBadge(statusToString(t.status)) ,
            });
            rows.push_back(sel ? (row | inverted) : row);
            ++idx;
        });

        if (s->ids.empty())
            rows.push_back(text("  No tenders found.") | color(Color::GrayLight));

        return vbox({
            text(""),
            sectionTitle("Browse Tenders"),
            text(""),
            vbox(rows) | vscroll_indicator | yframe | flex,
            text(""),
            hbox({
                viewDetailBtn->Render(),
            }),
            text(""),
        });
    }) | CatchEvent([s, &ctx, &procurement](Event e) {
        if (ctx.currentPage != PAGE_TENDERS) return false;
        int n = (int)s->ids.size();
        if (n == 0) return false;
        if (e == Event::ArrowUp)   { s->selected = (s->selected - 1 + n) % n; return true; }
        if (e == Event::ArrowDown) { s->selected = (s->selected + 1)     % n; return true; }
        if (e == Event::Return && !s->showDetail) {
            if (!s->ids.empty()) ctx.selectedTenderId = s->ids[s->selected];
            s->showDetail = true;
            return true;
        }
        if (e == Event::Escape && s->showDetail) { s->showDetail = false; return true; }
        return false;
    });
}
