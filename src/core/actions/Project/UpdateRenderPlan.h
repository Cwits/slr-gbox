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

struct UpdateRenderPlanAction : public ActionExecutable {
    UpdateRenderPlanAction(const ActionBase *base);
    ~UpdateRenderPlanAction();

    private:
    const Actions::UpdateRenderPlan _action;

    RtTasks::SwapRenderPlan _flat;
    RtTask _task;

    void prepareRt(ControlContext &ctx);
    void waitComplete(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createUpdateRenderPlanAction(const ActionBase*);

}