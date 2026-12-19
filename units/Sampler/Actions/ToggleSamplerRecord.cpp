// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "units/Sampler/Actions/ToggleSamplerRecord.h"

#include "units/Sampler/Sampler.h"
#include "units/Sampler/SamplerView.h"
#include "units/Sampler/SamplerCommon.h"

#include "core/actions/ActionBase.h"
#include "core/primitives/AudioFile.h"
#include "core/utility/ControlContext.h"
#include "core/filetasks/FileTasks.h"
#include "core/FileWorker.h"
#include "core/BufferManager.h" 
#include "core/SettingsManager.h"
#include "common/FileIO.h"

#include "core/Project.h"
#include "snapshots/ProjectView.h"
// #include "snapshots/AudioUnitView.h"

#include "common/logger.h"

#include <cassert>

/*
    if(_action.newState) {
        //just enabling record

        check if there is file loaded

        create new file that we will record to

        prepare everything

        enable
    } else {
        //disabling record
        stop recording

        finalize file


    }
*/

namespace slr {

EnableSamplerRecordAction::EnableSamplerRecordAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::EnableSamplerRecord*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

EnableSamplerRecordAction::~EnableSamplerRecordAction() {

}
/*
void EnableSamplerRecordAction::exec(ControlContext &ctx) {
    assert(getState() == ActionState::Executing);

    switch(_step) {
    	case(1): {
            //check if there is something routed...
            int routesCount = 0;
            std::vector<AudioRoute> routes = ctx.project->routes();
            for(auto &r : routes) {
                if(r._targetType == AudioRoute::Type::INT && r._targetId == _action.targetId) {
                    routesCount++;
                }
            }

            if(routesCount == 0 || routesCount > 1) {
                LOG_FAIL("Need only one route");
                abortAction();
                return;
            }

            AudioUnit *au = ctx.project->getUnitById(_action.targetId);
            Sampler * smp = dynamic_cast<Sampler*>(au);

            if(!smp) {
                LOG_FAIL("Failed to find sampler object from id %u", _action.targetId);
                abortAction();
                return;
            }

            if(smp->canPrepareRecord()) {
                 if(smp->asset()) {
                    //clear asset
                    _clearFlat.sampler = smp;
                    _clearFlat.completed.store(false);
                    _clearRt = makeRtTask(&_clearFlat);
                    
                    setState(ActionState::Waiting);
                    ctx.EmitRtTask(&_clearRt);
                } else {
                    _step = 2;
                }
            } else {
                //meaning that we recording
                //turn off

            }

            
            // _flat.sampler = _sampler;
            // _flat.slices = slices;
            // _flat.settings = _action.settings;
            // _flat.completed.store(false);
            // _task = makeRtTask(&_flat);
            
            // setState(ActionState::Waiting);
            // ctx.EmitRtTask(&_task);
        } break;
        case(2): {
            AudioUnit *au = ctx.project->getUnitById(_action.targetId);
            Sampler * smp = dynamic_cast<Sampler*>(au);

            if(!smp) {
                LOG_FAIL("Failed to find sampler object from id %u", _action.targetId);
                abortAction();
                return;
            }

            //prepare file?
            std::unique_ptr<AudioFile> recFile = std::make_unique<AudioFile>();
                    
            std::string path = SettingsManager::getTmpRecordPath();
            //should check that folder exists?
            path.append(Common::FileIO::getDateTime());
            path.append(Common::FileIO::generateRandomName(4));
            path.append(".wav");

            recFile->prepareAsTemporary(path, DEFAULT_BUFFER_CHANNELS, SettingsManager::getSampleRate());

            AudioFile * recordFile = recFile.get();
            ctx.project->fileWorker()->appendFile(std::move(recFile), true);

            _setFlat.sampler = smp;
            _setFlat.newState = true;
            _setFlat.file = recordFile;
        } break;
        case(3): {
            //file prepared, pass it to sampler and 

        } break;
        case(4): {
            AudioUnitView *auv = ctx.projectView->getUnitById(_action.targetId);
            SamplerView *smpv = dynamic_cast<SamplerView*>(auv);

            if(!smpv) {
                LOG_FAIL("Failed to find view for sampler id %u", _action.targetId);
                abortAction();
                return;
            }

            smpv->incrementSliceVersion();

            setState(ActionState::Finished);
    	} break;
        default: assert(false && "Unreachable"); break;
    }
}

void EnableSamplerRecordAction::checkWaitingCondition(ControlContext &ctx) {
    assert(getState() == ActionState::Waiting);

    switch(_step) {
        case(1): {
            bool res = _clearFlat.completed.load(std::memory_order_acquire);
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
*/
void EnableSamplerRecordAction::prepareRt(ControlContext &ctx) {
    LOG_WARN("Not implemented yet");
    abort();
}
void EnableSamplerRecordAction::updateView(ControlContext &ctx) {

}

void EnableSamplerRecordAction::ClearAsset::execRT() {
    sampler->clearAllVoices();
    sampler->clearSlices();
    sampler->clearAsset();
    completed.store(true, std::memory_order_release);
}

void EnableSamplerRecordAction::SetRecordState::execRT() {
    sampler->_recording = newState;
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createEnableSamplerRecordAction(const ActionBase *base) {
    return std::make_unique<EnableSamplerRecordAction>(base);
}

}