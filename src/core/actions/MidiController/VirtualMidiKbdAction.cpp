// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/MidiController/VirtualMidiKbdAction.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/MidiEvent.h"
#include "core/MidiController.h"

#include "common/logger.h"

namespace slr {

VMKTriggerAction::VMKTriggerAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::VMKTrigger*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { addNote(ctx); };
}

VMKTriggerAction::~VMKTriggerAction() {

}

void VMKTriggerAction::addNote(ControlContext &ctx) {
    if(_action.note < 0 || _action.note > 127) {
        LOG_FAIL("Wrong note value %d expected >= 0 and <= 127", _action.note); 
        abort();
        return; 
    }

    if(_action.velocity < 0 || _action.velocity > 127) {
        LOG_FAIL("Wrong note velocity %d expected >= 0 and <= 127", _action.velocity); 
        abort();
        return;
    }

    if(_action.channel < 0 || _action.channel > 15) {
        LOG_FAIL("Wrong note channel %d expected >= 0 and <= 15", _action.channel); 
        abort();
        return; 
    }

    slr::MidiEvent ev;
    ev.type = _action.isPressed ? slr::MidiEventType::NoteOn : slr::MidiEventType::NoteOff;
    ev.channel = _action.channel;
    ev.note = _action.note;
    ev.velocity = _action.velocity;
    ev.offset = 0;

    ctx.midiController->addVirtualKbdEvent(ev);
    
    finished();
}

std::unique_ptr<ActionExecutable> createVMKTriggerAction(const ActionBase *base) {
    return std::make_unique<VMKTriggerAction>(base);
}

}