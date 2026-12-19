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

struct ReverseAudioAction : public ActionExecutable {
    ReverseAudioAction(const ActionBase *base);
    ~ReverseAudioAction();

    private:
    const Actions::ReverseAudio _action;

    std::unique_ptr<AudioBuffer> _readyBuffer;
    AudioFile *_swapTarget = nullptr;
    std::atomic<bool> _finished;
    
    struct SwapAudioFileData : public FlatTask {
        void execRT();

        std::unique_ptr<AudioBuffer> buf;
        AudioFile * file;
        std::vector<ClipItem*> clips;

        std::atomic<bool> completed;
    };

    SwapAudioFileData _flat;
    RtTask _task;

    void fileTask(ControlContext &ctx);
    void prepareRt(ControlContext &ctx);
    void updatePeark(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createReverseAudioAction(const ActionBase*);

}
