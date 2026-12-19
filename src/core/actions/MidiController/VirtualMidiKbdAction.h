// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"

namespace slr {

struct ActionBase;

struct VMKTriggerAction : public ActionExecutable {
    VMKTriggerAction(const ActionBase *base);
    ~VMKTriggerAction();

    private:
    const Actions::VMKTrigger _action;

    void addNote(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createVMKTriggerAction(const ActionBase*);

}