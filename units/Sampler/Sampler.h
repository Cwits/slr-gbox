// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/primitives/AudioUnit.h"
// #include "core/FlatEvents.h"
// #include "common/Status.h"
#include "common/defines.h"
#include "units/Sampler/SamplerCommon.h"

namespace slr {

class BufferManager; 
class AudioFile;

struct Voice {
    bool active;
    uint8_t velocity;
    uint8_t pitch;
    frame_t playbackPosition;
    frame_t playbackEnd;
    frame_t delayBeforePlayback;
    frame_t drawablePlayback;

    void clear() {
        active = false;
        velocity = 0;
        pitch = 0;
        playbackPosition = 0;
        playbackEnd = 0;
        delayBeforePlayback = 0;
        drawablePlayback = 0;
        pitchFactor = 0.0f;
    }

    float pitchFactor;
};

enum class RecordState {
    Idle,
    Preparing,
    Recording,
    Finalizing
};

struct Sampler : public AudioUnit {
    Sampler(const ClipContainer * initContainer, const ID forcedId);
    ~Sampler();
    
    bool create(BufferManager *man);
    bool destroy(BufferManager *man);

    frame_t process(const AudioContext &ctx,  const Dependencies &inputs) const override;

    void prepareToPlay() override;
    void prepareToRecord() override;
    void stopPlaying() override;
    void stopRecording() override;

    // const AudioBuffer * outputs() const { return _postFX; }
    int rootPitch() const { return _rootPitch; }

    const std::array<Voice, MAX_VOICES> & voices() const { return _voices; }
    
    const AudioFile * asset() const { return _file; }
    void asset(const AudioFile * file);
    void clearAsset() { _file = nullptr; }

    SamplerMode mode() const { return _mode; }
    void mode(SamplerMode m) { _mode = m; }

    void clearSlices();
    const SliceArray& slices() const { return _slices; }
    SlicerSettings slicerSettings() const { return _lastSettings; }

    void setSlices(SlicerSettings &settings, SliceArray &slices) {
        _lastSettings = std::move(settings);
        _slices = std::move(slices);
    }

    void clearAllVoices() const;

    bool canPrepareRecord() { 
        if(_recordState == RecordState::Idle) {
            _recordState = RecordState::Preparing;
            return true;
        } else {
            return false;
        }
    }

    RecordState _recordState = RecordState::Idle;
    bool _recording = false;

    private:
    BufferManager * _bufferManager;
    
    // AudioBuffer * _preMix;
    // AudioBuffer * _mix;
    /*
        ugh... what i want? 
        i guess that let's limit recording to one source.
        so, need to use route mechanism to ensure that whatever we recording will be ready to record.
        than, do we need latency compensation in record?? i guess 1-2 blocks won't be a big deal, so no?

    */

    AudioBuffer * _recBuffer;
    AudioBuffer * _oldRecBuffer;

    const AudioFile * _file = nullptr;
    
    void addVoice(uint8_t velocity, uint8_t pitch, frame_t playbackStart, frame_t playbackEnd, frame_t delayBeforePlayback) const;
    void deleteVoice(uint8_t velocity, uint8_t pitch) const;
    void playbackVoices(const AudioContext &ctx) const;

    mutable std::array<Voice, MAX_VOICES> _voices;
    mutable uint8_t _activeVoiceCount;

    // bool _adsrEnabled; //apply to slices as well
    SamplerMode _mode;
    
    SliceArray _slices;
    SlicerSettings _lastSettings;

    ParameterInt _rootPitch;
    ParameterInt _maxVoices;
    ParameterFrame _sampleStart;
    ParameterFrame _sampleEnd;

    void processIncomingMidi() const;

    friend class SamplerView;
};

}