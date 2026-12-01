// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#include "display/popups/VirtualMidiKeyboard.h"
#include "display/utility/layoutSizes.h"
#include "display/utility/DefaultColors.h"
#include "display/utility/DefaultStyles.h"
#include "display/primitives/Button.h"
#include "display/primitives/Label.h"

#include  "core/actions/Actions.h"

#include "common/logger.h"

constexpr int WHITE_KEYS_COUNT = 14;
constexpr int BLACK_KEYS_COUNT = 10;
constexpr int WHITE_WIDTH = UI::Layout::TOTAL_WIDTH/WHITE_KEYS_COUNT; //two octaves
constexpr int BLACK_WIDTH = WHITE_WIDTH - (WHITE_WIDTH/3);
constexpr int _defaultWhiteNotes[WHITE_KEYS_COUNT] = { 
    36, 38, 40, 41, 43, 45, 47, 
    48, 50, 52, 53, 55, 57, 59 
};
constexpr int _defaultBlackNotes[BLACK_KEYS_COUNT] = { 
    37, 39, 42, 44, 46, 
    49, 51, 54, 56, 58 
};
const std::string _whiteLetters[7] = {
    "C", "D", "E", "F", "G", "A", "B"
};

lv_style_t whiteStyle;
lv_style_t blackStyle;

namespace UI {

VirtualMidiKeyboard::VirtualMidiKeyboard(BaseWidget * parent, UIContext * const uictx) :
    Popup(parent, uictx)    
{
    const int height = parent->height()/2;
    setSize(parent->width(), height);
    setPos(0, height);
    addStyle(&Style::PopupDefault);

    lv_style_init(&whiteStyle);
    lv_style_set_margin_all(&whiteStyle, 0);
    lv_style_set_radius(&whiteStyle, 0);
    lv_style_set_border_width(&whiteStyle, 1);
    lv_style_set_border_color(&whiteStyle, Colors::Gray);
    lv_style_set_bg_color(&whiteStyle, Colors::White);

    lv_style_init(&blackStyle);
    lv_style_copy(&blackStyle, &whiteStyle);
    lv_style_set_bg_color(&blackStyle, Colors::Black);

    _octave = 0;

    int posx = 0;
    for(int i=0; i<WHITE_KEYS_COUNT; ++i) {
        Key *k = new Key(this, _whiteLetters[i%7]);
        k->setSize(WHITE_WIDTH, height);
        k->setPos(posx, 0);
        k->setTextColorHex(0x000000);
        k->setTextPos(0, 170);
        k->setFont(&DEFAULT_FONT);
        lv_obj_add_style(k->lvhost(), &whiteStyle, 0);
        
        posx += WHITE_WIDTH;

        k->note = _defaultWhiteNotes[i];
        k->touchDownCallback([k, this](const GestLib::TouchDownEvent &td) -> bool {
            k->setColor(Colors::ButtonPressed);
            return keyAction(k, true);
        }); 
        k->touchUpCallback([k, this](const GestLib::TouchUpEvent &tu) -> bool {
            k->setColor(Colors::White);
            return keyAction(k, false);
        });

        _keys.push_back(k);
    }

    int tmp = WHITE_WIDTH/3;
    posx = WHITE_WIDTH - tmp;
    for(int i=0; i<BLACK_KEYS_COUNT; ++i) {
        Key *k = new Key(this);
        k->setSize(BLACK_WIDTH, height - (height/3));
        k->setPos(posx, 0);
        lv_obj_add_style(k->lvhost(), &blackStyle, 0);

        int tmp2 = i%5;
        if(tmp2 == 1 || tmp2 == 4) {
            posx += (WHITE_WIDTH*2);
        } else {
            posx += WHITE_WIDTH;
        }

        k->note = _defaultBlackNotes[i];
        k->touchDownCallback([k, this](const GestLib::TouchDownEvent &tap) -> bool {
            k->setColor(Colors::ButtonPressed);
            return keyAction(k, true);
        });
        k->touchUpCallback([k, this](const GestLib::TouchUpEvent &tu) -> bool {
            k->setColor(Colors::Black);
            return keyAction(k, false);
        });
        
        _keys.push_back(k);
    }

    
    _btnOctaveUp = std::make_unique<Button>(this, "Up");
    _btnOctaveUp->setPos(1700, 20);
    _btnOctaveUp->tapCallback([this](const GestLib::TapGesture &tap) -> bool {
        if(this->_octave < 72) {
            this->_octave += 12;
            this->_lblOctave->setText(std::to_string(this->_octave));
        }
        return true;
    });
    
    _btnOctaveDown = std::make_unique<Button>(this, "Down");
    _btnOctaveDown->setPos(1800, 20);
    _btnOctaveDown->tapCallback([this](const GestLib::TapGesture &tap) -> bool {
        if(this->_octave > -36) {
            this->_octave -= 12;
            this->_lblOctave->setText(std::to_string(this->_octave));
        }
        return true;
    });
    
    _lblOctave = std::make_unique<Label>(this, "0");
    _lblOctave->setPos(1640, 40);
    _lblOctave->setSize(100, 40);
}

VirtualMidiKeyboard::~VirtualMidiKeyboard() {
    for(auto k : _keys) {
        delete k;
    }
}

VirtualMidiKeyboard::Key::Key(BaseWidget *parent, std::string text) :
    Button(parent, text)
{

}

VirtualMidiKeyboard::Key::~Key() {

}

bool VirtualMidiKeyboard::keyAction(const Key *k, bool isPressed) const {
    int key = k->note + _octave;
    if(key < 0 || key > 127) return true;

    LOG_INFO("Key pressed: %d", key);
    auto act = std::make_unique<slr::Actions::VMKTrigger>();
    act->note = key;
    act->velocity = 127;
    act->channel = 0;
    act->isPressed = isPressed;
    slr::EmitAction(std::move(act));
    return true;
}

}