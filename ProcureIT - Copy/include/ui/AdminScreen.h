#pragma once
#include <ftxui/component/component.hpp>
#include "AppContext.h"
#include "engine/AuthEngine.h"
#include "engine/ProcurementEngine.h"
#include "engine/AuditEngine.h"

ftxui::Component makeAdminScreen(AppContext& ctx,
                                  AuthEngine& auth,
                                  ProcurementEngine& procurement,
                                  AuditEngine& audit);
