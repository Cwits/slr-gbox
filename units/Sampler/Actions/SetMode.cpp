// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "units/Sampler/Actions/SetMode.h"

#include "units/Sampler/Sampler.h"
#include "units/Sampler/SamplerView.h"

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

SetModeAction::SetModeAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::SetMode*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

SetModeAction::~SetModeAction() {

}

void SetModeAction::prepareRt(ControlContext &ctx) {
    AudioUnit *au = ctx.project->getUnitById(_action.targetId);
    Sampler * smp = dynamic_cast<Sampler*>(au);

    if(!smp) {
        LOG_FAIL("Failed to find sampler object from id %u", _action.targetId);
        abort();
        return;
    }

    _sampler = smp;

    if(_action.newMode == SamplerMode::Slicer) {
        //need to prepare slices
    }
        
    _flat.sampler = _sampler;
    _flat.mode = _action.newMode;
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);
            
    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}
void SetModeAction::updateView(ControlContext &ctx) {
    AudioUnitView *auv = ctx.projectView->getUnitById(_action.targetId);
    SamplerView *smpv = dynamic_cast<SamplerView*>(auv);

    if(!smpv) {
        LOG_FAIL("Failed to find view for sampler id %u", _action.targetId);
        abort();
        return;
    }

    smpv->mode(_action.newMode);

    finished();
}

void SetModeAction::SetModeFlat::execRT() {
    sampler->clearAllVoices();
    sampler->mode(mode);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createSetModeAction(const ActionBase *base) {
    return std::make_unique<SetModeAction>(base);
}

}