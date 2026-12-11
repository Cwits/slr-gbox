// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later
#include "units/Sampler/SamplerPushUI.h"
#include "units/Sampler/SamplerView.h"

#include "snapshots/AudioUnitView.h"

#include "push/utility/PushUIContext.h"
#include "push/core/PushContext.h"
#include "push/core/PushLeds.h"

#include <cassert>

namespace PushUI {

SamplerGridUI::SamplerGridUI(PushLib::Widget *parent, SamplerPushUI * parentUI) 
    : DefaultGridUI(parent, parentUI)
{

}

SamplerGridUI::~SamplerGridUI() {

}

void SamplerGridUI::pollUIUpdate() {
    const std::shared_ptr<const slr::SamplerView> sampler = static_cast<SamplerPushUI*>(_parentUI)->_sampler.lock();

    if(sampler->mode() == SamplerMode::Slicer) {
        if(_parentUI->uictx()->pctx()->currentPadLayout() == &static_cast<SamplerPushUI*>(_parentUI)->_slicerPads) {
            static_cast<SamplerPushUI*>(_parentUI)->_slicerPads.update(sampler);
        } else {
            static_cast<SamplerPushUI*>(_parentUI)->_slicerPads.update(sampler);
            static_cast<SamplerPushUI*>(_parentUI)->uictx()->pctx()->setPadsLayout(&static_cast<SamplerPushUI*>(_parentUI)->_slicerPads);
        }
    }
}

void SamplerGridUI::paint(PushLib::Painter &painter) {
    DefaultGridUI::paint(painter);
}


SamplerUnitUI::SamplerUnitUI(PushLib::Widget *parent, SamplerPushUI * parentUI) 
    : DefaultUnitUI(parent, parentUI)
{

}

SamplerUnitUI::~SamplerUnitUI() {

}

void SamplerUnitUI::paint(PushLib::Painter &painter) {
    DefaultUnitUI::paint(painter);
}


SamplerPushUI::SamplerPushUI(const std::shared_ptr<const slr::AudioUnitView> &sampler, PushUIContext * uictx) 
    : UnitUIBase(sampler, uictx),
    _sampler(std::dynamic_pointer_cast<const slr::SamplerView>(sampler)),
    _slicerPads(*this)
{
    assert(!_sampler.expired() && "Unable to cast pointer");
}

SamplerPushUI::~SamplerPushUI() {

}

bool SamplerPushUI::create(PushUIContext * ctx) {
    _gridUI.reset();
    _unitUI.reset();

    _gridUI = std::make_unique<SamplerGridUI>(ctx->gridWidget(), this);
    _unitUI = std::make_unique<SamplerUnitUI>(ctx->unitWidget(), this);
    return true;
}

bool SamplerPushUI::destroy(PushUIContext * ctx) {
    _gridUI.reset();
    _unitUI.reset();


    return true;
}

SlicerPads::SlicerPads(SamplerPushUI &parent) :
    _parent(parent)
{

}

const unsigned char SlicerPads::getNote(const unsigned char &pad) { 
    unsigned char idx = pad - 36;
    if(_pads[idx].enabled) return idx;

    return 255; 
}

void SlicerPads::renderPads(PushLib::PushLeds &leds) {
    std::vector<PushLib::Pad> batch;
    batch.reserve(64);

    for(int i=0; i<64; ++i) {
        PushLib::Pad p;
        p.num = i+36;
        p.anim = PushLib::LedAnimation();
        p.color = _pads[i].enabled ? _pads[i].padColor : 0;
        batch.push_back(p);
    }
    leds.setPadsColor(batch);
}

void SlicerPads::renderPad(PushLib::PushLeds &leds, const unsigned char &pad, const slr::MidiEventType &type) {
    int idx = pad-36;
    if(!_pads[idx].enabled) return;

    PushLib::Pad p;
    p.num = pad;
    p.anim = PushLib::LedAnimation();
    if(type == slr::MidiEventType::NoteOn)
        p.color = 65;
    else if(type == slr::MidiEventType::NoteOff) {
        p.color = _pads[idx].padColor;
    }
    leds.setPadColor(p);
}

void SlicerPads::update(const std::shared_ptr<const slr::SamplerView> &sampler) {
    if(!compareAndSave(sampler->sliceVersion())) return;

    //need to threadsafely cache pads 
    //so that calling getNote, renderPads, renderPad is safe to call
    //and safe from rest of flow...


    //guess here would be good to use double buffer with atomic pointer to array??

    const SliceArray &arr = sampler->slices();
    int padColor = 45;

    for(int i=0; i<MAX_SLICES; ++i) {
        const Slice &s = arr[i];
        SlicePad &sp = _pads[i];

        sp.enabled = s.active;
        sp.padColor = padColor;
    }
}



}