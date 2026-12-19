// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/DeleteUnit.h"
#include "core/actions/ActionBase.h"

#include "core/primitives/AudioUnit.h"
#include "core/utility/ControlContext.h"
#include "core/primitives/ClipItem.h"
#include "core/RenderPlan.h"
#include "core/Project.h"
// #include "core/UnitManager.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"
#include "snapshots/ClipContainerView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>
#include <memory>
#include <iostream>

namespace slr {
	
DeleteUnitAction::DeleteUnitAction(const ActionBase *base) :
	_action( *(static_cast<const Actions::DeleteUnit*>(base)) ) 
{
	_tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

DeleteUnitAction::~DeleteUnitAction() {
	//need some cleanup, as well as clip containers
	if(_unit) {
		_unit->destroy(_bmanptr);
		UIControls::deleteUI(_action.targetId);
	} //else we done redoing so things are empty
}

void DeleteUnitAction::prepareRt(ControlContext &ctx) {
	if(direction() == ActionDirection::Forward) {
		LOG_WARN("Need to save modulations, sequences and everything that is connected to this unit as well");

		UIControls::removeUI(_action.targetId);

		if(ctx.project->unitHaveRoutes(_action.targetId)) {
			saveAndRemoveRoutes(ctx);
		} else {
			gotoStep(1);
			return;
		}
	} else {
		//backward
		ctx.project->appendUnit(std::move(_unit));
		ctx.projectView->appendUnit(_unitView);
				
		if(_audioRoutes.size() > 0 || _midiRoutes.size() > 0) {
			for(auto &ar : _audioRoutes) ctx.project->addRoute(ar);
			for(auto &mr : _midiRoutes) ctx.project->addRoute(mr);

			ctx.projectView->updateRoutes(ctx.project->routes());
		} else {
			gotoStep(1);
			return;
		}
	}

	const RenderPlan * plan = ctx.project->getSwappablePlan(ctx, (uint16_t)PlanBuilder::PlanRebuild::All);
	if(!plan) {
		LOG_FAIL("Failed to rebuild plan");
		abort();
		return;
	}

	_flat.plan = plan;
	_flat.engine = ctx.engine;
	_flat.completed.store(false);
	_task = makeRtTask(&_flat);
					
	ctx.EmitRtTask(&_task);
	waitUntil(_flat.completed, 1);
}

void DeleteUnitAction::updateView(ControlContext &ctx) {
	if(direction() == ActionDirection::Forward) {
		_unitView = ctx.projectView->removeUnitView(_action.targetId);
		if(!_unitView) {
			abort();
			return;
		}
				
		_unit = ctx.project->removeUnit(_action.targetId);
		if(_unit == nullptr) {
			LOG_FAIL("Failed to find unit");
			abort();
			return;
		}
	} else {
		UIControls::restoreUI(_action.targetId);
	}
	finished();
}

std::unique_ptr<ActionExecutable> createDeleteUnitAction(const ActionBase*base) {
    return std::make_unique<DeleteUnitAction>(base);
}

void DeleteUnitAction::saveAndRemoveRoutes(ControlContext &ctx) {
	const std::vector<AudioRoute> &ar = ctx.project->routes();
	for(const AudioRoute &r : ar) {
		if(r._sourceType == AudioRoute::Type::INT && r._sourceId == _action.targetId) {
			_audioRoutes.push_back(r);
		} 
		if(r._targetType == AudioRoute::Type::INT && r._targetId == _action.targetId) {
			_audioRoutes.push_back(r);
		}
	}

	const std::vector<MidiRoute> &mr = ctx.project->midiRoutes();
	for(const MidiRoute &r : mr) {
		if(r._sourceType == MidiRoute::Type::INT && r._sourceId == _action.targetId) {
			_midiRoutes.push_back(r);
		} 
		if(r._targetType == MidiRoute::Type::INT && r._targetId == _action.targetId) {
			_midiRoutes.push_back(r);
		}
	}

	ctx.project->removeRoutesForId(_action.targetId);
	ctx.projectView->updateRoutes(ctx.project->routes());
}


}