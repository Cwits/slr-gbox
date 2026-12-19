// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/actions/ClipItem/LoadAsClip.h"
#include "core/actions/ActionBase.h"
#include "core/utility/ControlContext.h"

#include "core/primitives/AudioUnit.h"
#include "core/primitives/ClipItem.h"
#include "core/primitives/AudioFile.h"
#include "core/primitives/MidiFile.h"
#include "core/Project.h"
#include "core/FileWorker.h"
#include "core/filetasks/FileTasks.h"

#include "snapshots/ProjectView.h"
#include "snapshots/AudioUnitView.h"
#include "snapshots/ClipContainerView.h"

#include "common/logger.h"

namespace slr {


LoadAsClipAction::LoadAsClipAction(const ActionBase *base) :
    _action( *(static_cast<const Actions::LoadAsClip*>(base))),
    _file(nullptr),
    _clip(nullptr)
{
    _tasks[0] = [this](auto &ctx) { prepareFile(ctx); };
    _tasks[1] = [this](auto &ctx) { prepareClip(ctx); };
    _tasks[2] = [this](auto &ctx) { prepareRt(ctx); };
    _tasks[3] = [this](auto &ctx) { updateView(ctx); };
}

LoadAsClipAction::~LoadAsClipAction() {

}

void LoadAsClipAction::prepareFile(ControlContext &ctx) {
    //prohibiting allocation must be done once and only here, counting total amount of data to be loaded
    if(std::holds_alternative<std::string>(_action.data)) {
        auto task = std::make_unique<Tasks::OpenFile>();
        task->path = std::get<std::string>(_action.data);
        if(_action.fileForcedId) task->forcedId = _action.fileForcedId.value();
        task->finished = [opened = &_opened](const File *file, bool success) {
            opened->file = file;
            opened->result = success;
            opened->completed.store(true, std::memory_order_release);
        };
        ctx.project->fileWorker()->addTask(std::move(task));
        // setState(ActionState::Waiting);
        waitUntil(
            _opened.completed, 
            1, 
            [this]() {
                _file = _opened.file;
            }    
        );
    } else if(std::holds_alternative<File*>(_action.data)) {
        _file = std::get<File*>(_action.data);

        // if(!isFileValid(_file)) {
        //     LOG_ERROR("Invalid file");
        //     abortAction();
        //     return;
        // }

        gotoStep(1);
    } else if(std::holds_alternative<ClipItem*>(_action.data)) {
        _clip = std::get<ClipItem*>(_action.data);

        // if(!isClipValid(_clip)) {
        //     LOG_ERROR("Invalid Clip");
        //     abortAction();
        //     return;
        // }

        gotoStep(2);
    }
}

void LoadAsClipAction::prepareClip(ControlContext &ctx) {
    //file loaded, make it to clip
    if(!_file) {
        LOG_FAIL("Failed to prepare a file");
        abort();
        return;
    }

    ClipContent cont;
    if(_file->isAudio()) {
        cont.type = ClipContentType::Audio;
        cont.audio = static_cast<const AudioFile*>(_file)->data();
    } else if(_file->isMidi()) {
        cont.type = ClipContentType::Midi;
        cont.midi = static_cast<const MidiFile*>(_file)->track(0);
    }
    cont.fileId = _file->id();
            
    ID clipId = ctx.project->_generator.nextClipId(_action.clipForcedId ? _action.clipForcedId.value() : 0);
    _clip = ctx.project->clipStorage().newClip(
        &ctx.project->timeline(),
        cont, 
        _action.startOffset, 
        clipId
    );
        
    gotoStep(2);
}

void LoadAsClipAction::prepareRt(ControlContext &ctx) {
    if(!_clip) {
        LOG_FAIL("Clip is empty");
        abort();
        return;
    }

    ContainerBuffer &unitStorage = ctx.project->getClipContainerBufferById(_action.targetId);

    ClipContainer *modContainer = unitStorage.writable().get();
    const ClipContainer *inUseContainer = unitStorage.readable().get();

    if(inUseContainer->size()+1 > inUseContainer->capacity()) {
        if(ctx.prohibitAllocation(inUseContainer->capacity()*2*sizeof(ClipItem*))) {
            LOG_WARN("Low on memory, prohibit creating new things");
            abort();
            return;
        }
        modContainer->clear();
        modContainer->reserve(inUseContainer->capacity()*2);
        *modContainer = *(inUseContainer);
    } else {
        modContainer->clear();
        *modContainer = *(inUseContainer);
    }

    if(ctx.prohibitAllocation(sizeof(ClipItem))) {
        LOG_WARN("Low on memory, prohibit creating new things");
        abort();
        return;
    }
        
    modContainer->push_back(_clip);

    AudioUnit *unit = ctx.project->getUnitById(_action.targetId);
    if(!unit) {
        LOG_ERROR("No unit with such id %u", _action.targetId);
        abort();
        return;
    }

    _flat.target = unit;
    _flat.container = modContainer;
    _flat.completed.store(false);

    _task = makeRtTask(&_flat);

    ctx.EmitRtTask(&_task);
    waitUntil(_flat.completed, 3);
}

void LoadAsClipAction::updateView(ControlContext &ctx) {
    ContainerBuffer &unitStorage = ctx.project->getClipContainerBufferById(_action.targetId);
    unitStorage.swap();

    AudioUnitView * uview = ctx.projectView->getUnitById(_action.targetId);
    if(!uview) {
        LOG_ERROR("Failed to find AudioUnitView with id %u", _action.targetId);
        abort();
        return;
    }

    if(ctx.prohibitAllocation(sizeof(ClipItemView))) {
        LOG_WARN("Low on memory");
        //need some cleanup
        abort(); 
        return;
    }

    ClipContentView cont;
    cont.fileId = _file->id();
    if(_file->isAudio()) {
        cont.type = ClipContentType::Audio;
        cont.audio = static_cast<const AudioFile*>(_file)->peaks();
    } else if(_file->isMidi()) {
        cont.type = ClipContentType::Midi;
        cont.midi = static_cast<const MidiFile*>(_file)->peaks(0);
    }

    ClipItemView *cview = ctx.projectView->createClipView(_clip, cont);
    if(!cview) {
        LOG_WARN("Failed to create ClipView");
        //need some cleanup
        abort();
        return;
    }

    uview->_clipContainer.addClipItem(cview);
    finished();
}

std::unique_ptr<ActionExecutable> createLoadAsClipAction(const ActionBase*base) {
    return std::make_unique<LoadAsClipAction>(base);
}

}
