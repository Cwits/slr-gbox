// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"

#include <memory>

namespace slr {

struct ActionBase;

struct CopyAudioAction : public ActionExecutable {
    CopyAudioAction(const ActionBase *base);
    ~CopyAudioAction();

    private:
    const Actions::CopyAudio _action;

    void copyAudio(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createCopyAudioAction(const ActionBase*);

}
