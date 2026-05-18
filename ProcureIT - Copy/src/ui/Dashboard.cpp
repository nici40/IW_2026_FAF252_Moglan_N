#include "ui/Dashboard.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <sstream>
#include <algorithm>

using namespace ftxui;

Component makeDashboard(AppContext& ctx,
                         AuthEngine& auth,
                         ProcurementEngine& procurement,
                         AuditEngine& audit) {

    auto logoutBtn = Button("  Log Out  ", [&ctx, &auth, &audit] {
        audit.logAction(ctx.currentUser.name,
                        roleToString(ctx.currentUser.role),
                        "LOGOUT");
        auth.logout();
        ctx.isLoggedIn   = false;
        ctx.currentPage  = PAGE_LOGIN;
        ctx.selectedTenderId = -1;
    }, ButtonOption::Simple());

    auto root = Container::Vertical({ logoutBtn });

    return Renderer(root, [=, &ctx, &auth, &procurement, &audit]() -> Element {
        if (!ctx.isLoggedIn) return text("");

        const User& u = ctx.currentUser;
        std::string welcomeLine = "Welcome, " + u.name + "!";

        // Build stats section
        Elements stats;
        stats.push_back(text("") );

        if (u.role == Role::ADMIN) {
            // Count users by role
            int total = 0, certified = 0, pending = 0, admins = 0;
            auth.users().forEach([&](const User& usr) {
                ++total;
                if (usr.role == Role::CERTIFIED) ++certified;
                if (usr.role == Role::ADMIN)     ++admins;
                if (usr.certificationPending)    ++pending;
            });
            int tTotal = 0, tPub = 0, tEval = 0, tAwarded = 0;
            procurement.tenders().forEach([&](const Tender& t) {
                ++tTotal;
                if (t.status == TenderStatus::PUBLISHED)  ++tPub;
                if (t.status == TenderStatus::EVALUATION) ++tEval;
                if (t.status == TenderStatus::AWARDED)    ++tAwarded;
            });
            int bidTotal = procurement.bids().size();

            stats.push_back(
                hbox({
                    vbox({
                        sectionTitle("User Statistics"),
                        text("  Total Users     : " + std::to_string(total)),
                        text("  Admins          : " + std::to_string(admins)),
                        text("  Certified        : " + std::to_string(certified)),
                        text("  Pending Certs   : " + std::to_string(pending)
                            ) | color(pending > 0 ? Color::Yellow : Color::White),
                    }) | border | flex,
                    vbox({
                        sectionTitle("Tender Statistics"),
                        text("  Total Tenders   : " + std::to_string(tTotal)),
                        text("  Published       : " + std::to_string(tPub))    | color(Color::Green),
                        text("  In Evaluation   : " + std::to_string(tEval))   | color(Color::Yellow),
                        text("  Awarded         : " + std::to_string(tAwarded))| color(Color::Blue),
                        text("  Total Bids      : " + std::to_string(bidTotal)),
                    }) | border | flex,
                })
            );

            // Recent audit entries
            stats.push_back(sectionTitle("Recent Audit Entries"));
            auto entries = audit.readLog();
            int  show    = std::min((int)entries.size(), 5);
            for (int i = (int)entries.size() - 1; i >= (int)entries.size() - show; --i) {
                auto& e = entries[i];
                int   cat = AuditEngine::categorise(e.action);
                Color c   = cat == 2 ? Color::Red : cat == 1 ? Color::Yellow : Color::Green;
                stats.push_back(text("  " + e.raw) | color(c));
            }

        } else if (u.role == Role::CERTIFIED) {
            int myTenders = 0, evaluation = 0;
            procurement.tenders().forEach([&](const Tender& t) {
                if (t.creatorId == u.id) ++myTenders;
                if (t.status == TenderStatus::EVALUATION) ++evaluation;
            });
            int evalPos = audit.evaluatorCount();

            stats.push_back(
                hbox({
                    vbox({
                        sectionTitle("My Tenders"),
                        text("  Created by you  : " + std::to_string(myTenders)),
                        text("  In Evaluation   : " + std::to_string(evaluation)) | color(Color::Yellow),
                    }) | border | flex,
                    vbox({
                        sectionTitle("Evaluator Rotation"),
                        text("  Evaluators in rotation: " + std::to_string(evalPos)),
                        text("  (Use Evaluate Bids to assess tenders)"),
                    }) | border | flex,
                })
            );

        } else {
            // REGULAR user
            int myBids   = 0;
            procurement.bids().forEach([&](const Bid& b) {
                if (b.bidderId == u.id) ++myBids;
            });
            int active = 0;
            procurement.tenders().forEach([&](const Tender& t) {
                if (t.status == TenderStatus::PUBLISHED) ++active;
            });
            std::string certStat = u.certificationPending
                                    ? "Pending review"
                                    : "Not requested";

            stats.push_back(
                hbox({
                    vbox({
                        sectionTitle("Your Activity"),
                        text("  Submitted Bids    : " + std::to_string(myBids)),
                        text("  Active Tenders    : " + std::to_string(active)) | color(Color::Green),
                    }) | border | flex,
                    vbox({
                        sectionTitle("Certification"),
                        text("  Status  : " + certStat)
                            | color(u.certificationPending ? Color::Yellow : Color::GrayLight),
                        text("  (Request via Admin to become a Certified user)"),
                    }) | border | flex,
                })
            );
        }

        return vbox({
            text("  " + welcomeLine) | bold | color(Color::White),
            text(""),
            vbox(stats),
            text(""),
            logoutBtn->Render() | center,
        });
    });
}
