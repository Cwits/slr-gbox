// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/primitives/RtTask.h"
#include "units/Track/TrackActions.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;

struct DumpRecAudioAction : public ActionExecutable {
    DumpRecAudioAction(const ActionBase *base);
    ~DumpRecAudioAction();

    private:
    const Actions::DumpRecordedAudio _action;

    void dump(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createDumpRecAudioAction(const ActionBase*);

}

