// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"
#include "core/primitives/StepEvent.h"

#include <vector>
#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct Sequence;
struct AudioUnit;

struct ModifySequenceTargetAction : public ActionExecutable {
    ModifySequenceTargetAction(const ActionBase *base);
    ~ModifySequenceTargetAction();

    private:
    const Actions::ModifySequenceTarget _action;

    struct ModifyEvent : public FlatTask {
        void execRT();

        Sequence * editable;
        const AudioUnit * target;
        bool addTarget; //false to remove;

        std::atomic<bool> completed;
    };

    ModifyEvent _flatModEvent;
    RtTask _task;
    // std::unique_ptr<Sequence> _beforeClone;
    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createModifySequenceTargetAction(const ActionBase*);

}