// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/AudioUnit/SetColor.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

SetColorAction::SetColorAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::SetColor*>(base)) )
{
    _tasks[0] = [this](ControlContext &ctx) { setColor(ctx); };
}

SetColorAction::~SetColorAction() {

}

void SetColorAction::setColor(ControlContext &ctx) {
    AudioUnitView *uView = ctx.projectView->getUnitById(_action.targetId);
    if(!uView) {
        LOG_FAIL("Failed to find view for ID %u", _action.targetId);
        abort(); return;
    }
    
    Color clrToSet;

    if(direction() == ActionDirection::Forward) { 
        _oldColor = uView->color();
        clrToSet = _action.color;
    } else {
        clrToSet = _oldColor;
    }
    
    uView->color(clrToSet);

    finished();
}

std::unique_ptr<ActionExecutable> createSetColorAction(const ActionBase *base) {
    return std::make_unique<SetColorAction>(base);
}

}