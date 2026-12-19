// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/FileTaskProxy/EraseMidiNotes.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/MidiFile.h"
#include "core/filetasks/FileTasks.h"
#include "core/FileWorker.h"
#include "core/Project.h"

#include "snapshots/ProjectView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

EraseMidiNotesAction::EraseMidiNotesAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::EraseMidiNotes*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareFile(ctx); };
    _tasks[1] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[2] = [this](auto &ctx) { updatePeaks(ctx); };
    _tasks[3] = [this](auto &ctx) { updateView(ctx); };
}

EraseMidiNotesAction::~EraseMidiNotesAction() {

}

void EraseMidiNotesAction::prepareFile(ControlContext &ctx) {
    auto task = std::make_unique<Tasks::EraseMidiNotes>();
    task->notes = _action.notes;
    task->fileId = _action.fileId;
    task->midiTrackId = _action.midiTrackId;
    task->finished = [&fin = _finished, &edit = _editable, &swap = _swapable](MidiFile *f, std::unique_ptr<MidiTrack> buf, bool success) {
        if(success) {
            edit = f;
            swap = std::move(buf);
        }
        fin.store(true, std::memory_order_release);
    };
    _finished.store(false, std::memory_order_release);
            
    ctx.project->fileWorker()->addTask(std::move(task));
    waitUntil(_finished, 1);
}

void EraseMidiNotesAction::prepareRt(ControlContext &ctx) {
    if(!_swapable || !_editable) {
        LOG_FAIL("Failed to prepare buffer to swap");
        abort();
        return;
    }

    _flat.file = _editable;
    _flat.swappable = std::move(_swapable);
    _flat.trackId = _action.midiTrackId;
    _flat.completed.store(false);
    _task = makeRtTask(&_flat);
            
    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 2);
    
}

void EraseMidiNotesAction::updatePeaks(ControlContext &ctx) {
    //update peaks
    auto task = std::make_unique<Tasks::UpdateMidiPeaks>();
    task->midiFileId = _action.fileId;
    task->midiTrackId = _action.midiTrackId;
    task->finished = [&fin = _finished](bool success) {
        fin.store(true, std::memory_order_release);
    };
    _finished.store(false, std::memory_order_release);
    ctx.project->fileWorker()->addTask(std::move(task));
    waitUntil(_finished, 3);
}

void EraseMidiNotesAction::updateView(ControlContext &ctx) {
    if(_action.finished) _action.finished();
    finished();
}

void EraseMidiNotesAction::SwapMidiData::execRT() {
    file->swapTrack(trackId, swappable);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createEraseMidiNotesAction(const ActionBase *base) {
    return std::make_unique<EraseMidiNotesAction>(base);
}

}
