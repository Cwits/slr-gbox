// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/FileTaskProxy/ReverseAudio.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/AudioFile.h"
#include "core/primitives/AudioPeaks.h"
#include "core/Project.h"
#include "core/FileWorker.h"
#include "core/filetasks/FileTasks.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

ReverseAudioAction::ReverseAudioAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ReverseAudio*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { fileTask(ctx); };
    _tasks[1] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[2] = [this](auto &ctx) { updatePeark(ctx); };
    _tasks[3] = [this](auto &ctx) { updateView(ctx); };
}

ReverseAudioAction::~ReverseAudioAction() {

}

void ReverseAudioAction::fileTask(ControlContext &ctx) {
    auto fact = std::make_unique<Tasks::ReverseAudio>();
    fact->start = _action.start;
    fact->end = _action.end;
    fact->channel = _action.channel;
    fact->fileId = _action.fileId;
    _finished.store(false, std::memory_order_release);

    fact->finished = [&swap = _swapTarget, &fin = _finished, &tgt = _readyBuffer](AudioFile *target, std::unique_ptr<AudioBuffer> buf, bool success) {
        swap = target;
        tgt = std::move(buf);
        fin.store(true, std::memory_order_release);
    };

    ctx.project->fileWorker()->addTask(std::move(fact));
    waitUntil(_finished, 1);
}

void ReverseAudioAction::prepareRt(ControlContext &ctx) {
    if(!_readyBuffer || !_swapTarget) {
        LOG_FAIL("Paste action failed");
        abort();
        return;
    }

    _flat.file = _swapTarget;
    _flat.clips = ctx.project->clipStorage().clipsRelatedToAudio(_swapTarget->data());
    _flat.buf = std::move(_readyBuffer);
    _flat.completed.store(false);

    _task = makeRtTask(&_flat);
            
    LOG_INFO("Preparing to swap data buffers");

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 2);
}

void ReverseAudioAction::updatePeark(ControlContext &ctx) {
    //update peaks
    auto act = std::make_unique<Tasks::UpdateAudioPeaks>();
    act->audioFileId = _action.fileId;
    act->start = _action.start;
    act->end = _action.end;
    _finished.store(false, std::memory_order_release);
    act->finished = [&fin = _finished](bool success) {
        fin.store(true, std::memory_order_release);
    };
    ctx.project->fileWorker()->addTask(std::move(act));

    waitUntil(_finished, 3);
}

void ReverseAudioAction::updateView(ControlContext &ctx) {
    //update version counters?
    LOG_SUCCESS("Finished audio reverse task");
    if(_action.finished) _action.finished();

    finished();
}

void ReverseAudioAction::SwapAudioFileData::execRT() {
    for(auto &clip : clips) {
        clip->_content.audio = buf.get();
    }
    file->swapData(buf);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createReverseAudioAction(const ActionBase *base) {
    return std::make_unique<ReverseAudioAction>(base);
}

}
