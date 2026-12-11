// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionExecutable.h"
#include "core/actions/Actions.h"
#include "core/primitives/RtTask.h"
#include "units/Sampler/SamplerActions.h"
#include "units/Sampler/SamplerCommon.h"

#include <memory>
#include <atomic>

namespace slr {

struct ActionBase;
struct AudioFile;
struct Sampler;

struct SliceAssetAction : public ActionExecutable {
    SliceAssetAction(const ActionBase *base);
    ~SliceAssetAction();

    void exec(ControlContext &ctx) override;
    void checkWaitingCondition(ControlContext &ctx) override;

    private:
    const Actions::SliceAsset _action;

    Sampler * _sampler = nullptr;

    struct SliceAssetFlat : public FlatTask {
        void execRT();

        Sampler * sampler;
        SliceArray slices;
        SlicerSettings settings;
        std::atomic<bool> completed;
    };

    SliceAssetFlat _flat;
    RtTask _task;
};

std::unique_ptr<ActionExecutable> createSliceAssetAction(const ActionBase*);

}