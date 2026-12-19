// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/StepSequencer/ModifySequence.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/AudioUnit.h"
#include "core/Project.h"
#include "core/StepSequencer.h"

#include "snapshots/ProjectView.h"
#include "snapshots/SequenceView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

ModifySequenceAction::ModifySequenceAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifySequence*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifySequenceAction::~ModifySequenceAction() {

}

void ModifySequenceAction::prepareRt(ControlContext &ctx) {
    Sequence * editable = ctx.project->stepSequencer()->findSequenceById(_action.sequenceId);
    if(!editable) {
        LOG_FAIL("Failed to find sequence %u", _action.sequenceId);
        abort();
        return;
    }
            
    uint32_t stepCount;
    if(_action.stepCount) {
        stepCount = _action.stepCount.value();
        if(stepCount > EVENTS_COUNT) {
            LOG_FAIL("Too much steps for sequence");
            abort();
            return;
        }
    } else {
        stepCount = editable->_stepCount;
    }

    StepDuration dur;
    if(_action.duration) dur = _action.duration.value();
    else dur = editable->stepDuration();

    _flatModify.tl = &ctx.project->timeline();
    _flatModify.stepCount = stepCount;
    _flatModify.duration = dur;
    _flatModify.editable = editable;
    _flatModify.completed.store(false, std::memory_order_relaxed);

    _task = makeRtTask(&_flatModify);
    ctx.EmitRtTask(&_task);
    waitUntil(_flatModify.completed, 1);
}

void ModifySequenceAction::updateView(ControlContext &ctx) {
    std::shared_ptr<slr::SequenceView> sview = ctx.projectView->stepSequencer()->findSequenceById(_action.sequenceId);
    sview->update(true);
    // //ui pulls by himself

    finished();
}

void ModifySequenceAction::Modify::execRT() {
    if(editable->stepDuration() != duration) {
        // editable->recalculateEventPositions(*tl, duration);
        editable->setDuration(duration);
    }

    if(editable->_stepCount != stepCount) {
        editable->_stepCount = stepCount;
    }

    completed.store(true, std::memory_order_release);

}

std::unique_ptr<ActionExecutable> createModifySequenceAction(const ActionBase *base) {
    return std::make_unique<ModifySequenceAction>(base);
}

}