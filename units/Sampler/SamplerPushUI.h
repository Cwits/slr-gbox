// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "push/primitives/UnitUIBase.h"
#include "push/core/PushPadLayoutBase.h"

#include "units/Sampler/SamplerCommon.h"
#include "common/Version.h"

#include <memory>

namespace slr {
    class SamplerView;    
    class AudioUnitView;
}

namespace PushUI {

class PushUIContext;
class SamplerPushUI;

struct SamplerGridUI : public DefaultGridUI {
    SamplerGridUI(PushLib::Widget *parent, SamplerPushUI * parentUI);
    ~SamplerGridUI();

    void pollUIUpdate() override;
    void paint(PushLib::Painter &painter) override;

    private:
    // SamplerPushUI * _parentUI;
    // uint64_t _customVersion;
    
    friend class SamplerPushUI;
};

struct SamplerUnitUI : public DefaultUnitUI {
    SamplerUnitUI(PushLib::Widget *parent, SamplerPushUI * parentUI);
    ~SamplerUnitUI();

    // void pollUIUpdate() override;
    void paint(PushLib::Painter &painter) override;
    
    private:
    // SamplerPushUI * _parentUI;
    
    friend class SamplerPushUI;
};

struct SlicerPads : public PushLib::PushPadLayout, public Common::Version {
    SlicerPads(SamplerPushUI &parent);
    virtual const unsigned char getNote(const unsigned char &pad);
    virtual void renderPads(PushLib::PushLeds &leds);
    virtual void renderPad(PushLib::PushLeds &leds, const unsigned char &pad, const slr::MidiEventType &type);

    void update(const std::shared_ptr<const slr::SamplerView> &sampler);
    
    private:
    SamplerPushUI &_parent;

    struct SlicePad {
        bool enabled;
        int padColor;
    };

    std::array<SlicePad, MAX_SLICES> _pads;
};

struct SamplerPushUI : public UnitUIBase {
    SamplerPushUI(const std::shared_ptr<const slr::AudioUnitView> &sampler, PushUIContext * uictx);
    ~SamplerPushUI();
    
    bool create(PushUIContext * ctx) override;
    bool destroy(PushUIContext * ctx) override;

    DefaultGridUI * gridUI() override { return _gridUI.get(); }
    DefaultUnitUI * unitUI() override { return _unitUI.get(); }
    // BaseWidget * patchUI() override;
 
    private:
    const std::weak_ptr<const slr::SamplerView> _sampler;
    SlicerPads _slicerPads;


    std::unique_ptr<SamplerGridUI> _gridUI;
    std::unique_ptr<SamplerUnitUI> _unitUI;

    friend class SamplerGridUI;
    friend class SamplerUnitUI;
};

}