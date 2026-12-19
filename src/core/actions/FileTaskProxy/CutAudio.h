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

struct CutAudioAction : public ActionExecutable {
    CutAudioAction(const ActionBase *base);
    ~CutAudioAction();

    private:
    const Actions::CutAudio _action;

    std::atomic<bool> _completed;
    AudioFile * _swapTarget = nullptr;
    std::unique_ptr<AudioBuffer> _newBuffer;
    
    RtTasks::SwapAudioFileData _flat;
    RtTask _task;

    void copyAudio(ControlContext &ctx);
    void deleteAudio(ControlContext &ctx);
    void prepareRt(ControlContext &ctx);
    void updatePeaks(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createCutAudioAction(const ActionBase*);

}
