#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

#include <atomic>
#include <thread>
#include <chrono>
#include <vector>
#include <string>

#include "AppContext.h"
#include "Utils.h"
#include "engine/AuthEngine.h"
#include "engine/ProcurementEngine.h"
#include "engine/EvaluationEngine.h"
#include "engine/AuditEngine.h"
#include "ui/LoginScreen.h"
#include "ui/Dashboard.h"
#include "ui/TenderScreen.h"
#include "ui/BidScreen.h"
#include "ui/CreateTenderScreen.h"
#include "ui/EvaluationScreen.h"
#include "ui/AdminScreen.h"
#include "ui/AuditScreen.h"
#include "ui/UIHelpers.h"

using namespace ftxui;

// ------------------------------------------------------------------ //
//  Sidebar menu spec per role
// ------------------------------------------------------------------ //
struct MenuItem { std::string label; int page; };

static std::vector<MenuItem> buildMenu(Role role) {
    std::vector<MenuItem> m;
    m.push_back({"  Dashboard",      PAGE_DASHBOARD});
    m.push_back({"  Browse Tenders", PAGE_TENDERS});
    if (role == Role::REGULAR) {
        m.push_back({"  Submit Bid",  PAGE_SUBMIT_BID});
    }
    if (role == Role::CERTIFIED || role == Role::ADMIN) {
        m.push_back({"  Create Tender",  PAGE_CREATE_TENDER});
        m.push_back({"  Evaluate Bids",  PAGE_EVALUATE});
    }
    if (role == Role::ADMIN) {
        m.push_back({"  Admin Panel",    PAGE_ADMIN});
        m.push_back({"  Audit Log",      PAGE_AUDIT});
    }
    return m;
}

