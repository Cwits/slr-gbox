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

struct RedoAction : public ActionExecutable {
    RedoAction(const ActionBase *base);
    ~RedoAction();

    private:
    const Actions::Redo _action;

    void redo(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createRedoAction(const ActionBase*);

}