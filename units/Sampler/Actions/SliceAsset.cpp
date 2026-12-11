// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "units/Sampler/Actions/SliceAsset.h"

#include "units/Sampler/Sampler.h"
#include "units/Sampler/SamplerView.h"
#include "units/Sampler/SamplerCommon.h"

#include "core/actions/ActionBase.h"
#include "core/primitives/AudioFile.h"
#include "core/utility/ControlContext.h"
#include "core/FileWorker.h"
#include "core/filetasks/FileTasks.h"
#include "common/FileIO.h"

#include "core/Project.h"
#include "snapshots/ProjectView.h"
// #include "snapshots/AudioUnitView.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

SliceAssetAction::SliceAssetAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::SliceAsset*>(base)) )
{

}

SliceAssetAction::~SliceAssetAction() {

}

void SliceAssetAction::exec(ControlContext &ctx) {
    assert(getState() == ActionState::Executing);

    switch(_step) {
    	case(1): {
            AudioUnit *au = ctx.project->getUnitById(_action.targetId);
            Sampler * smp = dynamic_cast<Sampler*>(au);

            if(!smp) {
                LOG_FAIL("Failed to find sampler object from id %u", _action.targetId);
                abortAction();
                return;
            }

            _sampler = smp;

            SliceArray slices = analyzeFile(_action.settings, smp->asset(), _action.start, _action.end);

            
            _flat.sampler = _sampler;
            _flat.slices = slices;
            _flat.settings = _action.settings;
            _flat.completed.store(false);
            _task = makeRtTask(&_flat);
            
            setState(ActionState::Waiting);
            ctx.EmitRtTask(&_task);
        } break;
        case(2): {
            AudioUnitView *auv = ctx.projectView->getUnitById(_action.targetId);
            SamplerView *smpv = dynamic_cast<SamplerView*>(auv);

            if(!smpv) {
                LOG_FAIL("Failed to find view for sampler id %u", _action.targetId);
                abortAction();
                return;
            }

            smpv->incrementSliceVersion();

            _action.finished();
            setState(ActionState::Finished);
    	} break;
        default: assert(false && "Unreachable"); break;
    }
}

void SliceAssetAction::checkWaitingCondition(ControlContext &ctx) {
    assert(getState() == ActionState::Waiting);

    switch(_step) {
        case(1): {
            bool res = _flat.completed.load(std::memory_order_acquire);
            if(res) {
                _step = 2;
                setState(ActionState::Executing);
            }
        } break;
        case(2): {
        } break;
        default: assert(false && "Unreachable"); break;
    }
}


void SliceAssetAction::SliceAssetFlat::execRT() {
    sampler->setSlices(settings, slices);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createSliceAssetAction(const ActionBase *base) {
    return std::make_unique<SliceAssetAction>(base);
}

}