#pragma once
#include <ftxui/component/component.hpp>
#include "AppContext.h"
#include "engine/ProcurementEngine.h"
#include "engine/AuditEngine.h"

ftxui::Component makeCreateTenderScreen(AppContext& ctx,
                                         ProcurementEngine& procurement,
                                         AuditEngine& audit);
