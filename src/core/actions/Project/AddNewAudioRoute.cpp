// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/AddNewAudioRoute.h"
#include "core/actions/ActionBase.h"

#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/RenderPlan.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

AddNewRouteAction::AddNewRouteAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::AddNewAudioRoute*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

AddNewRouteAction::~AddNewRouteAction() {

}

void AddNewRouteAction::prepareRt(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        if(!ctx.project->evaluateRoute(_action.route)) {
            UIControls::floatingWarning("Invalid route");
            LOG_ERROR("Invalid route");
            abort();
            return;
        }
            
        ctx.project->addRoute(_action.route);
    } else {
        const std::vector<AudioRoute> & aroutes = ctx.project->routes();
        std::size_t idx = 0;
        bool found = false;

        for(const AudioRoute &r : aroutes) {
            if(r == _action.route) {
                found = true;
                break;
            }
            idx++;
        }

        if(!found) {
            LOG_ERROR("not found route");
            abort();
            return;
        }

        ctx.project->removeRoute(idx);
    }
            
    if(_action.swapPlan) {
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
    } else {
        gotoStep(1);
    }
}
void AddNewRouteAction::updateView(ControlContext &ctx) {
    if(_action.swapPlan) {
        ctx.project->swapPlan();
    }
    ctx.projectView->updateRoutes(ctx.project->routes());
    // UIControls::updateRouteManager();
    _action.finished();

    finished();
}

std::unique_ptr<ActionExecutable> createAddNewRouteAction(const ActionBase *base) {
    return std::make_unique<AddNewRouteAction>(base);
}

}
