// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <string>
#include <atomic>
#include "common/defines.h"

namespace slr {

enum class FileType { Error = -1, Audio, Midi, AudioPeak, All };

class File {
    public:
    // File();
    File(FileType type, const ID forcedId);
    virtual ~File();

    //temporary meaned for recording only -> creates new file
    // virtual bool createTemporary(std::string & path) = 0;
    virtual bool open(std::string & path) = 0;
    virtual bool save() const = 0;
    virtual bool close() = 0;

    virtual void prepareForRecord() = 0;
    virtual void finishAfterRecord() = 0;

    virtual frame_t frames() const = 0;

    FileType type() const { return _type; }
    bool isAudio() const { return _type == FileType::Audio ? true : false; }
    bool isMidi() const { return _type == FileType::Midi ? true : false; }
    bool isAudioPeak() const { return _type == FileType::AudioPeak ? true : false; }
    ID id() const { return _uniqueId; }

    void setName(std::string & name) { _name = name; } 
    const std::string & name() const { return _name; }

    //path must be full(contains name as well)
    void setPath(std::string & path) { _path = path; }
    //path is full(contains name as well)
    const std::string & path() const { return _path; }

    bool dirty() const { return _dirty; }
    void markDirty() { _dirty = true; }

    //e.g. when you need to manipulate audio buffer of file
    //you set it offline, manipulate by file worker and than set back online, or not???
    bool offline() const { return _offline; }
    void setOffline() { _offline = true; }
    void setOnline() { _offline = false; }

    protected:
    std::string _name;
    std::string _path;

    void clearDirty() const { _dirty = false; }

    private:
    FileType _type;
    ID _uniqueId;
    mutable std::atomic<bool> _dirty;

    bool _offline;
};
    
}