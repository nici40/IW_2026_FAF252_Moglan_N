#pragma once
#include <ftxui/component/component.hpp>
#include "AppContext.h"
#include "engine/AuditEngine.h"

ftxui::Component makeAuditScreen(AppContext& ctx, AuditEngine& audit);
