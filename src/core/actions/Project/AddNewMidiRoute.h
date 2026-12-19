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

struct AddNewMidiRouteAction : public ActionExecutable, public Undoable {
    AddNewMidiRouteAction(const ActionBase *base);
    ~AddNewMidiRouteAction();

    private:
    const Actions::AddNewMidiRoute _action;

    RtTasks::SwapRenderPlan _flat;
    RtTask _task;
    
    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createAddNewMidiRouteAction(const ActionBase*);

}
