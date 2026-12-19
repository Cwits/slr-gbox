// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct MidiFile;
struct MidiTrack;

struct EraseMidiNotesAction : public ActionExecutable {
    EraseMidiNotesAction(const ActionBase *base);
    ~EraseMidiNotesAction();

    private:
    const Actions::EraseMidiNotes _action;

    MidiFile *_editable = nullptr;
    std::unique_ptr<MidiTrack> _swapable;
    std::atomic<bool> _finished;

    struct SwapMidiData : public FlatTask {
        void execRT();

        MidiFile *file;
        std::unique_ptr<MidiTrack> swappable;
        int trackId;
        std::atomic<bool> completed;
    };

    SwapMidiData _flat;
    RtTask _task;

    void prepareFile(ControlContext &ctx);
    void prepareRt(ControlContext &ctx);
    void updatePeaks(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createEraseMidiNotesAction(const ActionBase*);

}
