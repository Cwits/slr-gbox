// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "display/primitives/Popup.h"
#include "display/primitives/Button.h"

#include <vector>

namespace UI {

class UIContext;
struct Button;
struct Label;

struct VirtualMidiKeyboard : public Popup {
    VirtualMidiKeyboard(BaseWidget * parent, UIContext * const uictx);
    ~VirtualMidiKeyboard();

    const int octaveModifier() const { return _octave; }

    private:
    int _octave;

    struct Key : public Button {
        Key(BaseWidget *parent, std::string text = "");
        ~Key();

        int note;
    };

    bool keyAction(const Key *k, bool isPressed) const;
    std::vector<Key*> _keys;
    std::unique_ptr<Button> _btnOctaveUp;
    std::unique_ptr<Button> _btnOctaveDown;
    std::unique_ptr<Label> _lblOctave;
};

}