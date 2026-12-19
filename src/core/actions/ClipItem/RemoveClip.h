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

struct RemoveClipAction : public ActionExecutable, public Undoable {
    RemoveClipAction(const ActionBase *base);
    ~RemoveClipAction();

    private:
    const Actions::RemoveClip _action;

    RtTasks::SwapContainerFlat _flat;
    RtTask _task;

    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createRemoveClipAction(const ActionBase*);

}