// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/actions/ActionBase.h"
#include "core/primitives/AudioRoute.h"
#include "core/primitives/MidiRoute.h"
#include "core/primitives/MidiPeaks.h"
#include "common/Color.h"
#include "common/ModEngineCommon.h"
#include "common/defines.h"

#include <variant>
#include <string>
#include <memory>
#include <functional>
#include <optional>
#include <nlohmann/json.hpp>

namespace slr {

struct File;
struct ClipItem;
struct MidiDevice;
struct MidiSubdevice;

namespace Actions {

/* Audio Unit Actions */
struct SetParameter : public ActionBase {
    SetParameter() {}
    SetParameter(const SetParameter &rhs) : 
        ActionBase(rhs), 
        targetId(rhs.targetId),
        parameterId(rhs.parameterId),
        value(rhs.value) {}

    std::type_index actionType() const override { return typeid(SetParameter); }
    
    ID targetId;
    ID parameterId;
    float value;
};

struct LoadAsClip : public ActionBase {
    LoadAsClip() {}
    LoadAsClip(const LoadAsClip &rhs) :
        ActionBase(rhs),
        data(rhs.data), targetId(rhs.targetId), startOffset(rhs.startOffset),
        fileOffset(rhs.fileOffset), makeUnique(rhs.makeUnique), length(rhs.length),
        isMuted(rhs.isMuted), clipForcedId(rhs.clipForcedId), fileForcedId(rhs.fileForcedId) {}

    std::type_index actionType() const override { return typeid(LoadAsClip); }

    std::variant<std::string, File*, ClipItem*> data;
    ID targetId;
    frame_t startOffset;

    std::optional<frame_t> fileOffset;
    std::optional<bool> makeUnique;
    std::optional<frame_t> length;
    std::optional<bool> isMuted;
    std::optional<ID> clipForcedId;
    std::optional<ID> fileForcedId;
};

struct RemoveClip : public ActionBase {
    RemoveClip() {}
    RemoveClip(const RemoveClip &rhs) :
        ActionBase(rhs),
        clipId(rhs.clipId),
        targetId(rhs.targetId) {}

    std::type_index actionType() const override { return typeid(RemoveClip); }

    ID clipId;
    ID targetId;
};

struct ToggleMidiThru : public ActionBase {
    ToggleMidiThru() {}
    ToggleMidiThru(const ToggleMidiThru &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        newState(rhs.newState),
        finished(rhs.finished) {}

    std::type_index actionType() const override { return typeid(ToggleMidiThru); }

    ID targetId;
    bool newState;
    std::function<void()> finished;
};

struct ToggleOmniHwInput : public ActionBase {
    ToggleOmniHwInput() {}
    ToggleOmniHwInput(const ToggleOmniHwInput &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        newState(rhs.newState),
        finished(std::move(rhs.finished)) {}

    std::type_index actionType() const override { return typeid(ToggleOmniHwInput); }

    ID targetId;
    bool newState;
    std::function<void()> finished;
};

struct SetName : public ActionBase {
    SetName() {}
    SetName(const SetName &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        newName(rhs.newName) {}

    std::type_index actionType() const override { return typeid(SetName); }

    ID targetId;
    std::string newName;
};

struct SetColor : public ActionBase {
    SetColor() {}
    SetColor(const SetColor &rhs) :
        ActionBase(rhs),
        targetId(rhs.targetId),
        color(rhs.color) {}
    
    std::type_index actionType() const override { return typeid(SetColor); }

    ID targetId;
    Color color;
};


/* Project Actions */
struct CreateNewUnit : public ActionBase {
    CreateNewUnit() {}
    CreateNewUnit(const CreateNewUnit &rhs) :
        ActionBase(rhs), name(rhs.name), forcedId(rhs.forcedId) {}

    std::type_index actionType() const override { return typeid(CreateNewUnit); }

    std::string name;
    
    std::optional<slr::ID> forcedId;
};


struct DeleteUnit : public ActionBase {
	DeleteUnit() {}
	DeleteUnit(const DeleteUnit &rhs) :
		ActionBase(rhs), targetId(rhs.targetId) {}
	
	std::type_index actionType() const override { return typeid(DeleteUnit); }
	
