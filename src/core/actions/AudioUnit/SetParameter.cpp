// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/AudioUnit/SetParameter.h"
#include "core/actions/ActionBase.h"
#include "core/primitives/AudioUnit.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"

#include "common/logger.h"

namespace slr {

SetParameterAction::SetParameterAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::SetParameter*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

SetParameterAction::~SetParameterAction() {

}

void SetParameterAction::prepareRt(ControlContext &ctx) {
    // LOG_INFO("Set parameter event targetid: %u, parameterid: %u, value: %f",
                        // _action.targetId, _action.parameterId, _action.value);
            
    AudioUnit * target = ctx.project->getUnitById(_action.targetId);
    if(!target) {
        LOG_ERROR("No target with such id %u", _action.targetId);
        abort();
        return;
    }

    if(!target->hasParameterWithId(_action.parameterId)) {
        LOG_ERROR("Target don't have parameter with id %u", _action.parameterId);
        abort();
        return;
    }

    _flat.completed.store(false);
    _flat.target = target;

    if(direction() == ActionDirection::Forward) {
        _oldValue.targetId = _action.targetId;
        _oldValue.parameterId = _action.parameterId;
        _oldValue.value = target->getParameterRaw(_action.parameterId);
                
        _flat.parameterId = _action.parameterId;
        _flat.value = _action.value;
    } else {
        _flat.parameterId = _oldValue.parameterId;
        _flat.value = _oldValue.value;
    }

    _task = makeRtTask(&_flat);

            
    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}

void SetParameterAction::updateView(ControlContext &ctx) {
    //update snapshot
    AudioUnitView *uview = ctx.projectView->getUnitById(_action.targetId);
    if(!uview) { 
        LOG_ERROR("Failed to find unit view for id %u", _action.targetId);
        abort();
        return;
    }

    if(direction() == ActionDirection::Forward)
        uview->setParameter(_action.parameterId, _action.value);
    else 
        uview->setParameter(_oldValue.parameterId, _oldValue.value);
    
    finished();
}

std::unique_ptr<ActionExecutable> createSetParameterAction(const ActionBase *base) {
    return std::make_unique<SetParameterAction>(base);
}

}
