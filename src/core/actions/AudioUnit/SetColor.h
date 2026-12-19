// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"

#include <memory>

namespace slr {

struct ActionBase;

struct SetColorAction : public ActionExecutable, public Undoable {
    SetColorAction(const ActionBase *base);
    ~SetColorAction();

    private:
    const Actions::SetColor _action;
    Color _oldColor;

    void setColor(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createSetColorAction(const ActionBase*);

}