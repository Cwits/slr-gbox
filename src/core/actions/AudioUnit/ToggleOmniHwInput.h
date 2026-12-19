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
struct AudioUnit;

struct ToggleOmniHwAction : public ActionExecutable, public Undoable {
    ToggleOmniHwAction(const ActionBase *base);
    ~ToggleOmniHwAction();

    private:
    const Actions::ToggleOmniHwInput _action;
    bool _oldState;

    struct ToggleOmniHw : public FlatTask {
        void execRT();

        AudioUnit *target;
        bool newState;
        std::atomic<bool> completed;
    };

    ToggleOmniHw _flat;
    RtTask _task;

    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createToggleOmniHwAction(const ActionBase*);

}

