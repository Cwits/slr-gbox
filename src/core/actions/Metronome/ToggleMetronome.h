// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"

#include <memory>

namespace slr {

struct ActionBase;

struct ToggleMetronomeAction : public ActionExecutable {
    ToggleMetronomeAction(const ActionBase *base);
    ~ToggleMetronomeAction();

    private:
    const Actions::ToggleMetronome _action;

    RtTasks::SetParameterFlat _flat;
    RtTask _task;

    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createToggleMetronomeAction(const ActionBase*);

}