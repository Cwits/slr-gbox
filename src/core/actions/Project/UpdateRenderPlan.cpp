// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/UpdateRenderPlan.h"
#include "core/actions/ActionBase.h"

#include "core/utility/ControlContext.h"

#include "core/Project.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

UpdateRenderPlanAction::UpdateRenderPlanAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::UpdateRenderPlan*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { waitComplete(ctx); };
}

UpdateRenderPlanAction::~UpdateRenderPlanAction() {

}

void UpdateRenderPlanAction::prepareRt(ControlContext &ctx) {
    const RenderPlan * plan = ctx.project->getSwappablePlan(ctx, (uint16_t)PlanBuilder::PlanRebuild::All);
    if(!plan) {
        LOG_ERROR("Failed to rebuild plan");
        abort();
        return;
    }

    _flat.plan = plan;
    _flat.engine = ctx.engine;
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);
    
    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}

void UpdateRenderPlanAction::waitComplete(ControlContext &ctx) {
    finished();
}

std::unique_ptr<ActionExecutable> createUpdateRenderPlanAction(const ActionBase *base) {
    return std::make_unique<UpdateRenderPlanAction>(base);
}

}