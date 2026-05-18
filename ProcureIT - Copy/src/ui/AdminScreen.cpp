#include "ui/AdminScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <vector>
#include <sstream>

using namespace ftxui;

Component makeAdminScreen(AppContext& ctx,
                           AuthEngine& auth,
                           ProcurementEngine& procurement,
                           AuditEngine& audit) {
    struct S {
        int  tabSelected   = 0;
        int  userSelected  = 0;
        std::string msg;
        bool msgIsErr      = false;
        std::string urgentIdStr;
        std::string normalIdStr;
    };
    auto s = std::make_shared<S>();

    std::vector<std::string> tabNames = { "Users", "Urgent Review", "System Stats" };

    auto approveBtn = Button("  Approve Cert  ", [s, &auth, &audit, &ctx] {
        std::vector<int> ids;
        auth.users().forEach([&](const User& u) { if (u.certificationPending) ids.push_back(u.id); });
        if (s->userSelected < (int)ids.size()) {
            int uid = ids[s->userSelected];
            if (auth.approveCertification(uid)) {
                User* u = auth.findById(uid);
                audit.logAction(ctx.currentUser.name, "ADMIN",
                                "APPROVE_CERT user=" + std::to_string(uid));
                audit.addEvaluator(uid);
                s->msg = "Certification approved."; s->msgIsErr = false;
            }
        }
    }, ButtonOption::Simple());

    auto rejectBtn = Button("  Reject Cert  ", [s, &auth, &audit, &ctx] {
        std::vector<int> ids;
        auth.users().forEach([&](const User& u) { if (u.certificationPending) ids.push_back(u.id); });
        if (s->userSelected < (int)ids.size()) {
            int uid = ids[s->userSelected];
            auth.rejectCertification(uid);
            audit.logAction(ctx.currentUser.name, "ADMIN",
                            "REJECT_CERT user=" + std::to_string(uid));
            s->msg = "Certification rejected."; s->msgIsErr = false;
        }
    }, ButtonOption::Simple());

    auto requestCertBtn = Button("  Request Cert (self) ", [&ctx, &auth, &audit, s] {
        if (ctx.currentUser.role == Role::REGULAR) {
            if (auth.requestCertification(ctx.currentUser.id)) {
                audit.logAction(ctx.currentUser.name,
                                roleToString(ctx.currentUser.role),
                                "CERTIFICATION_REQUEST");
                ctx.currentUser = *auth.currentUserPtr();
                s->msg = "Certification request submitted."; s->msgIsErr = false;
            }
        }
    }, ButtonOption::Simple());

    auto urgentInput = Input(&s->urgentIdStr, "Tender ID");
    auto normalInput = Input(&s->normalIdStr, "Tender ID");

    auto pushUrgentBtn = Button("  Push Urgent  ", [s, &ctx, &procurement, &audit] {
        try {
            int id = std::stoi(s->urgentIdStr);
            Tender* t = procurement.findTenderById(id);
            if (!t) { s->msg = "Tender not found."; s->msgIsErr = true; return; }
            audit.pushUrgentTender(id);
            audit.logAction(ctx.currentUser.name, "ADMIN",
                            "URGENT_REVIEW_ADD_FRONT tender=" + std::to_string(id));
            s->msg = "Tender #" + std::to_string(id) + " pushed to FRONT of urgent queue.";
            s->msgIsErr = false; s->urgentIdStr.clear();
        } catch (...) { s->msg = "Invalid Tender ID."; s->msgIsErr = true; }
    }, ButtonOption::Simple());

    auto pushNormalBtn = Button("  Push Normal  ", [s, &ctx, &procurement, &audit] {
        try {
            int id = std::stoi(s->normalIdStr);
            Tender* t = procurement.findTenderById(id);
            if (!t) { s->msg = "Tender not found."; s->msgIsErr = true; return; }
            audit.pushNormalTender(id);
            audit.logAction(ctx.currentUser.name, "ADMIN",
                            "REVIEW_ADD_BACK tender=" + std::to_string(id));
            s->msg = "Tender #" + std::to_string(id) + " added to BACK of review queue.";
            s->msgIsErr = false; s->normalIdStr.clear();
        } catch (...) { s->msg = "Invalid Tender ID."; s->msgIsErr = true; }
    }, ButtonOption::Simple());

    auto popReviewBtn = Button("  Pop Front  ", [s, &ctx, &audit] {
        int id = audit.popReviewTender();
        if (id < 0) { s->msg = "Review queue is empty."; s->msgIsErr = true; return; }
        audit.logAction(ctx.currentUser.name, "ADMIN",
                        "REVIEW_POP tender=" + std::to_string(id));
        s->msg = "Popped tender #" + std::to_string(id) + " from review queue.";
        s->msgIsErr = false;
    }, ButtonOption::Simple());

    auto undoBtn = Button("  Undo Last Status  ", [&ctx, &procurement, &audit, s] {
        if (procurement.undoLastStatusChange()) {
            audit.logAction(ctx.currentUser.name, "ADMIN", "UNDO_STATUS_CHANGE");
            s->msg = "Last status change undone."; s->msgIsErr = false;
        } else {
            s->msg = "No status changes to undo."; s->msgIsErr = true;
        }
    }, ButtonOption::Simple());

    auto tabToggle = Toggle(&tabNames, &s->tabSelected);

    auto tab1 = Container::Vertical({ approveBtn, rejectBtn, requestCertBtn });
    auto tab2 = Container::Vertical({
        urgentInput, normalInput,
        Container::Horizontal({ pushUrgentBtn, pushNormalBtn, popReviewBtn }),
        undoBtn,
    });
    auto tab3 = Container::Vertical({});

    auto tabContent = Container::Tab({ tab1, tab2, tab3 }, &s->tabSelected);
    auto root = Container::Vertical({ tabToggle, tabContent });

    return Renderer(root, [=, &ctx, &auth, &procurement, &audit]() -> Element {
        if (!ctx.isLoggedIn || ctx.currentUser.role != Role::ADMIN)
            return vbox({ text(""), text("  Admin access required.") | color(Color::Red) });

        Element body;

        if (s->tabSelected == 0) {
            // --- Users tab ---
            Elements rows;
            rows.push_back(hbox({
                text(padRight("ID",   5)) | bold | color(Color::Cyan),
                text(padRight("Name",24)) | bold | color(Color::Cyan),
                text(padRight("Email",30))| bold | color(Color::Cyan),
                text(padRight("Role", 12))| bold | color(Color::Cyan),
                text("Cert.Pending")      | bold | color(Color::Cyan),
            }) | bgcolor(Color::Black));
            rows.push_back(separator());

            std::vector<int> pendingIds;
            int idx = 0;
            auth.users().forEach([&](const User& u) {
                if (u.certificationPending) pendingIds.push_back(u.id);
                bool sel = (u.certificationPending && idx == s->userSelected);
                auto row = hbox({
                    text(padRight(std::to_string(u.id),  5)),
                    text(padRight(u.name,               24)),
                    text(padRight(u.email,              30)),
                    roleBadge(u.role),
                    text("  "),
                    u.certificationPending
                        ? (text("  PENDING  ") | color(Color::Yellow))
                        : text(""),
                });
                rows.push_back(u.certificationPending ? (sel ? row|inverted : row) : row);
                if (u.certificationPending) ++idx;
            });

            body = vbox({
                vbox(rows) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 20),
                separator(),
                text("  Pending certification requests: " + std::to_string(pendingIds.size()))
                    | color(pendingIds.empty() ? Color::GrayLight : Color::Yellow),
                text(""),
                hbox({
                    approveBtn->Render(), text("  "), rejectBtn->Render(),
                }),
            });
        } else if (s->tabSelected == 1) {
            // --- Urgent Review tab ---
            Elements dequeRows;
            dequeRows.push_back(sectionTitle("Deque Contents (front → back)"));
            // Collect via forEach (Deque has no O(1) index — it wraps LinkedList)
            std::vector<int> dequeItems;
            audit.reviewDeque().forEach([&](const int& id) { dequeItems.push_back(id); });
            if (dequeItems.empty()) {
                dequeRows.push_back(text("  (empty)") | color(Color::GrayLight));
            } else {
                for (int i = 0; i < (int)dequeItems.size(); ++i) {
                    int tid = dequeItems[i];
                    Tender* t = procurement.findTenderById(tid);
                    std::string label = "[#" + std::to_string(tid) + "] "
                                        + (t ? t->title : "Unknown");
                    Color c = (i == 0) ? Color::Red : Color::White;
                    dequeRows.push_back(text("  " + std::string(i==0?"FRONT ":"      ") + label) | color(c));
                }
            }

            // Evaluator rotation
            Elements evalRows;
            evalRows.push_back(sectionTitle("Evaluator Rotation (CircularQueue)"));
            int esz = audit.evaluatorCount();
            if (esz == 0) {
                evalRows.push_back(text("  (no evaluators assigned)") | color(Color::GrayLight));
            } else {
                // CircularQueue has operator[] — direct indexed access
                for (int i = 0; i < esz; ++i) {
                    int uid = audit.evaluatorQueue()[i]; // CircularQueue supports []
                    User* u = auth.findById(uid);
                    evalRows.push_back(text("  [" + std::to_string(i) + "] "
                        + (u ? u->name : "User#" + std::to_string(uid)))
                        | color(i == 0 ? Color::Cyan : Color::White));
                }
            }

            body = vbox({
                vbox(dequeRows) | border,
                text(""),
                hbox({
                    vbox({
                        text("  Tender ID (Urgent → Front)") | color(Color::Cyan),
                        urgentInput->Render() | border | size(WIDTH, EQUAL, 20),
                        pushUrgentBtn->Render(),
                    }),
                    text("   "),
                    vbox({
                        text("  Tender ID (Normal → Back)") | color(Color::Cyan),
                        normalInput->Render() | border | size(WIDTH, EQUAL, 20),
                        pushNormalBtn->Render(),
                    }),
                    text("   "),
                    vbox({
                        text("  Pop front item:") | color(Color::Cyan),
                        text(""),
                        popReviewBtn->Render(),
                    }),
                }),
                text(""),
                vbox(evalRows) | border,
                text(""),
                sectionTitle("Status History"),
                text("  Undo the last tender status change:"),
                undoBtn->Render(),
            });
        } else {
            // --- System Stats tab ---
            int tDraft=0, tPub=0, tEval=0, tAward=0, tArch=0, tTotal=0;
            procurement.tenders().forEach([&](const Tender& t) {
                ++tTotal;
                switch (t.status) {
                    case TenderStatus::DRAFT:      ++tDraft;  break;
                    case TenderStatus::PUBLISHED:  ++tPub;    break;
                    case TenderStatus::EVALUATION: ++tEval;   break;
                    case TenderStatus::AWARDED:    ++tAward;  break;
                    case TenderStatus::ARCHIVED:   ++tArch;   break;
                }
            });
            int bTotal = procurement.bids().size();
            int uTotal=0, uReg=0, uCert=0, uAdm=0, uPend=0;
            auth.users().forEach([&](const User& u) {
                ++uTotal;
                if (u.role == Role::REGULAR)   ++uReg;
                if (u.role == Role::CERTIFIED) ++uCert;
                if (u.role == Role::ADMIN)     ++uAdm;
                if (u.certificationPending)    ++uPend;
            });

            body = vbox({
                hbox({
                    vbox({
                        sectionTitle("Tenders"),
                        text("  Total       : " + std::to_string(tTotal)),
                        text("  Draft       : " + std::to_string(tDraft))  | color(Color::GrayLight),
                        text("  Published   : " + std::to_string(tPub))    | color(Color::Green),
                        text("  Evaluation  : " + std::to_string(tEval))   | color(Color::Yellow),
                        text("  Awarded     : " + std::to_string(tAward))  | color(Color::Blue),
                        text("  Archived    : " + std::to_string(tArch))   | color(Color::GrayDark),
                        text("  Total Bids  : " + std::to_string(bTotal)),
                    }) | border | flex,
                    vbox({
                        sectionTitle("Users"),
                        text("  Total       : " + std::to_string(uTotal)),
                        text("  Regular     : " + std::to_string(uReg)),
                        text("  Certified   : " + std::to_string(uCert)) | color(Color::Yellow),
                        text("  Admins      : " + std::to_string(uAdm))  | color(Color::Red),
                        text("  Cert.Pending: " + std::to_string(uPend)) | color(uPend>0 ? Color::Yellow : Color::GrayLight),
                    }) | border | flex,
                }),
            });
        }

        return vbox({
            text(""),
            sectionTitle("Admin Panel"),
            tabToggle->Render() | border,
            separator(),
            body | flex,
            text(""),
            s->msg.empty() ? text("") :
                (s->msgIsErr ? errorBox(s->msg) : successBox(s->msg)),
        });
    }) | CatchEvent([s](Event e) {
        if (s->tabSelected == 0) {
            // Navigate pending list
            if (e == Event::ArrowUp)   { if (s->userSelected > 0) --s->userSelected; return true; }
            if (e == Event::ArrowDown) { ++s->userSelected; return true; }
        }
        return false;
    });
}
