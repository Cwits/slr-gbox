// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "units/Sampler/Actions/LoadAsset.h"

#include "units/Sampler/Sampler.h"

#include "core/actions/ActionBase.h"
#include "core/primitives/AudioFile.h"
#include "core/utility/ControlContext.h"
#include "core/FileWorker.h"
#include "core/filetasks/FileTasks.h"
#include "common/FileIO.h"

#include "core/Project.h"
#include "snapshots/ProjectView.h"
// #include "snapshots/AudioUnitView.h"
#include "units/Sampler/SamplerView.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

LoadAssetAction::LoadAssetAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::LoadAsset*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { openFile(ctx); };
    _tasks[1] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[2] = [this](auto &ctx) { updateView(ctx); };
}

LoadAssetAction::~LoadAssetAction() {

}

void LoadAssetAction::openFile(ControlContext &ctx) {
    if(!std::holds_alternative<std::string>(_action.data)) {
        LOG_WARN("Unsupported format yet");
        abort();
        return;
    }

    if(ctx.prohibitAllocation(0)) {
        LOG_WARN("Low on memory, prohibit creating new things");
        abort();
        return;
    }

    const std::string &path = std::get<std::string>(_action.data);
    if(!Common::FileIO::pathHasExtention(Common::FileIO::Extention::Audio, path)) {
        LOG_FAIL("Only audio files accepted %s", path.c_str());
        abort();
        return;
    }

    auto task = std::make_unique<Tasks::OpenFile>();
    task->path = std::get<std::string>(_action.data);
    task->finished = [opened = &_opened](const File *file, bool success) {
        opened->file = file;
        opened->result = success;
        opened->completed.store(true, std::memory_order_release);
    };
    ctx.project->fileWorker()->addTask(std::move(task));
        
    waitUntil(_opened.completed, 1);
}
void LoadAssetAction::prepareRt(ControlContext &ctx) {
    if(!_opened.result) {
        LOG_FAIL("Failed to open file");
        abort();
        return;
    }
    AudioUnit *unit = ctx.project->getUnitById(_action.targetId);
    Sampler * sampler = dynamic_cast<Sampler*>(unit);
    if(!sampler) {
        LOG_FAIL("Failed to find unit %u", _action.targetId);
        abort();
        return;
    }

    const AudioFile * afile = dynamic_cast<const AudioFile*>(_opened.file);
    if(!afile) {
        LOG_FAIL("Audio File required");
        abort();
        return;
    }

    _flat.sampler = sampler;
    _flat.file = afile;
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);
            
    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 2);
}
void LoadAssetAction::updateView(ControlContext &ctx) {
    AudioUnitView * view = ctx.projectView->getUnitById(_action.targetId);
    SamplerView * sview = dynamic_cast<SamplerView*>(view);
    if(!sview) {
        LOG_ERROR("Failed to find view");
        abort();
        return;
    }

    sview->update();
    sview->incrementSliceVersion(); //because all of them was cleared

    finished();
}

void LoadAssetAction::LoadAssetFlat::execRT() {
    sampler->clearAllVoices();
    sampler->clearSlices();
    sampler->asset(file);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createLoadAssetAction(const ActionBase *base) {
    return std::make_unique<LoadAssetAction>(base);
}

}