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

struct EnableSamplerRecordAction : public ActionExecutable {
    EnableSamplerRecordAction(const ActionBase *base);
    ~EnableSamplerRecordAction();

    void exec(ControlContext &ctx) override;
    void checkWaitingCondition(ControlContext &ctx) override;

    private:
    const Actions::EnableSamplerRecord _action;

    Sampler * _sampler = nullptr;

    struct ClearAsset : public FlatTask {
        void execRT();

        Sampler * sampler;
        std::atomic<bool> completed;
    };

    ClearAsset _clearFlat;
    RtTask _clearRt;

    struct SetRecordState : public FlatTask {
        void execRT();

        Sampler * sampler;
        bool newState;
        AudioFile * file;
        std::atomic<bool> completed;
    };

    SetRecordState _setFlat;
    RtTask _setRt;
    // struct SliceAssetFlat : public FlatTask {
    //     void execRT();

    //     Sampler * sampler;
    //     SliceArray slices;
    //     SlicerSettings settings;
    //     std::atomic<bool> completed;
    // };

    // SliceAssetFlat _flat;
    // RtTask _task;
};

std::unique_ptr<ActionExecutable> createEnableSamplerRecordAction(const ActionBase*);

}