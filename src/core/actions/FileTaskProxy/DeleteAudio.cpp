// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/FileTaskProxy/DeleteAudio.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/AudioFile.h"
#include "core/primitives/AudioPeaks.h"
#include "core/primitives/ClipItem.h"
#include "core/Project.h"
#include "core/FileWorker.h"
#include "core/filetasks/FileTasks.h"

#include "snapshots/ProjectView.h"
#include "snapshots/ClipContainerView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

DeleteAudioAction::DeleteAudioAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::DeleteAudio*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { fileTask(ctx); };
    _tasks[1] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[2] = [this](auto &ctx) { updatePeaks(ctx); };
    _tasks[3] = [this](auto &ctx) { updateViews(ctx); };
}

DeleteAudioAction::~DeleteAudioAction() {

}

void DeleteAudioAction::fileTask(ControlContext &ctx) {
    auto act = std::make_unique<Tasks::DeleteAudio>();
    act->start = _action.start;
    act->end = _action.end;
    act->channel = _action.channel;
    act->fileId = _action.fileId;
    act->finished = [&swap = _swapTarget, &newbuf = _newBuffer, &cmp = _completed](AudioFile *target, std::unique_ptr<AudioBuffer> buf, bool /*success*/){
        swap = target;
        newbuf = std::move(buf);
        cmp.store(true, std::memory_order_release);
    };
    _completed.store(false, std::memory_order_release);

    ctx.project->fileWorker()->addTask(std::move(act));
    waitUntil(_completed, 1);
}

void DeleteAudioAction::prepareRt(ControlContext &ctx) {
    if(!_swapTarget || ! _newBuffer) {
        LOG_FAIL("Failed to prepare swapable buffer for %u", _action.fileId);
        abort();
        return;
    }

    _flat.file = _swapTarget;
    _flat.clips = ctx.project->clipStorage().clipsRelatedToAudio(_swapTarget->data());
    _flat.buf = std::move(_newBuffer);
    _flat.completed.store(false);

    _task = makeRtTask(&_flat);
            
    LOG_INFO("Preparing to swap data buffers");

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 2);
}

void DeleteAudioAction::updatePeaks(ControlContext &ctx) {
    //update peaks
    auto act = std::make_unique<Tasks::UpdateAudioPeaks>();
    act->audioFileId = _action.fileId;
    act->start = _action.start;
    act->end = _action.end;
    _completed.store(false, std::memory_order_release);
    act->finished = [&fin = _completed](bool /*success*/) {
        fin.store(true, std::memory_order_release);
    };
    ctx.project->fileWorker()->addTask(std::move(act));
    waitUntil(_completed, 3);
}

void DeleteAudioAction::updateViews(ControlContext &ctx) {
    LOG_SUCCESS("Finished audio delete task");

    //need to update clip view?
    std::vector<ClipItemView*> relatedViews;
    for(int i=0; i<_flat.clips.size(); ++i) {
        ClipItemView * v = ctx.projectView->findClipViewById(_flat.clips.at(i)->id());
        if(v) {
            relatedViews.push_back(v);
        }
    }

    for(auto &c : relatedViews) {
        c->update();
    }

    if(_action.finished) _action.finished();
    finished();
}

std::unique_ptr<ActionExecutable> createDeleteAudioAction(const ActionBase *base) {
    return std::make_unique<DeleteAudioAction>(base);
}

}
