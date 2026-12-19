// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"
#include "core/primitives/ClipContainer.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct AudioUnit;
// struct ClipContainer;

struct LoadAsClipAction : public ActionExecutable {
    LoadAsClipAction(const ActionBase *base);
    ~LoadAsClipAction();

    private:
    const Actions::LoadAsClip _action;

    const File * _file = nullptr;
    const ClipItem * _clip = nullptr;

    struct FileOpened {
        FileOpened() { file = nullptr; result = false; completed.store(false); }

        const File * file;
        bool result;
        std::atomic<bool> completed;
    };

    FileOpened _opened;

    RtTasks::SwapContainerFlat _flat;
    RtTask _task;

    void prepareFile(ControlContext &ctx);
    void prepareClip(ControlContext &ctx);
    void prepareRt(ControlContext &ctx);
    void updateView(ControlContext &ctx);
};

std::unique_ptr<ActionExecutable> createLoadAsClipAction(const ActionBase*);

}
