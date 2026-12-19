// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/ModulationEngine/ModifyModulationTarget.h"
#include "core/actions/ActionBase.h"

#include "core/utility/ControlContext.h"

#include "core/ModulationEngine.h"
#include "core/Project.h"
#include "core/primitives/Parameter.h"
#include "core/primitives/ParameterArray.h"
#include "core/primitives/AudioUnit.h"


#include "snapshots/ProjectView.h"
#include "snapshots/ModulationView.h"

#include "common/uiControls.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

ModifyModulationTargetAction::ModifyModulationTargetAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifyModulationTarget*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifyModulationTargetAction::~ModifyModulationTargetAction() {

}

void ModifyModulationTargetAction::prepareRt(ControlContext &ctx) {
    if(direction() == ActionDirection::Backward) {
        LOG_FAIL("Not implemented yet");
        abort();
        return;
    }

    ModulationPattern *ptrn = ctx.project->modulationEngine()->findPatternById(_action.modulationID);
    if(ptrn == nullptr) { 
        abort(); 
        LOG_FAIL("Full"); 
        return; 
    }
                
    ModTargetArray arr = ptrn->_targets;
    _toRestore = arr;

    if(_action.addOrRemove) {
        //add target
        if(!arr.canAddTarget()) {
            abort();
            LOG_WARN("No more targets can be added to mod %u", _action.modulationID);
            return;
        }
        arr.addTarget(_action.type, _action.targetID, _action.parameterID);

        //prepare 
        switch(_action.type) {
            case(ModulationTargetType::modulation): ; break;
            case(ModulationTargetType::stepSequence): ; break;
            case(ModulationTargetType::unit): {
                AudioUnit * u = ctx.project->getUnitById(_action.targetID);
                if(!u) {
                    abort();
                    LOG_FAIL("No such unit");
                    return;
                }

                if(!u->hasParameterWithId(_action.parameterID)) {
                    abort();
                    LOG_FAIL("Unit %u don't have parameter %u", _action.targetID, _action.parameterID);
                    return;
                }

                _flat.base = u->getParameterByID(_action.parameterID);
                _flat.addOrRemove = true;
                _flat.ptr = ptrn->_data;
                _flat.ammount = 100;
            } break;
        }
    } else {
        //remove target
        if(!arr.haveTargets()) {
            abort();
            LOG_FAIL("Can't remove things that is not there lol");
            return;
        }
        arr.removeTarget(_action.type, _action.targetID, _action.parameterID);
        
        switch(_action.type) {
            case(ModulationTargetType::modulation): ; break;
            case(ModulationTargetType::stepSequence): ; break;
            case(ModulationTargetType::unit): {
                AudioUnit * u = ctx.project->getUnitById(_action.targetID);
                if(!u) {
                    abort();
                    LOG_FAIL("No such unit");
                    return;
                }
                if(!u->hasParameterWithId(_action.parameterID)) {
                    abort();
                    LOG_FAIL("Unit %u don't have parameter %u", _action.targetID, _action.parameterID);
                    return;
                    }

                _flat.base = u->getParameterByID(_action.parameterID);
                _flat.addOrRemove = false;
                _flat.ptr = ptrn->_data;
                _flat.ammount = 0;
            } break;
        }
    }

    // _flat.modPtrn = ptrn;
    // _flat.arr = arr;
    ptrn->_targets = arr;
                
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}

void ModifyModulationTargetAction::updateView(ControlContext &ctx) {
    std::shared_ptr<ModulationPatternView> modView = ctx.projectView->modulationEngine()->findPatternById(_action.modulationID);
    modView->update();
    // UIControls::createModulationUI(modView);
    UIControls::updateModulationTargetManager();

    finished();
}

void ModifyModulationTargetAction::ModifyModulation::execRT() {
    if(addOrRemove) base->appendModulation(ptr, ammount);
    else base->removeModulation(ptr);

    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createModifyModulationTargetAction(const ActionBase *base) {
    return std::make_unique<ModifyModulationTargetAction>(base);
}

}