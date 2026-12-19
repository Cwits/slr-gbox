// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/StepSequencer/CreateNewSequence.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/StepSequencer.h"
#include "core/RenderPlan.h"

#include "snapshots/ProjectView.h"
#include "snapshots/SequenceView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

CreateNewSequenceAction::CreateNewSequenceAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::CreateNewSequence*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

CreateNewSequenceAction::~CreateNewSequenceAction() {

}

void CreateNewSequenceAction::prepareRt(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        Sequence * seq = ctx.project->stepSequencer()->createNewSequence();
        seq->initDefault(ctx.project->timeline());

        _createdPtr = seq;
                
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
        LOG_FAIL("Not working yet");
        abort();
        return;
        _rflat.engine = ctx.project->stepSequencer();
        _rflat.tofind = _createdPtr;
        _rflat.completed.store(false);
        _task = makeRtTask(&_rflat);
                
        ctx.EmitRtTask(&_task);
        waitUntil(_rflat.completed, 1);
    }
}

void CreateNewSequenceAction::updateView(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        ctx.project->swapPlan();
        std::shared_ptr<SequenceView> seqv = ctx.projectView->stepSequencer()->createSequenceView(_createdPtr);

        UIControls::createSequenceUI(seqv);
    } else {
        //UI will remove itself
        LOG_WARN("Deleting UI not finished"); //but delete it from UI, not from here
        // _rflat.extracted.release();
    }
    finished();
}


void CreateNewSequenceAction::AddFlat::execRT() {
    // engine->playable().push_back(newSeq);
    completed.store(true, std::memory_order_release);
}

void CreateNewSequenceAction::RemoveFlat::execRT() {
    // std::vector<Sequence*> & vec = engine->playable();
    
    // auto it = std::find_if(vec.begin(), vec.end(), [ptr = tofind](const Sequence * s) {
    //     return ptr == s;
    // });

    // if(it != vec.end()) {
    //     vec.erase(it);
    // }

    // completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createCreateNewSequenceAction(const ActionBase *base) {
    return std::make_unique<CreateNewSequenceAction>(base);
}

}