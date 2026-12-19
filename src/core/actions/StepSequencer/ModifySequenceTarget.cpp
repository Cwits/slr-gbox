// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/StepSequencer/ModifySequenceTarget.h"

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

ModifySequenceTargetAction::ModifySequenceTargetAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifySequenceTarget*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifySequenceTargetAction::~ModifySequenceTargetAction() {

}

void ModifySequenceTargetAction::prepareRt(ControlContext &ctx) {
    Sequence * editable = ctx.project->stepSequencer()->findSequenceById(_action.sequenceId);
    if(!editable) {
        LOG_FAIL("Failed to find sequence %u", _action.sequenceId);
        abort();
        return;
    }
            
    const AudioUnit * unit = ctx.project->getUnitById(_action.targetId);
    if(!unit) {
        LOG_FAIL("No such unit with id  %u", _action.targetId);
        abort();
        return;
    }

    _flatModEvent.editable = editable;
    _flatModEvent.addTarget = _action.addTarget;
    _flatModEvent.target = unit;
    _flatModEvent.completed.store(false, std::memory_order_relaxed);
    
    _task = makeRtTask(&_flatModEvent);
    ctx.EmitRtTask(&_task);
    waitUntil(_flatModEvent.completed, 1);
}
void ModifySequenceTargetAction::updateView(ControlContext &ctx) {
    std::shared_ptr<slr::SequenceView> sview = ctx.projectView->stepSequencer()->findSequenceById(_action.sequenceId);
    sview->update(true);
    // //ui pulls by himself

    finished();
}

void ModifySequenceTargetAction::ModifyEvent::execRT(/*const AudioContext &ctx*/) {
    std::array<const AudioUnit*, TARGET_COUNT> &arr = editable->_targets;
    if(addTarget) {

        bool done = false;
        for(int i=0; i<TARGET_COUNT; ++i) {
            if(arr[i] == nullptr) {
                arr[i] = target;
                done = true;
                break;
            }
        }

        if(!done) {
            ///idk...
            arr[TARGET_COUNT-1] = target;
        }
    } else {
        for(int i=0; i<TARGET_COUNT; ++i) {
            if(arr[i] == target) {
                arr[i] = nullptr;
                break;
            }
        }
    }

    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createModifySequenceTargetAction(const ActionBase *base) {
    return std::make_unique<ModifySequenceTargetAction>(base);
}

}