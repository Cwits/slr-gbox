// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Timeline/ChangeTimelineState.h"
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
	
ChangeTimelineStateAction::ChangeTimelineStateAction(const ActionBase *base) :
	_action( *(static_cast<const Actions::ChangeTimelineState*>(base)) ) 
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}
ChangeTimelineStateAction::~ChangeTimelineStateAction() {}

void ChangeTimelineStateAction::prepareRt(ControlContext &ctx) {
	_flat.tl = &ctx.project->timeline();
	_flat.state = _action.state;
	_flat.completed.store(false);

	_task = makeRtTask(&_flat);
	ctx.EmitRtTask(&_task);
	waitUntil(_flat.completed, 1);
}
void ChangeTimelineStateAction::updateView(ControlContext &ctx) {
	ctx.projectView->timeline().update();
	UIControls::updateTimeline(false);
        	 
	finished();
}

void ChangeTimelineStateAction::ChangeTimelineState::execRT() {
	tl->setTimelineState(state);
	completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createChangeTimelineStateAction(const ActionBase*base) {
    return std::make_unique<ChangeTimelineStateAction>(base);
}


}