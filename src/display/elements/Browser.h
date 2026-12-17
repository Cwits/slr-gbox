// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "display/primitives/BaseWidget.h"

#include <string>
#include <vector>
#include <memory>

namespace UI {

class Button;
class Label;
class UIContext;
struct DropDown;

class Browser : public BaseWidget {
    public:
    Browser(BaseWidget* parent, UIContext * const uictx);
    ~Browser();

    private:
    UIContext * const _uictx;

    void parse();
    void goUp();
    void parseProject();
    
    std::string _lastParsedPath;
    std::vector<std::string> _folders;
    std::vector<std::string> _files;
    
    std::string _dragndrop;

    std::unique_ptr<Button> _btnRefresh;
    std::unique_ptr<Button> _btnDirUp;
    std::unique_ptr<Label> _lblLastPath;
    std::unique_ptr<DropDown> _ddCategory;

    struct element {
        element(){}
        ~element();
        void init(Browser *parent, const std::string &iconText, const std::string &labelText, std::string &size, int ypos);
        lv_obj_t * _icon;  
        Label * _text;
        Label * _fileSize = nullptr;
    };
    std::vector<std::unique_ptr<element>> _elements;

    Label * _lastTouched;

    bool handleTouchDown(const GestLib::TouchDownEvent &down);
    bool handleTouchUp(const GestLib::TouchUpEvent &up);
    bool handleTap(const GestLib::TapGesture &tap);
    bool handleDrag(const GestLib::DragGesture & drag);
    bool handleSwipe(const GestLib::SwipeGesture &swipe);

    Label * findLabel(int x, int y);
};

}