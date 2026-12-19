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

struct RecordArmAction : public ActionExecutable {
    RecordArmAction(const ActionBase *base);
    ~RecordArmAction();

    private:
    const Actions::RecordArm _action;

    struct RecordArmFlat : public FlatTask {
        void execRT();

        Track * track;
        bool recordState;
        RecordSource recordSource;
        std::atomic<bool> completed;
    };

    RecordArmFlat _flat;
    RtTask _task;

    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createRecordArmAction(const ActionBase*);

}
