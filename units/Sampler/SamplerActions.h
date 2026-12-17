// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/actions/ActionBase.h"
#include "units/Sampler/SamplerCommon.h"
#include "common/defines.h"

#include <variant>
#include <string>
#include <functional>

namespace slr {

struct ClipItem;
struct ClipItemView;
struct File;

namespace Actions {

struct LoadAsset : public ActionBase {
    LoadAsset() {}
    LoadAsset(const LoadAsset &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        data(rhs.data) {}

    std::type_index actionType() const override { return typeid(LoadAsset); }

    ID targetId;
    std::variant<std::string, File*, ClipItem*> data;
};

struct SetMode : public ActionBase {
    SetMode() {}
    SetMode(const SetMode &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        newMode(rhs.newMode) {}

    std::type_index actionType() const override { return typeid(SetMode); }

    ID targetId;
    SamplerMode newMode;
};

struct SliceAsset : public ActionBase {
    SliceAsset() {}
    SliceAsset(const SliceAsset &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        settings(rhs.settings),
        start(rhs.start),
        end(rhs.end),
        finished(std::move(rhs.finished)) {}

    std::type_index actionType() const override { return typeid(SliceAsset); }

    ID targetId;
    SlicerSettings settings;
    frame_t start;
    frame_t end;
    std::function<void()> finished;
};

struct EnableSamplerRecord : public ActionBase {
    EnableSamplerRecord() {}
    EnableSamplerRecord(const EnableSamplerRecord &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId) {}

    std::type_index actionType() const override { return typeid(EnableSamplerRecord); }

    ID targetId;
};

}

}
