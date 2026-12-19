// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/StepSequencer/ModifySequenceLayer.h"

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

ModifySequenceLayerAction::ModifySequenceLayerAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifySequenceLayer*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifySequenceLayerAction::~ModifySequenceLayerAction() {

}

void ModifySequenceLayerAction::prepareRt(ControlContext &ctx) {
    Sequence * editable = ctx.project->stepSequencer()->findSequenceById(_action.sequenceId);
    if(!editable) {
        LOG_FAIL("Failed to find sequence %u", _action.sequenceId);
        abort();
        return;
    }
            
    if(_action.layer > LAYERS_COUNT) {
        LOG_FAIL("Too big layer num");
        abort();
        return;
    }
    
    Sequence::Layer &l = editable->_layers[_action.layer];

    int note = 0;
    if(_action.note) {
        note = _action.note.value();
        if(note > 127) {
            LOG_FAIL("Note too big %i", note);
            abort();
            return;
        }
    } else {
        note = l._note;
    }
    
    int velocity = 0;
    if(_action.velocity) {
        velocity = _action.velocity.value();
        if(velocity > 127) {
            LOG_FAIL("Velocity too big %i", velocity);
            abort();
            return;
        }
    } else {
        velocity = l._velocity;
    }

    bool mute = false;
    if(_action.mute) mute = _action.mute.value();
    else mute = l._mute;

    bool active = false;
    if(_action.active) active = _action.active.value();
    else active = l._active;

    const AudioUnit * target = nullptr;
    if(_action.targetId) {
        target = ctx.project->getUnitById(_action.targetId.value());
        if(!target) {
            LOG_FAIL("Failed to find unit with id %u", _action.targetId.value());
            abort();
            return;
        }
    } else {
        target = l._target;
    }

    _flatModLayer.editable = editable;
    _flatModLayer.layer = _action.layer;
    _flatModLayer.note = static_cast<uint8_t>(note);
    _flatModLayer.velocity = static_cast<uint8_t>(velocity);
    _flatModLayer.mute = mute;
    _flatModLayer.active = active;
    _flatModLayer.target = target;
    _flatModLayer.completed.store(false, std::memory_order_relaxed);

    _task = makeRtTask(&_flatModLayer);
    ctx.EmitRtTask(&_task);
    waitUntil(_flatModLayer.completed, 1);
}

void ModifySequenceLayerAction::updateView(ControlContext &ctx) {
    std::shared_ptr<slr::SequenceView> sview = ctx.projectView->stepSequencer()->findSequenceById(_action.sequenceId);
    sview->update(true);
    // //ui pulls by himself
    finished();
}

void ModifySequenceLayerAction::ModifyLayer::execRT(/*const AudioContext &ctx*/) {
    Sequence::Layer &l = editable->_layers[layer];
    l._note = note;
    l._velocity = velocity;
    l._mute = mute;
    l._active = active;
    l._target = target;

    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createModifySequenceLayerAction(const ActionBase *base) {
    return std::make_unique<ModifySequenceLayerAction>(base);
}

}