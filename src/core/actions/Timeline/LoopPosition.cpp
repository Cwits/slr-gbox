// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Timeline/LoopPosition.h"
#include "core/actions/ActionBase.h"

#include "core/primitives/AudioUnit.h"
#include "core/utility/ControlContext.h"
#include "core/Project.h"
#include "core/Timeline.h"

#include "snapshots/ProjectView.h"
#include "snapshots/TimelineView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>
#include <memory>

namespace slr {
	
LoopPositionAction::LoopPositionAction(const ActionBase *base) :
	_action( *(static_cast<const Actions::LoopPosition*>(base)) ) 
{
	_tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}
LoopPositionAction::~LoopPositionAction() {}

void LoopPositionAction::prepareRt(ControlContext &ctx) {
	if(direction() == ActionDirection::Forward) {
		_oldValues.start = ctx.project->timeline().loopStartFrame();
		_oldValues.end = ctx.project->timeline().loopEndFrame();
		
		_flat.start = _action.start;
		_flat.end = _action.end;
	} else {
		_flat.start = _oldValues.start;
		_flat.end = _oldValues.end;
	}

	_flat.tl = &ctx.project->timeline();
	_flat.completed.store(false);
	_task = makeRtTask(&_flat);
	
	ctx.EmitRtTask(&_task);
	waitUntil(_flat.completed, 1);
}
void LoopPositionAction::updateView(ControlContext &ctx) {
	ctx.projectView->timeline().update();
	UIControls::updateTimeline(false);
			
	finished();
}

void LoopPositionAction::SetLoopPosition::execRT() {
	tl->setLoopPosition(start, end);
	completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createLoopPositionAction(const ActionBase*base) {
    return std::make_unique<LoopPositionAction>(base);
}


}