int main() {
    // --- Engines ---------------------------------------------------
    AuthEngine        auth;
    ProcurementEngine procurement;
    EvaluationEngine  evaluation;
    AuditEngine       auditEng("audit.log");

    // Create demo data only if files were empty / just created
    if (procurement.tenders().empty()) {
        // Find certified and regular user IDs
        int certId = -1, regId = -1;
        auth.users().forEach([&](const User& u) {
            if (u.role == Role::CERTIFIED && certId < 0) certId = u.id;
            if (u.role == Role::REGULAR   && regId  < 0) regId  = u.id;
        });
        if (certId > 0 && regId > 0)
            procurement.createDemoData(certId, regId);
    }

    // Seed evaluator rotation with certified users
    auth.users().forEach([&](const User& u) {
        if (u.role == Role::CERTIFIED) auditEng.addEvaluator(u.id);
    });

    auditEng.logAction("system", "SYSTEM", "APPLICATION_START");

    // --- Shared app context ----------------------------------------
    AppContext ctx;

    // --- Screen components (created once) --------------------------
    auto loginComp      = makeLoginScreen     (ctx, auth, auditEng);
    auto dashComp       = makeDashboard       (ctx, auth, procurement, auditEng);
    auto tenderComp     = makeTenderScreen    (ctx, procurement, auditEng);
    auto bidComp        = makeBidScreen       (ctx, procurement, auditEng);
    auto createTComp    = makeCreateTenderScreen(ctx, procurement, auditEng);
    auto evalComp       = makeEvaluationScreen(ctx, procurement, evaluation, auditEng);
    auto adminComp      = makeAdminScreen     (ctx, auth, procurement, auditEng);
    auto auditComp      = makeAuditScreen     (ctx, auditEng);

    // Tab container for all logged-in pages (index = page constant - 1)
    // PAGE_DASHBOARD=1 … PAGE_AUDIT=7  → indices 0..6
    std::vector<Component> pages = {
        dashComp, tenderComp, bidComp, createTComp, evalComp, adminComp, auditComp
    };
    int pageTabIdx = 0; // mirrors currentPage - 1

    auto pageTab = Container::Tab(pages, &pageTabIdx);

    // --- Sidebar menu state ----------------------------------------
    std::vector<MenuItem> menuSpec;
    std::vector<std::string> menuLabels;
    int menuSelected = 0;

    auto rebuildMenu = [&]() {
        menuSpec   = buildMenu(ctx.currentUser.role);
        menuLabels.clear();
        for (auto& m : menuSpec) menuLabels.push_back(m.label);
        menuSelected = 0;
        pageTabIdx   = 0;
    };

    MenuOption mopt;
    mopt.on_change = [&] {
        if (menuSelected < (int)menuSpec.size()) {
            ctx.currentPage = menuSpec[menuSelected].page;
            pageTabIdx      = ctx.currentPage - 1;
        }
    };
    auto sidebar = Menu(&menuLabels, &menuSelected, mopt);

    auto mainContainer = Container::Horizontal({ sidebar, pageTab });

    // --- Keyboard shortcuts helper ---------------------------------
    auto shortcutHelp = [](int page) -> std::string {
        switch (page) {
            case PAGE_TENDERS:
                return "Up/Down:Select  Enter:Detail  Esc:Back  Tab:Navigate";
            case PAGE_SUBMIT_BID:
                return "Tab:Next Field  Enter:Submit";
            case PAGE_CREATE_TENDER:
                return "Tab:Next Field  Enter:Action";
            case PAGE_EVALUATE:
                return "Enter:Award  Tab:Navigate";
            case PAGE_ADMIN:
                return "Tab:Switch Tab  Up/Down:Navigate  Enter:Action";
            case PAGE_AUDIT:
                return "Tab:Filter Input  Enter:Apply";
            default:
                return "Tab:Navigate  Enter:Select  Q:Quit";
        }
    };

    // --- Root component --------------------------------------------
    auto screen = ScreenInteractive::Fullscreen();

    ctx.navigate = [&](int page) {
        ctx.currentPage = page;
        pageTabIdx      = page - 1;
        // Sync sidebar selection
        for (int i = 0; i < (int)menuSpec.size(); ++i)
            if (menuSpec[i].page == page) { menuSelected = i; break; }
        screen.PostEvent(Event::Custom);
    };
    ctx.refresh = [&] { screen.PostEvent(Event::Custom); };

    auto root = Renderer(mainContainer, [&]() -> Element {
        if (!ctx.isLoggedIn) {
            return loginComp->Render();
        }

        // Keep sidebar synced
        pageTabIdx = ctx.currentPage - 1;
        for (int i = 0; i < (int)menuSpec.size(); ++i)
            if (menuSpec[i].page == ctx.currentPage) { menuSelected = i; break; }

        auto sidebarEl = vbox({
            text("") ,
            sidebar->Render(),
            filler(),
        }) | border | size(WIDTH, EQUAL, 22);

        auto contentEl = pageTab->Render() | flex;

        return vbox({
            makeTopBar(ctx),
            separator(),
            hbox({ sidebarEl, contentEl }) | flex,
            makeBottomBar(shortcutHelp(ctx.currentPage)),
        });
    }) | CatchEvent([&](Event e) -> bool {
        // Global quit
        if (e == Event::Character('q') || e == Event::Character('Q')) {
            if (!ctx.isLoggedIn) { screen.ExitLoopClosure()(); return true; }
        }

        if (!ctx.isLoggedIn) {
            bool handled = loginComp->OnEvent(e);
            // After successful login rebuild sidebar menu
            if (ctx.isLoggedIn) rebuildMenu();
            return handled;
        }

        return mainContainer->OnEvent(e);
    });

    // --- Clock thread: refresh UI every second --------------------
    std::atomic<bool> running{true};
    std::thread clockThread([&] {
        while (running.load()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            screen.PostEvent(Event::Custom);
        }
    });

    screen.Loop(root);

    running.store(false);
    clockThread.join();

    auditEng.logAction("system", "SYSTEM", "APPLICATION_STOP");
    return 0;
}
