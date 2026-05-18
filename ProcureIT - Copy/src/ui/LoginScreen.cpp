#include "ui/LoginScreen.h"
#include "ui/UIHelpers.h"
#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>
#include <memory>

using namespace ftxui;

static const std::vector<std::string> kLogo = {
    " ____  ____   ___   ____ _   _ ____  ___ _____ ",
    "|  _ \\|  _ \\ / _ \\ / ___| | | |  _ \\|_ _|_   _|",
    "| |_) | |_) | | | | |   | | | | |_) || |  | |  ",
    "|  __/|  _ <| |_| | |___| |_| |  _ < | |  | |  ",
    "|_|   |_| \\_\\\\___/ \\____|\\___/|_| \\_\\___| |_|  ",
};

Component makeLoginScreen(AppContext& ctx,
                           AuthEngine& auth,
                           AuditEngine& audit) {
    struct S {
        std::string email;
        std::string password;
        std::string error;
        std::string regName;
        std::string regEmail;
        std::string regPass;
        std::string regPass2;
        int         showRegister = 0;  // 0=login, 1=register (used as Tab index)
    };
    auto s = std::make_shared<S>();

    InputOption pwOpt;
    pwOpt.password = true;
    InputOption regPwOpt;
    regPwOpt.password = true;
    InputOption regPw2Opt;
    regPw2Opt.password = true;

    auto emailInput   = Input(&s->email,    "Email");
    auto passInput    = Input(&s->password, "Password", pwOpt);

    auto regNameInput  = Input(&s->regName,  "Full Name");
    auto regEmailInput = Input(&s->regEmail, "Email");
    auto regPassInput  = Input(&s->regPass,  "Password", regPwOpt);
    auto regPass2Input = Input(&s->regPass2, "Confirm Password", regPw2Opt);

    auto loginBtn = Button("  Login  ", [&ctx, &auth, &audit, s] {
        if (auth.login(s->email, s->password)) {
            ctx.currentUser = auth.currentUser();
            ctx.isLoggedIn  = true;
            ctx.currentPage = PAGE_DASHBOARD;
            s->error.clear();
            audit.logAction(ctx.currentUser.name,
                            roleToString(ctx.currentUser.role),
                            "LOGIN_SUCCESS");
        } else {
            s->error = "Invalid email or password.";
            audit.logAction(s->email, "UNKNOWN", "LOGIN_FAILED");
        }
    }, ButtonOption::Simple());

    auto showRegBtn = Button(" Register ", [s] {
        s->showRegister = 1;
        s->error.clear();
    }, ButtonOption::Simple());

    auto doRegBtn = Button("  Create Account  ", [&auth, &audit, s] {
        if (s->regName.empty() || s->regEmail.empty() || s->regPass.empty()) {
            s->error = "All fields are required.";
            return;
        }
        if (s->regPass != s->regPass2) {
            s->error = "Passwords do not match.";
            return;
        }
        if (s->regPass.size() < 6) {
            s->error = "Password must be at least 6 characters.";
            return;
        }
        if (auth.registerUser(s->regName, s->regEmail, s->regPass)) {
            s->showRegister = 0;
            s->error = "";
            audit.logAction(s->regName, "REGULAR", "REGISTER_SUCCESS");
            s->email    = s->regEmail;
            s->password.clear();
        } else {
            s->error = "Email already in use.";
        }
    }, ButtonOption::Simple());

    auto backBtn = Button("  Back to Login  ", [s] {
        s->showRegister = 0;
        s->error.clear();
    }, ButtonOption::Simple());

    auto loginContainer = Container::Vertical({
        emailInput, passInput,
        Container::Horizontal({ loginBtn, showRegBtn }),
    });

    auto regContainer = Container::Vertical({
        regNameInput, regEmailInput, regPassInput, regPass2Input,
        Container::Horizontal({ doRegBtn, backBtn }),
    });

    // Use both containers; CatchEvent routes events to the active one
    auto root = Container::Tab({ loginContainer, regContainer }, &s->showRegister);

    return Renderer(root, [=, &ctx]() -> Element {
        Elements logoLines;
        for (auto& l : kLogo)
            logoLines.push_back(text(l) | color(Color::Cyan) | bold);

        auto header = vbox({
            vbox(logoLines),
            text("") ,
            text("  Digital Public Procurement Management System  ")
                | bold | color(Color::White) | center,
            text(""),
        });

        Element body;
        if (s->showRegister == 0) {
            body = vbox({
                text(" Email ") | color(Color::Cyan),
                emailInput->Render() | border | size(WIDTH, EQUAL, 50),
                text(" Password ") | color(Color::Cyan),
                passInput->Render()  | border | size(WIDTH, EQUAL, 50),
                text(""),
                hbox({
                    loginBtn->Render(),
                    text("  "),
                    showRegBtn->Render(),
                }) | center,
                text(""),
                s->error.empty() ? text("") : errorBox(s->error),
            });
        } else {
            body = vbox({
                sectionTitle("Create Account"),
                text(" Full Name ") | color(Color::Cyan),
                regNameInput->Render()  | border | size(WIDTH, EQUAL, 50),
                text(" Email ")     | color(Color::Cyan),
                regEmailInput->Render() | border | size(WIDTH, EQUAL, 50),
                text(" Password ")  | color(Color::Cyan),
                regPassInput->Render()  | border | size(WIDTH, EQUAL, 50),
                text(" Confirm ") | color(Color::Cyan),
                regPass2Input->Render() | border | size(WIDTH, EQUAL, 50),
                text(""),
                hbox({
                    doRegBtn->Render(),
                    text("  "),
                    backBtn->Render(),
                }) | center,
                text(""),
                s->error.empty() ? text("") : errorBox(s->error),
            });
        }

        return vbox({
            filler(),
            header | center,
            body   | center,
            filler(),
            makeBottomBar("Tab:Next  Enter:Select  Esc:Quit"),
        });
    });
}
