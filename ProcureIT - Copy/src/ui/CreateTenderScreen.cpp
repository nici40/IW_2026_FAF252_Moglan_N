#include "ui/CreateTenderScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <sstream>

using namespace ftxui;

Component makeCreateTenderScreen(AppContext& ctx,
                                   ProcurementEngine& procurement,
                                   AuditEngine& audit) {
    struct S {
        std::string title;
        std::string description;
        std::string budget;
        std::string deadline;
        std::string wPrice;
        std::string wQuality;
        std::string wDelivery;
        std::string error;
        std::string success;
    };
    auto s = std::make_shared<S>();

    auto titleInput    = Input(&s->title,       "e.g. Office Supplies");
    auto descInput     = Input(&s->description, "Brief description...");
    auto budgetInput   = Input(&s->budget,      "e.g. 50000.00");
    auto deadlineInput = Input(&s->deadline,    "YYYY-MM-DD");
    auto wPriceInput   = Input(&s->wPrice,      "e.g. 0.4");
    auto wQualityInput = Input(&s->wQuality,    "e.g. 0.4");
    auto wDelivInput   = Input(&s->wDelivery,   "e.g. 0.2");

    auto validate = [s](double& wp, double& wq, double& wd) -> bool {
        s->error.clear();
        if (s->title.empty())    { s->error = "Title is required.";    return false; }
        if (s->deadline.empty()) { s->error = "Deadline is required."; return false; }
        double bud = 0;
        try { bud = std::stod(s->budget); } catch (...) { s->error = "Invalid budget."; return false; }
        if (bud <= 0) { s->error = "Budget must be positive."; return false; }
        try { wp = std::stod(s->wPrice);   } catch (...) { s->error = "Invalid price weight.";   return false; }
        try { wq = std::stod(s->wQuality); } catch (...) { s->error = "Invalid quality weight."; return false; }
        try { wd = std::stod(s->wDelivery);} catch (...) { s->error = "Invalid delivery weight.";return false; }
        double sum = wp + wq + wd;
        if (sum < 0.999 || sum > 1.001) {
            s->error = "Weights must sum to 1.0 (current: " + fmtDouble(sum, 3) + ")";
            return false;
        }
        if (wp < 0 || wq < 0 || wd < 0) { s->error = "Weights must be non-negative."; return false; }
        return true;
    };

    auto saveDraftBtn = Button("  Save as Draft  ", [&ctx, &procurement, &audit, s, validate] {
        double wp, wq, wd; if (!validate(wp, wq, wd)) return;
        Tender t;
        t.title         = s->title;
        t.description   = s->description;
        t.budget        = std::stod(s->budget);
        t.deadline      = s->deadline;
        t.status        = TenderStatus::DRAFT;
        t.creatorId     = ctx.currentUser.id;
        t.weightPrice   = wp; t.weightQuality = wq; t.weightDelivery = wd;
        int id = procurement.createTender(t);
        audit.logAction(ctx.currentUser.name, roleToString(ctx.currentUser.role),
                        "CREATE_TENDER_DRAFT id=" + std::to_string(id));
        s->success = "Tender saved as draft (ID: " + std::to_string(id) + ")";
        s->title.clear(); s->description.clear(); s->budget.clear();
        s->deadline.clear();
    }, ButtonOption::Simple());

    auto publishBtn = Button("  Save & Publish  ", [&ctx, &procurement, &audit, s, validate] {
        double wp, wq, wd; if (!validate(wp, wq, wd)) return;
        // Create as DRAFT first, then transition to PUBLISHED (records history)
        Tender t;
        t.title         = s->title;
        t.description   = s->description;
        t.budget        = std::stod(s->budget);
        t.deadline      = s->deadline;
        t.status        = TenderStatus::DRAFT;
        t.creatorId     = ctx.currentUser.id;
        t.weightPrice   = wp; t.weightQuality = wq; t.weightDelivery = wd;
        int id = procurement.createTender(t);
        procurement.changeStatus(id, TenderStatus::PUBLISHED);
        audit.logAction(ctx.currentUser.name, roleToString(ctx.currentUser.role),
                        "CREATE_TENDER_PUBLISHED id=" + std::to_string(id));
        s->success = "Tender published (ID: " + std::to_string(id) + ")";
        s->title.clear(); s->description.clear(); s->budget.clear();
        s->deadline.clear();
    }, ButtonOption::Simple());

    auto clearBtn = Button("  Clear Form  ", [s] {
        s->title.clear(); s->description.clear(); s->budget.clear();
        s->deadline.clear(); s->wPrice.clear(); s->wQuality.clear(); s->wDelivery.clear();
        s->error.clear(); s->success.clear();
    }, ButtonOption::Simple());

    auto root = Container::Vertical({
        titleInput, descInput, budgetInput, deadlineInput,
        wPriceInput, wQualityInput, wDelivInput,
        Container::Horizontal({ saveDraftBtn, publishBtn, clearBtn }),
    });

    return Renderer(root, [=, &ctx]() -> Element {
        if (!ctx.isLoggedIn) return text("");
        if (ctx.currentUser.role == Role::REGULAR)
            return vbox({ text(""), text("  Only Certified users can create tenders.") | color(Color::Red) });

        // Live weight validation
        std::string weightStatus;
        try {
            double wp = s->wPrice.empty()   ? 0 : std::stod(s->wPrice);
            double wq = s->wQuality.empty() ? 0 : std::stod(s->wQuality);
            double wd = s->wDelivery.empty()? 0 : std::stod(s->wDelivery);
            double sum = wp + wq + wd;
            weightStatus = "Sum: " + fmtDouble(sum, 3) + (sum > 0.999 && sum < 1.001 ? " ✓" : " ✗");
        } catch (...) { weightStatus = "Sum: invalid"; }

        return vbox({
                text(""),
                sectionTitle("Create Procurement Tender"),
                separator(),
                hbox({
                    vbox({
                        text("  Title *")     | color(Color::Cyan),
                        titleInput->Render()    | border | size(WIDTH, EQUAL, 44),
                        text("  Description") | color(Color::Cyan),
                        descInput->Render()     | border | size(WIDTH, EQUAL, 44),
                        text("  Budget ($) *") | color(Color::Cyan),
                        budgetInput->Render()   | border | size(WIDTH, EQUAL, 44),
                        text("  Deadline (YYYY-MM-DD) *") | color(Color::Cyan),
                        deadlineInput->Render() | border | size(WIDTH, EQUAL, 44),
                    }),
                    text("   "),
                    vbox({
                        sectionTitle("Evaluation Weights"),
                        text("  Must sum to 1.0") | color(Color::GrayLight),
                        text(""),
                        text("  Price Weight")   | color(Color::Cyan),
                        wPriceInput->Render()    | border | size(WIDTH, EQUAL, 20),
                        text("  Quality Weight") | color(Color::Cyan),
                        wQualityInput->Render()  | border | size(WIDTH, EQUAL, 20),
                        text("  Delivery Weight")| color(Color::Cyan),
                        wDelivInput->Render()    | border | size(WIDTH, EQUAL, 20),
                        text(""),
                        text("  " + weightStatus)
                            | color(weightStatus.find("✓") != std::string::npos
                                    ? Color::Green : Color::Yellow),
                    }) | border,
                }),
                text(""),
                hbox({
                    saveDraftBtn->Render(),
                    text("  "),
                    publishBtn->Render(),
                    text("  "),
                    clearBtn->Render(),
                }),
                text(""),
                s->error.empty()   ? text("") : errorBox(s->error),
                s->success.empty() ? text("") : successBox(s->success),
        });
    });
}