	ID targetId;
};

struct AddNewAudioRoute : public ActionBase {
	AddNewAudioRoute() {}
	AddNewAudioRoute(const AddNewAudioRoute &rhs) : 
		ActionBase(rhs), 
        route(rhs.route), 
        swapPlan(rhs.swapPlan),
        finished(std::move(rhs.finished)) {}
		
	std::type_index actionType() const override { return typeid(AddNewAudioRoute); }
	
    AudioRoute route;
    bool swapPlan = true;
    std::function<void()> finished;
};

struct AddNewMidiRoute : public ActionBase {
	AddNewMidiRoute() {}
	AddNewMidiRoute(const AddNewMidiRoute &rhs) : 
		ActionBase(rhs), 
        route(rhs.route), 
        swapPlan(rhs.swapPlan),
        finished(std::move(rhs.finished)) {}
		
	std::type_index actionType() const override { return typeid(AddNewMidiRoute); }
	
    MidiRoute route;
    bool swapPlan = true;
    std::function<void()> finished;
};

struct ModifyClipItem : public ActionBase {
	ModifyClipItem() {}
	ModifyClipItem(const ModifyClipItem &rhs) : 
		ActionBase(rhs), 
        clipId(rhs.clipId),
        startPosition(rhs.startPosition),
        length(rhs.length),
        fileStartOffset(rhs.fileStartOffset),
        muted(rhs.muted) {}
		
	std::type_index actionType() const override { return typeid(ModifyClipItem); }
	
    ID clipId;
    frame_t startPosition;
    frame_t length;
    frame_t fileStartOffset;
    bool muted;
};

struct SaveProject : public ActionBase { 
    SaveProject() {}
    SaveProject(const SaveProject &rhs) : 
        ActionBase(rhs) {}

    std::type_index actionType() const override { return typeid(SaveProject); }

};

struct LoadProject : public ActionBase {
    LoadProject() {}
    LoadProject(const LoadProject &rhs) :
        ActionBase(rhs),
        path(rhs.path) {}

    std::type_index actionType() const override { return typeid(LoadProject); }

    std::string path;
};

struct UpdateRenderPlan : public ActionBase {
    UpdateRenderPlan() {}
    UpdateRenderPlan(const UpdateRenderPlan &rhs) :
        ActionBase(rhs) {}

    std::type_index actionType() const override { return typeid(UpdateRenderPlan); }
};

struct Undo : public ActionBase {
    Undo() {}
    Undo(const Undo &rhs) : 
        ActionBase(rhs) {}
    
    std::type_index actionType() const override { return typeid(Undo); }
};

struct Redo : public ActionBase {
    Redo() {}
    Redo(const Redo &rhs) : 
        ActionBase(rhs) {}
    
    std::type_index actionType() const override { return typeid(Redo); }
};

/* Timeline */
struct ChangeSignatureBpm : public ActionBase {
    ChangeSignatureBpm() {}
    ChangeSignatureBpm(const ChangeSignatureBpm &rhs) :
        ActionBase(rhs), bpm(rhs.bpm), sig(rhs.sig) {}

    std::type_index actionType() const override { return typeid(ChangeSignatureBpm); }

    float bpm;
    slr::BarSize sig;
};

struct ChangeTimelineState : public ActionBase {
    ChangeTimelineState() {}
    ChangeTimelineState(const ChangeTimelineState &rhs) :
        ActionBase(rhs), state(rhs.state) {}

    std::type_index actionType() const override { return typeid(ChangeTimelineState); }

    TimelineState state;
};

struct LoopPosition : public ActionBase {
    LoopPosition() {}
    LoopPosition(const LoopPosition &rhs) :
        ActionBase(rhs), start(rhs.start), end(rhs.end) {}
    
    std::type_index actionType() const override { return typeid(LoopPosition); }

    frame_t start;
    frame_t end;
};

struct ToggleLoop : public ActionBase {
    ToggleLoop() {}
    ToggleLoop(const ToggleLoop &rhs) :
        ActionBase(rhs), newState(rhs.newState) {}
    
    std::type_index actionType() const override { return typeid(ToggleLoop); }

