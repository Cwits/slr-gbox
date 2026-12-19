// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/StepSequencer/ModifySequenceEvent.h"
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

ModifySequenceEventAction::ModifySequenceEventAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifySequenceEvent*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifySequenceEventAction::~ModifySequenceEventAction() {

}

void ModifySequenceEventAction::prepareRt(ControlContext &ctx) {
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

    if(_action.eventNum > EVENTS_COUNT ||
        _action.eventNum > editable->_stepCount) {
        LOG_FAIL("Too big event num");
        abort();
        return;
    }

    Sequence::Layer &l = editable->_layers[_action.layer];
    StepEvent &ev = l._events[_action.eventNum];

    int note = 0;
    if(_action.note) {
        note = _action.note.value();
        if(note > 127) {
            LOG_FAIL("Note too big %i", note);
            abort();
            return;
        }
    } else {
        note = ev._event.note;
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
        velocity = ev._event.velocity;
    }

    bool enabled = false;
    if(_action.enabled) enabled = _action.enabled.value();
    else enabled = ev._enabled;


    _flatModEvent.editable = editable;
    _flatModEvent.layer = _action.layer;
    _flatModEvent.eventNum = _action.eventNum;
    _flatModEvent.enabled = enabled;
    _flatModEvent.note = static_cast<uint8_t>(note);
    _flatModEvent.velocity = static_cast<uint8_t>(velocity);
    _flatModEvent.completed.store(false, std::memory_order_relaxed);

    _task = makeRtTask(&_flatModEvent);
    ctx.EmitRtTask(&_task);
    waitUntil(_flatModEvent.completed, 1);
}

void ModifySequenceEventAction::updateView(ControlContext &ctx) {
    std::shared_ptr<slr::SequenceView> sview = ctx.projectView->stepSequencer()->findSequenceById(_action.sequenceId);
    sview->update(true);
    // //ui pulls by himself

    finished(); 
}

void ModifySequenceEventAction::ModifyEvent::execRT(/*const AudioContext &ctx*/) {
    StepEvent &ev = editable->_layers[layer]._events[eventNum];
    ev._enabled = enabled;
    ev._event.note = note;
    ev._event.velocity = velocity;

    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createModifySequenceEventAction(const ActionBase *base) {
    return std::make_unique<ModifySequenceEventAction>(base);
}

}