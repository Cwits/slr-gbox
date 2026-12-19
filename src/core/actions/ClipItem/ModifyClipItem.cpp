// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/ClipItem/ModifyClipItem.h"

#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/Project.h"
#include "core/primitives/ClipItem.h"

#include "snapshots/ProjectView.h"
#include "snapshots/ClipContainerView.h"

#include "common/uiControls.h"
#include "common/logger.h"

namespace slr {

ModifyClipItemAction::ModifyClipItemAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::ModifyClipItem*>(base)) )
{
    _tasks[0] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[1] = [this](auto &ctx) { updateView(ctx); };
}

ModifyClipItemAction::~ModifyClipItemAction() {

}

void ModifyClipItemAction::prepareRt(ControlContext &ctx) {
    ClipItem * item = ctx.project->findClipItemById(_action.clipId);
    if(!item) {
        LOG_FAIL("Failed to find clip item %u", _action.clipId);
        abort();
        return;
    }

    if(direction() == ActionDirection::Forward) {
        _oldValues.clipId = _action.clipId;
        _oldValues.fileStartOffset = item->fileOffset();
        _oldValues.length = item->length();
        _oldValues.muted = item->isMuted();
        _oldValues.startPosition = item->startPosition();
                
        _flat.startPosition = _action.startPosition;
        _flat.length = _action.length;
        _flat.fileStartOffset = _action.fileStartOffset; 
        _flat.muted = _action.muted;   
    } else {
        _flat.startPosition = _oldValues.startPosition;
        _flat.length = _oldValues.length;
        _flat.fileStartOffset = _oldValues.fileStartOffset;
        _flat.muted = _action.muted;
    }
            
    _flat.item = item;
    _flat.completed.store(false);

    _task = makeRtTask(&_flat);

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 1);
}

void ModifyClipItemAction::updateView(ControlContext &ctx) {
    ClipItemView *item = ctx.projectView->findClipViewById(_action.clipId);
    if(!item) {
        LOG_ERROR("Failed to find ClipItemView with id %u", _action.clipId);
        abort();
        return;
    }

    if(direction() == ActionDirection::Forward) {
        // item->update(_action.startPosition, _action.length, _action.fileStartOffset, _action.muted);
        item->update();
    } else {
        // item->update(_oldValues.startPosition, _oldValues.length, _oldValues.fileStartOffset, _oldValues.muted);
        item->update();
    }
            
    finished();
}

void ModifyClipItemAction::ModifyClip::execRT() {
    item->update(startPosition, length, fileStartOffset, muted);
    completed.store(true, std::memory_order_release);
}

std::unique_ptr<ActionExecutable> createModifyClipItemAction(const ActionBase *base) {
    return std::make_unique<ModifyClipItemAction>(base);
}

}