    bool newState;
};

struct UpdatePlayhead : public ActionBase {
    UpdatePlayhead() {}
    UpdatePlayhead(const UpdatePlayhead &rhs) :
        ActionBase(rhs) {}
    
    std::type_index actionType() const override { return typeid(UpdatePlayhead); }
};


/* Midi Controller */
struct ToggleMidiDevice : public ActionBase {
    ToggleMidiDevice() {}
    ToggleMidiDevice(const ToggleMidiDevice &rhs) :
        ActionBase(rhs),
        device(rhs.device),
        subdev(rhs.subdev),
        port(rhs.port),
        newState(rhs.newState),
        completed(rhs.completed) {}
    
    std::type_index actionType() const override { return typeid(ToggleMidiDevice); }


    MidiDevice * device;
    MidiSubdevice *subdev;
    DevicePort port;
    bool newState;
    std::function<void(int)> completed;
};

//Virtual Midi Keyboard Trigger
struct VMKTrigger : public ActionBase {
    VMKTrigger() {}
    VMKTrigger(const VMKTrigger &rhs) :
        ActionBase(rhs),
        note(rhs.note),
        velocity(rhs.velocity),
        channel(rhs.channel),
        isPressed(rhs.isPressed) {}

    std::type_index actionType() const override { return typeid(VMKTrigger); }

    int note;
    int velocity;
    int channel;
    bool isPressed;
};

/* Metronome */
struct ToggleMetronome : public ActionBase { 
    ToggleMetronome() {}
    ToggleMetronome(const ToggleMetronome &rhs) :
        ActionBase(rhs)/*,
        completed(rhs.completed)*/ {}

    std::type_index actionType() const override { return typeid(ToggleMetronome); }

    // std::function<void()> completed;
};

/* Step Sequencer */
struct CreateNewSequence : public ActionBase {
    CreateNewSequence() {}
    CreateNewSequence(const CreateNewSequence &rhs) :
        ActionBase(rhs) {}
    
    std::type_index actionType() const override { return typeid(CreateNewSequence); }
};

struct ModifySequence : public ActionBase {
    ModifySequence() {}
    ModifySequence(const ModifySequence &rhs) :
        ActionBase(rhs),
        sequenceId(rhs.sequenceId),
        stepCount(rhs.stepCount),
        duration(rhs.duration) {}
    
    std::type_index actionType() const override { return typeid(ModifySequence); }

    ID sequenceId;
    std::optional<unsigned int> stepCount;
    std::optional<StepDuration> duration;
};

struct ModifySequenceTarget : public ActionBase {
    ModifySequenceTarget() {}
    ModifySequenceTarget(const ModifySequenceTarget &rhs) :
        ActionBase(rhs),
        sequenceId(rhs.sequenceId),
        addTarget(rhs.addTarget),
        targetId(rhs.targetId) {}

    std::type_index actionType() const override { return typeid(ModifySequenceTarget); }

    ID sequenceId;
    bool addTarget; //if false - than delete
    ID targetId;
};

struct ModifySequenceLayer : public ActionBase {
    ModifySequenceLayer() {}
    ModifySequenceLayer(const ModifySequenceLayer &rhs) :
        ActionBase(rhs),
        sequenceId(rhs.sequenceId), 
        layer(rhs.layer),
        note(rhs.note),
        velocity(rhs.velocity),
        mute(rhs.mute),
        active(rhs.active),
        targetId(rhs.targetId) {}
    
    std::type_index actionType() const override { return typeid(ModifySequenceLayer); }

    ID sequenceId;
    unsigned int layer; //[0, LAYERS_COUNT)
    
    std::optional<unsigned int> note;
    std::optional<unsigned int> velocity;
    std::optional<bool> mute;
    std::optional<bool> active;
    std::optional<ID> targetId;
};

struct ModifySequenceEvent : public ActionBase {
    ModifySequenceEvent() {}
    ModifySequenceEvent(const ModifySequenceEvent &rhs) :
        ActionBase(rhs),
        sequenceId(rhs.sequenceId),
        layer(rhs.layer),
        eventNum(rhs.eventNum),
        enabled(rhs.enabled),
        note(rhs.note),
        velocity(rhs.velocity) {}

    std::type_index actionType() const override { return typeid(ModifySequenceEvent); }

