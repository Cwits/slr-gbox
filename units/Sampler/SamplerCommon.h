// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "common/defines.h"
#include <array>

constexpr int DEFAULT_ROOT_PITCH = 36;
constexpr int MAX_VOICES = 32;
constexpr int DEFAULT_VOICES = 8;

enum class SamplerMode {
    Classic,
    OneShot,
    Slicer
};


struct SlicerSettings {
    SlicerSettings() = default;
    SlicerSettings(const SlicerSettings &rhs) = default; 
    SlicerSettings& operator=(const SlicerSettings &rhs) = default;
    
    enum class Mode {
        Transient,
        Beat,
        Manual
    };

    Mode mode = Mode::Transient;
    int sensetivity = 100; //for transient, range [0, 100]
    slr::sample_t minThreshold = 0.3;
    slr::frame_t minimalSpacing = 500; //for transient, in samples
    slr::frame_t window = 100;

    int beatGrid = 16;
};

struct Slice {
    Slice() = default;
    Slice(const Slice &rhs) = default;
    Slice& operator=(const Slice&rhs) = default;

    bool active = false;
    int pitch = 0;
    slr::frame_t sliceStart = 0;
    slr::frame_t sliceEnd = 0;
};


constexpr int MAX_SLICES = 128;
using SliceArray = std::array<Slice, MAX_SLICES>;

namespace slr {
    struct AudioFile;
}

SliceArray analyzeFile(const SlicerSettings settings, const slr::AudioFile *file, const slr::frame_t start, const slr::frame_t end);