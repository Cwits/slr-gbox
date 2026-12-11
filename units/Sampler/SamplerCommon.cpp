// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#include "units/Sampler/SamplerCommon.h"

#include "core/primitives/AudioFile.h"
#include "core/primitives/AudioBuffer.h"

#include "common/defines.h"
#include "common/Math.h"

#include <vector>
#include <algorithm>

SliceArray analyzeForTransients(const SlicerSettings &settings, const slr::AudioFile *f,  const slr::frame_t start, const slr::frame_t end);

SliceArray analyzeFile(const SlicerSettings settings, const slr::AudioFile *file, const slr::frame_t start, const slr::frame_t end) {
    SliceArray ret{};

    //lets assume that all channels of file have +- same transients
    switch(settings.mode) {
        case(SlicerSettings::Mode::Transient): {
            ret = analyzeForTransients(settings, file, start, end);
        } break;
        case(SlicerSettings::Mode::Beat): {

        } break;
        case(SlicerSettings::Mode::Manual): { 
            //just skip
        } break;
    }

    return ret;
}

/*
    need to look for some sudden, short-lived bursts of energy within some window? 
*/
SliceArray analyzeForTransients(const SlicerSettings &settings, const slr::AudioFile *file, const slr::frame_t start, const slr::frame_t end) {
    using namespace slr;
    
    struct SortedValue {
        sample_t absvalue;
        frame_t position;
    };

    const AudioBuffer *buf = file->data();
    std::vector<SortedValue> sorted;

    //collect everything above threshold
    for(frame_t f=start; f<end; ++f) {
        sample_t smp = Math::abs((*buf)[0][f]);
        
        if(smp >= settings.minThreshold) {
            sample_t best = 0.0f;
            std::size_t bestpos = 0;
            while(smp >= settings.minThreshold) {
                if(smp > best) {
                    best = smp;
                    bestpos = f;
                }
                
                ++f;
                smp = Math::abs((*buf)[0][f]);
            }

            SortedValue sv;
            sv.absvalue = best;
            sv.position = bestpos;
            sorted.push_back(sv);
        }
    }

    /*
        R = delta Pos[i] / median(delta Pos[]), if R > 5 e.g. than new chunk
        https://github.com/tmdarwen/AudioLib/blob/master/Documentation/TransientDetection.md
    */
    //sort things that are too close
    std::vector<SortedValue> sorted2;
    for(std::size_t i=0; i<sorted.size(); ++i) {
        std::size_t end = 0;
        SortedValue &v = sorted[i];

        for(std::size_t y=i+1; y<sorted.size(); ++y) {
            SortedValue &prev = sorted[y-1];
            SortedValue &next = sorted[y];
            
            frame_t diff = next.position - prev.position;
            if(diff > 2000) {
                end = y-1;
                break;
            }
        }

        if(end == 0) end = sorted.size();
        //find max from i to y;
        sample_t best = 0.0f;
        std::size_t pos = 0;
        for(std::size_t y=i; y<end; ++y) {
            SortedValue &sv = sorted[y];

            if(sv.absvalue > best) {
                best = sv.absvalue;
                pos = sv.position;
            }
        }

        if(!Math::isApproximatelyZero(best) && pos != 0) {
            SortedValue newsort;
            newsort.absvalue = best;
            newsort.position = pos;
            sorted2.push_back(newsort);
        }

        i = end+1;
    }

    SliceArray ret;
    for(std::size_t i=0; i<sorted2.size(); ++i) {
        if(i >= MAX_SLICES) {
            break;
        }
        ret[i].active = true;
        ret[i].pitch = 36;
        ret[i].sliceStart = sorted2[i].position;
        if(i > 0) {
            ret[i-1].sliceEnd = sorted2[i].position;
        }
    }
    
    if(sorted2.size()) {
        if(sorted2.size() >= MAX_SLICES) ret[MAX_SLICES-1].sliceEnd = end;
        else ret[sorted2.size()-1].sliceEnd = end;
    }

    return ret;
}