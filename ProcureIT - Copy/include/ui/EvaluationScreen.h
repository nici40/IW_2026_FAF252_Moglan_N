#pragma once
#include <ftxui/component/component.hpp>
#include "AppContext.h"
#include "engine/ProcurementEngine.h"
#include "engine/EvaluationEngine.h"
#include "engine/AuditEngine.h"

ftxui::Component makeEvaluationScreen(AppContext& ctx,
                                       ProcurementEngine& procurement,
                                       EvaluationEngine& evaluation,
                                       AuditEngine& audit);
