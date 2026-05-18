#include "ui/BidScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <sstream>
#include <stdexcept>

using namespace ftxui;

Component makeBidScreen(AppContext& ctx,
                         ProcurementEngine& procurement,
                         AuditEngine& audit) {
    struct S {
        std::string priceStr;
        std::string qualityStr;
        std::string daysStr;
        std::string error;
        std::string success;
    };
    auto s = std::make_shared<S>();

    auto priceInput   = Input(&s->priceStr,   "e.g. 50000.00");
    auto qualityInput = Input(&s->qualityStr, "0 - 100");
    auto daysInput    = Input(&s->daysStr,    "e.g. 30");

    auto submitBtn = Button("  Submit Bid  ", [&ctx, &procurement, &audit, s] {
        s->error.clear(); s->success.clear();
        if (ctx.selectedTenderId < 0) { s->error = "No tender selected."; return; }
        Tender* t = procurement.findTenderById(ctx.selectedTenderId);
        if (!t || t->status != TenderStatus::PUBLISHED) {
            s->error = "Tender is not open for bidding."; return;
        }
        double price = 0, quality = 0, days = 0;
        try { price   = std::stod(s->priceStr);   } catch (...) { s->error = "Invalid price.";   return; }
        try { quality = std::stod(s->qualityStr); } catch (...) { s->error = "Invalid quality."; return; }
        try { days    = std::stod(s->daysStr);    } catch (...) { s->error = "Invalid days.";    return; }
        if (price   <= 0)              { s->error = "Price must be positive.";              return; }
        if (quality < 0 || quality > 100) { s->error = "Quality must be between 0 and 100."; return; }
        if (days    <= 0)              { s->error = "Delivery days must be positive.";      return; }
        if (price > t->budget * 1.5)   { s->error = "Bid price exceeds 150% of budget.";   return; }

        // Check for duplicate bid from same user on same tender
        bool dup = false;
        procurement.bids().forEach([&](const Bid& b) {
            if (b.tenderId == t->id && b.bidderId == ctx.currentUser.id) dup = true;
        });
        if (dup) { s->error = "You already submitted a bid for this tender."; return; }

        Bid b;
        b.tenderId      = t->id;
        b.bidderId      = ctx.currentUser.id;
        b.offeredPrice  = price;
        b.qualityScore  = quality;
        b.deliveryDays  = days;
        b.compositeScore= computeCompositeScore(price, quality, days,
                                                 t->weightPrice,
                                                 t->weightQuality,
                                                 t->weightDelivery);
        procurement.submitBid(b);
        audit.logAction(ctx.currentUser.name,
                        roleToString(ctx.currentUser.role),
                        "SUBMIT_BID tender=" + std::to_string(t->id)
                        + " score=" + fmtDouble(b.compositeScore));
        s->success   = "Bid submitted successfully! Score: " + fmtDouble(b.compositeScore);
        s->priceStr.clear(); s->qualityStr.clear(); s->daysStr.clear();
    }, ButtonOption::Simple());

    auto clearBtn = Button("  Clear  ", [s] {
        s->priceStr.clear(); s->qualityStr.clear(); s->daysStr.clear();
        s->error.clear(); s->success.clear();
    }, ButtonOption::Simple());

    auto root = Container::Vertical({
        priceInput, qualityInput, daysInput,
        Container::Horizontal({ submitBtn, clearBtn }),
    });

    return Renderer(root, [=, &ctx, &procurement]() -> Element {
        if (!ctx.isLoggedIn) return text("");
        if (ctx.currentUser.role != Role::REGULAR)
            return vbox({ text(""), text("  Only Regular users can submit bids.") | color(Color::Red) });

        Tender* t = (ctx.selectedTenderId >= 0)
                    ? procurement.findTenderById(ctx.selectedTenderId)
                    : nullptr;

        // Live composite score preview
        std::string previewStr = "—";
        if (t && !s->priceStr.empty() && !s->qualityStr.empty() && !s->daysStr.empty()) {
            try {
                double pr = std::stod(s->priceStr);
                double qu = std::stod(s->qualityStr);
                double dy = std::stod(s->daysStr);
                if (pr > 0 && dy > 0 && qu >= 0) {
                    double score = computeCompositeScore(pr, qu, dy,
                                                          t->weightPrice,
                                                          t->weightQuality,
                                                          t->weightDelivery);
                    previewStr = fmtDouble(score, 4);
                }
            } catch (...) {}
        }

        return vbox({
                text(""),
                sectionTitle("Submit Bid"),
                text(""),
                t ? hbox({
                    text("  Tender : ") | color(Color::Cyan),
                    text(std::string("[#") + std::to_string(t->id) + "] " + t->title) | bold,
                }) : text("  No tender selected — go to Browse Tenders first.") | color(Color::Yellow),
                t ? hbox({
                    text("  Budget : ") | color(Color::Cyan),
                    text("$" + fmtDouble(t->budget)),
                    text("   Weights: Price ") | color(Color::GrayLight),
                    text(fmtDouble(t->weightPrice * 100, 0) + "%") | color(Color::GrayLight),
                    text(" Quality ") | color(Color::GrayLight),
                    text(fmtDouble(t->weightQuality * 100, 0) + "%") | color(Color::GrayLight),
                    text(" Delivery ") | color(Color::GrayLight),
                    text(fmtDouble(t->weightDelivery * 100, 0) + "%") | color(Color::GrayLight),
                }) : text(""),
                separator(),
                text(""),
                hbox({
                    vbox({
                        text("  Offered Price ($)") | color(Color::Cyan),
                        priceInput->Render() | border | size(WIDTH, EQUAL, 30),
                        text("  Quality Score (0-100)") | color(Color::Cyan),
                        qualityInput->Render() | border | size(WIDTH, EQUAL, 30),
                        text("  Delivery Days") | color(Color::Cyan),
                        daysInput->Render() | border | size(WIDTH, EQUAL, 30),
                    }),
                    text("   "),
                    vbox({
                        text("  Composite Score Preview") | bold | color(Color::Cyan),
                        text(""),
                        text("  " + previewStr) | bold | color(Color::Yellow)
                                                 | size(WIDTH, EQUAL, 28),
                        text(""),
                        text("  Formula:") | color(Color::GrayLight),
                        text("  (wP/price)*100*wP") | color(Color::GrayLight),
                        text("  + quality*wQ") | color(Color::GrayLight),
                        text("  + (1/days)*100*wD") | color(Color::GrayLight),
                    }) | border | size(WIDTH, EQUAL, 32),
                }),
                text(""),
                hbox({
                    submitBtn->Render(),
                    text("  "),
                    clearBtn->Render(),
                }),
                text(""),
                s->error.empty()   ? text("") : errorBox(s->error),
                s->success.empty() ? text("") : successBox(s->success),
        });
    });
}
