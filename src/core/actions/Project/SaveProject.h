// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct AudioUnit;

struct SaveProjectAction : public ActionExecutable {
    SaveProjectAction(const ActionBase *base);
    ~SaveProjectAction();

    private:
    const Actions::SaveProject _action;

    void save(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createSaveProjectAction(const ActionBase*);

}
