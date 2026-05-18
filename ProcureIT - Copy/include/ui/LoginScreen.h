#pragma once
#include <ftxui/component/component.hpp>
#include "AppContext.h"
#include "engine/AuthEngine.h"
#include "engine/AuditEngine.h"

ftxui::Component makeLoginScreen(AppContext& ctx,
                                  AuthEngine& auth,
                                  AuditEngine& audit);
