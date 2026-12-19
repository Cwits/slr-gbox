// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/AudioUnit/ToggleMidiThru.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/primitives/AudioUnit.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

ToggleMidiThruAction::ToggleMidiThruAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ToggleMidiThru*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ToggleMidiThruAction::~ToggleMidiThruAction() {

}

void ToggleMidiThruAction::prepareRt(ControlContext &ctx) {
    AudioUnit *unit = ctx.project->getUnitById(_action.targetId);
    if(!unit) {
        LOG_ERROR("Failed to find unit with id %u", _action.targetId);
        abort();
        return;
    }

    _flat.target = unit;
    if(direction() == ActionDirection::Forward) {
        _oldState = unit->isMidiThru();
        _flat.newState = _action.newState;
    } else {
        _flat.newState = _oldState;
    }

    _flat.completed.store(false);
    _task = makeRtTask(&_flat);
            
    ctx.EmitRtTask(&_task);

    waitUntil(_flat.completed, 1);
}

void ToggleMidiThruAction::updateView(ControlContext &ctx) {
    LOG_INFO("Midi thru for unit %u is set to %s", 
                _action.targetId, (_action.newState ? "true" : "false"));

    AudioUnitView * view = ctx.projectView->getUnitById(_action.targetId);
    if(!view) {
        LOG_ERROR("Failed to find unit view with id %u", _action.targetId);
        return;
    }

    if(direction() == ActionDirection::Forward) {
        view->setMidiThru(_action.newState);
    } else {
        view->setMidiThru(_oldState);
    }

    _action.finished();

    finished();
}


void ToggleMidiThruAction::ToggleThru::execRT() {
    target->setMidiThru(newState);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createToggleMidiThruAction(const ActionBase *base) {
    return std::make_unique<ToggleMidiThruAction>(base);
}

}