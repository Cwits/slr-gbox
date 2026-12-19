// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/ModulationEngine/CreateNewModulation.h"
#include "core/actions/ActionBase.h"

#include "core/utility/ControlContext.h"

#include "core/RtEngine.h" //for sample rate
#include "core/drivers/AudioDriver.h" //for sample rate
#include "core/ModulationEngine.h"
#include "core/Project.h"
#include "core/RenderPlan.h"

#include "snapshots/ProjectView.h"
#include "snapshots/ModulationView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

CreateNewModulationAction::CreateNewModulationAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::CreateNewModulation*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

CreateNewModulationAction::~CreateNewModulationAction() {

}

void CreateNewModulationAction::prepareRt(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        ModulationEngine * engine = ctx.project->modulationEngine();
                    
        ModulationPattern *ptrn = engine->createNewModulationPattern(ctx.engine->driver()->bufferSize(), ctx.engine->driver()->sampleRate());
        if(ptrn == nullptr) { 
            LOG_FAIL("Full"); 
            abort(); 
            return; 
        }
        //but actually need to prepare and swap modulation struct in render plan - the same way as with sequences, but this a bit later...
        _createdPtrn = ptrn;
                    
        const RenderPlan * plan = ctx.project->getSwappablePlan(ctx, (uint16_t)PlanBuilder::PlanRebuild::All);
        if(!plan) {
            LOG_FAIL("Failed to rebuild Render Plan");
            abort();
            return;
        }

        _flatSwap.plan = plan;
        _flatSwap.engine = ctx.engine;
        _flatSwap.completed.store(false);
        _task = makeRtTask(&_flatSwap);

        ctx.EmitRtTask(&_task);
        waitUntil(_flatSwap.completed, 1);
    } else {
        LOG_WARN("Not implemented yet");
        abort();
        return;
        _rflat.engine = ctx.project->modulationEngine();
        _rflat.createdPtrn = _createdPtrn;
        _rflat.completed.store(false);
        _task = makeRtTask(&_rflat);

        ctx.EmitRtTask(&_task);
        waitUntil(_rflat.completed, 1);
    }
}
void CreateNewModulationAction::updateView(ControlContext &ctx) {
    ctx.project->swapPlan();
    std::shared_ptr<ModulationPatternView> modView = ctx.projectView->modulationEngine()->createModulationView(_createdPtrn);
                
    UIControls::createModulationUI(modView);

    finished();
}

void CreateNewModulationAction::NewModulation::execRT() {
    // engine->playable().push_back(createdPtrn);
    completed.store(true, std::memory_order_release);
}

void CreateNewModulationAction::RemoveMod::execRT() {
    // std::vector<ModulationPattern*> &v = engine->playable();

    // auto it = std::find_if(
    //     v.begin(),
    //     v.end(),
    //     [ptr = createdPtrn](const ModulationPattern *p) {
    //         return ptr == p;
    //     }
    // );

    // if(it != v.end()) {
    //     v.erase(it);
    // }

    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createCreateNewModulationAction(const ActionBase *base) {
    return std::make_unique<CreateNewModulationAction>(base);
}

}