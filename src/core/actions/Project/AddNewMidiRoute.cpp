// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/AddNewMidiRoute.h"
#include "core/actions/ActionBase.h"

#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/RenderPlan.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

AddNewMidiRouteAction::AddNewMidiRouteAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::AddNewMidiRoute*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

AddNewMidiRouteAction::~AddNewMidiRouteAction() {

}

void AddNewMidiRouteAction::prepareRt(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        if(!ctx.project->evaluateRoute(_action.route)) {
            UIControls::floatingWarning("Invalid route");
            LOG_FAIL("Invalid route");
            abort();
            return;
        }
        
        ctx.project->addRoute(_action.route);
    } else {
        const std::vector<MidiRoute> & mroutes = ctx.project->midiRoutes();
        std::size_t idx = 0;
        bool found = false;

        for(const MidiRoute &r : mroutes) {
            if(r == _action.route) {
                found = true;
                break;
            }
            idx++;
        }

        if(!found) {
            LOG_FAIL("not found route");
            abort();
            return;
        }

        ctx.project->removeMidiRoute(idx);
    }

    if(_action.swapPlan) {
        const RenderPlan * plan = ctx.project->getSwappablePlan(ctx, (uint16_t)PlanBuilder::PlanRebuild::All);
        if(!plan) {
            LOG_FAIL("Failed to rebuild plan");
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
void AddNewMidiRouteAction::updateView(ControlContext &ctx) {
    ctx.projectView->updateRoutes(ctx.project->midiRoutes());
    _action.finished();
            
    finished();
}

std::unique_ptr<ActionExecutable> createAddNewMidiRouteAction(const ActionBase *base) {
    return std::make_unique<AddNewMidiRouteAction>(base);
}

}
