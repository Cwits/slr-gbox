// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/Project/SaveProject.h"
#include "core/actions/ActionBase.h"

#include "core/Serializer.h"

#include "common/logger.h"

#include <cassert>

namespace slr {

SaveProjectAction::SaveProjectAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::SaveProject*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { save(ctx); };
}

SaveProjectAction::~SaveProjectAction() {

}

void SaveProjectAction::save(ControlContext &ctx) {
    if(!Serializer::serialize(ctx)) {
        LOG_ERROR("Failed to save project");
    }

    finished();
}

std::unique_ptr<ActionExecutable> createSaveProjectAction(const ActionBase *base) {
    return std::make_unique<SaveProjectAction>(base);
}

}
