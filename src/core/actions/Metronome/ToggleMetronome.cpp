// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Metronome/ToggleMetronome.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/Metronome.h"
#include "core/utility/helper.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

ToggleMetronomeAction::ToggleMetronomeAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ToggleMetronome*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ToggleMetronomeAction::~ToggleMetronomeAction() {

}

void ToggleMetronomeAction::prepareRt(ControlContext &ctx) {
    Metronome *metro = ctx.project->metronome();
    bool oldState = metro->mute();

    _flat.target = metro;
    _flat.parameterId = metro->muteId();
    _flat.value = boolToFloat( (oldState ? false : true) );
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}

void ToggleMetronomeAction::updateView(ControlContext &ctx) {
    bool val = floatToBool(_flat.value);
    UIControls::updateMetronomeState(val ? false : true);
    // _action.completed();

    finished();
}

std::unique_ptr<ActionExecutable> createToggleMetronomeAction(const ActionBase *base) {
    return std::make_unique<ToggleMetronomeAction>(base);
}

}