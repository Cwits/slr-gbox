// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/CreateNewUnit.h"
#include "core/actions/ActionBase.h"
#include "core/primitives/AudioUnit.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/UnitManager.h"
#include  "core/actions/Actions.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

CreateNewUnitAction::CreateNewUnitAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::CreateNewUnit*>(base)) )
{
    _createdUnitId = 0;
    _view = nullptr;
    
    _tasks[0] = [this](auto &ctx) { createUnit(ctx); };
}

CreateNewUnitAction::~CreateNewUnitAction() {

}

void CreateNewUnitAction::createUnit(ControlContext &ctx) {
    if(direction() == ActionDirection::Forward) {
        const UnitDescriptor *desc = UnitManagerFactory::findUnit(_action.name);
        if(!desc) {
            LOG_FAIL("Failed to find module %s", _action.name.c_str());
            abort();
            return;
        }

        ID nextId = ctx.project->_generator.nextUnitId(_action.forcedId ? _action.forcedId.value() : 0);
        AudioUnit * au = ctx.project->createUnit(ctx.bufferManager, desc, nextId);
        if(!au) {
            LOG_FAIL("Failed to create RT Unit %s", _action.name.c_str());
            abort();
            return;
        }

        std::shared_ptr<AudioUnitView> view = ctx.projectView->createUnitView(ctx, desc, au);
        if(!view) {
            LOG_FAIL("Failed to create unit view %s", _action.name.c_str());
            abort();
            return;
        }

        _view = view.get();
        UIControls::addUnitUI(desc, view);

        _createdUnitId = au->id();
    } else {
        UIControls::removeUI(_createdUnitId);

        std::unique_ptr<AudioUnit> unit = ctx.project->removeUnit(_createdUnitId);
        unit->destroy(ctx.bufferManager);

        std::shared_ptr<AudioUnitView> uview = ctx.projectView->removeUnitView(_createdUnitId);

        UIControls::deleteUI(_createdUnitId); //possible dangling unit ui??
    }
    finished();
}

std::unique_ptr<ActionExecutable> createCreateNewUnitAction(const ActionBase *base) {
    return std::make_unique<CreateNewUnitAction>(base);
}

}
