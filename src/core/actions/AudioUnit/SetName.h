// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"

#include <memory>

namespace slr {

struct ActionBase;

struct SetNameAction : public ActionExecutable, public Undoable {
    SetNameAction(const ActionBase *base);
    ~SetNameAction();

    private:
    const Actions::SetName _action;
    std::string _oldName;

    void setName(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createSetNameAction(const ActionBase*);

}
