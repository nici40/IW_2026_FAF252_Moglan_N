#include "ui/AuditScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>
#include <vector>
#include <algorithm>

using namespace ftxui;

Component makeAuditScreen(AppContext& ctx, AuditEngine& audit) {
    struct S {
        std::string filter;
        int         scrollOffset = 0;
    };
    auto s = std::make_shared<S>();

    auto filterInput = Input(&s->filter, "Filter by user or action...");
    auto clearBtn    = Button("  Clear Filter  ", [s] { s->filter.clear(); }, ButtonOption::Simple());

    auto root = Container::Vertical({
        filterInput,
        clearBtn,
    });

    return Renderer(root, [=, &ctx, &audit]() -> Element {
        if (!ctx.isLoggedIn || ctx.currentUser.role != Role::ADMIN)
            return vbox({ text(""), text("  Admin access required.") | color(Color::Red) });

        auto entries = audit.readLog();

        // Apply filter
        std::vector<AuditEntry> filtered;
        for (auto& e : entries) {
            if (s->filter.empty()) { filtered.push_back(e); continue; }
            // Case-insensitive search in raw line
            std::string rawLo = e.raw, fLo = s->filter;
            std::transform(rawLo.begin(), rawLo.end(), rawLo.begin(), ::tolower);
            std::transform(fLo.begin(),  fLo.end(),  fLo.begin(),  ::tolower);
            if (rawLo.find(fLo) != std::string::npos) filtered.push_back(e);
        }

        Elements lines;
        lines.push_back(
            hbox({
                text(" Total: " + std::to_string(entries.size()))   | color(Color::GrayLight),
                text("  Shown: " + std::to_string(filtered.size())) | color(Color::White),
                filler(),
                text(" Green=Success  ") | color(Color::Green),
                text(" Yellow=Warn ")    | color(Color::Yellow),
                text(" Red=Error ")      | color(Color::Red),
            })
        );
        lines.push_back(separator());

        // Show most recent first
        for (int i = (int)filtered.size() - 1; i >= 0; --i) {
            auto& e   = filtered[i];
            int   cat = AuditEngine::categorise(e.action);
            Color c   = cat == 2 ? Color::Red : cat == 1 ? Color::Yellow : Color::Green;
            lines.push_back(text(" " + e.raw) | color(c));
        }
        if (filtered.empty())
            lines.push_back(text("  No entries match the filter.") | color(Color::GrayLight));

        return vbox({
                text(""),
                sectionTitle("Audit Log Viewer"),
                hbox({
                    text("  Filter: ") | color(Color::Cyan),
                    filterInput->Render() | border | size(WIDTH, EQUAL, 40),
                    text("  "),
                    clearBtn->Render(),
                }),
                separator(),
                vbox(lines) | vscroll_indicator | yframe | flex,
        });
    });
}
