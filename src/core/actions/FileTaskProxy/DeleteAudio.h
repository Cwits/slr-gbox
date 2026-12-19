// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"

#include "core/primitives/AudioBuffer.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct AudioFile;

struct DeleteAudioAction : public ActionExecutable {
    DeleteAudioAction(const ActionBase *base);
    ~DeleteAudioAction();

    private:
    const Actions::DeleteAudio _action;

    std::atomic<bool> _completed;
    AudioFile * _swapTarget = nullptr;
    std::unique_ptr<AudioBuffer> _newBuffer;
    
    RtTasks::SwapAudioFileData _flat;
    RtTask _task;

    void fileTask(ControlContext &ctx);
    void prepareRt(ControlContext &ctx);
    void updatePeaks(ControlContext &ctx);
    void updateViews(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createDeleteAudioAction(const ActionBase*);

}