    ID sequenceId;
    unsigned int layer;
    unsigned int eventNum;

    std::optional<bool> enabled;
    std::optional<unsigned int> note;
    std::optional<unsigned int> velocity;
};

struct CreateNewModulation : public ActionBase {
    CreateNewModulation() {}
    CreateNewModulation(const CreateNewModulation &rhs) :
        ActionBase(rhs) {}
    
    std::type_index actionType() const override { return typeid(CreateNewModulation); }

};

struct ModifyModulation : public ActionBase { 
    ModifyModulation() {}
    ModifyModulation(const ModifyModulation &rhs) :
        ActionBase(rhs), modulationId(rhs.modulationId),
        shape(rhs.shape), amplitude(rhs.amplitude),
        phase(rhs.phase), rate(rhs.rate), rateMode(rhs.rateMode),
        min(rhs.min), max(rhs.max) {}

    std::type_index actionType() const override { return typeid(ModifyModulation); }
    
    ID modulationId;

    std::optional<ModulationShape> shape;
    std::optional<float> amplitude;
    std::optional<float> phase;
    std::optional<float> rate;
    std::optional<bool> rateMode;
    std::optional<float> min;
    std::optional<float> max;
};

struct ModifyModulationTarget : public ActionBase { 
    ModifyModulationTarget() {}
    ModifyModulationTarget(const ModifyModulationTarget &rhs) :
        ActionBase(rhs), modulationID(rhs.modulationID) ,
        addOrRemove(rhs.addOrRemove), type(rhs.type), 
        targetID(rhs.targetID), parameterID(rhs.parameterID) {}

    std::type_index actionType() const override { return typeid(ModifyModulationTarget); }

    ID modulationID;
    
    bool addOrRemove; //true - add, false - remove
    ModulationTargetType type;
    ID targetID;
    ID parameterID;

};


struct CopyAudio : public ActionBase {
    CopyAudio() {}
    CopyAudio(const CopyAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(CopyAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void(const File * file, bool success)> finished;
};

struct PasteAudio : public ActionBase {
    PasteAudio() {}
    PasteAudio(const PasteAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(PasteAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void()> finished;
};

struct DeleteAudio : public ActionBase {
    DeleteAudio() {}
    DeleteAudio(const DeleteAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(DeleteAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void()> finished;
};

struct CutAudio : public ActionBase {
    CutAudio() {}
    CutAudio(const CutAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(CutAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void()> finished;
};

struct SilenceAudio : public ActionBase {
    SilenceAudio() {}
    SilenceAudio(const SilenceAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(SilenceAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void()> finished;
};

struct ReverseAudio : public ActionBase {
    ReverseAudio() {}
    ReverseAudio(const ReverseAudio &rhs) :
        ActionBase(rhs),
        start(rhs.start),
        end(rhs.end),
        channel(rhs.channel),
        fileId(rhs.fileId),
        finished(rhs.finished) {}
    
    std::type_index actionType() const override { return typeid(ReverseAudio); }

    frame_t start;
    frame_t end;
    std::optional<int> channel;
    ID fileId;
    std::function<void()> finished;
};

struct AddNewMidiNote : public ActionBase {
    AddNewMidiNote() {}
    AddNewMidiNote(const AddNewMidiNote &rhs) :
        ActionBase(rhs),
        note(rhs.note),
        fileId(rhs.fileId),
        midiTrackId(rhs.midiTrackId),
        finished(rhs.finished) {}

    std::type_index actionType() const override { return typeid(AddNewMidiNote); }

    Note note;
    ID fileId;
    int midiTrackId;
    std::function<void()> finished;
};

struct EraseMidiNotes : public ActionBase {
    EraseMidiNotes() {}
    EraseMidiNotes(const EraseMidiNotes &rhs) :
        ActionBase(rhs),
        notes(rhs.notes),
        fileId(rhs.fileId),
        midiTrackId(rhs.midiTrackId),
        finished(rhs.finished) {}

    std::type_index actionType() const override { return typeid(EraseMidiNotes); }

    std::vector<Note> notes;
    ID fileId;
    int midiTrackId;
    std::function<void()> finished;
};

} //namespace Actions

void EmitAction(std::unique_ptr<ActionBase> action);

} //namespace slr
