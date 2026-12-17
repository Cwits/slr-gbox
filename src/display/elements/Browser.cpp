// SPDX-FileCopyrightText: 2025 Cwits
// SPDX-License-Identifier: GPL-3.0-or-later

#include "display/elements/Browser.h"
#include "display/utility/layoutSizes.h"
#include "display/utility/DefaultStyles.h"
#include "display/utility/DefaultColors.h"
#include "display/utility/UIContext.h"
#include "display/utility/DragContext.h"
#include "display/primitives/Button.h"
#include "display/primitives/Label.h"
#include "display/primitives/DropDown.h"
#include "display/utility/Macros.h"

#include "core/SettingsManager.h"
#include "core/ControlEngine.h"
#include "core/FileWorker.h"
#include "core/primitives/File.h"

#include "common/logger.h"
#include "common/Math.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>

namespace UI {

const int FIRST_ITEM_Y = 10+Layout::PARSED_PATH_Y+lv_font_get_line_height(&DEFAULT_FONT);
const int _lineHeight = lv_font_get_line_height(&BROWSER_ELEMENT_FONT)+3;

// const std::string DEFAULE_PATH = "/home/portablejoe/music/";

Browser::Browser(BaseWidget* parent, UIContext * const uictx) : 
    BaseWidget(parent, true),
    _uictx(uictx)
{
    setPos(Layout::WORKSPACE_POSITION_X, Layout::WORKSPACE_POSITION_Y);
    setSize(Layout::WORKSPACE_WIDTH, Layout::WORKSPACE_HEIGHT);
    lv_obj_add_style(_lvhost, &Style::workspace, 0);
    lv_obj_set_scrollbar_mode(_lvhost, LV_SCROLLBAR_MODE_OFF);

    int posx = parent->width()-Layout::Button-Layout::Margin;

    BUTTONDEF(_btnRefresh, posx, Layout::Margin, LV_SYMBOL_REFRESH);
    _btnRefresh->tapCallback([this](const GestLib::TapGesture &) -> bool {
        if(_lastParsedPath.compare("Project") == 0) {
            parseProject();
        } else {
            parse();
        }
        return true;
    });

    posx -= (Layout::Button+Layout::Margin);
    BUTTONDEF(_btnDirUp, posx, Layout::Margin, LV_SYMBOL_UP);
    _btnDirUp->tapCallback([this](const GestLib::TapGesture &) -> bool {
        if(_ddCategory->selectedItem().compare("Project") == 0) {
            void();
        } else {
            parse();
            this->goUp(); 
        }
        return true;
    });

    _lblLastPath = std::make_unique<Label>(this, "");
    _lblLastPath->setSize(Layout::PARSED_PATH_W, lv_font_get_line_height(&DEFAULT_FONT));
    _lblLastPath->setPos(Layout::PARSED_PATH_X, Layout::PARSED_PATH_Y);
    _lblLastPath->setFont(&DEFAULT_FONT);

    _lastTouched = nullptr;

    _ddCategory = std::make_unique<DropDown>(this);
    std::vector<std::string> list = { "File System", "Project" };
    _ddCategory->setItems(list);
    _ddCategory->setSelected(list[0]);

    posx = parent->width()-((Layout::Button+Layout::Margin)*2)-100;
    _ddCategory->setSize((Layout::Button+Layout::Margin)*2, Layout::Button);
    _ddCategory->setPos(posx, (Layout::Margin*2) + Layout::Button);
    _ddCategory->selectedCallback([this](std::string res) {
        if(res.compare("File System") == 0) {
            //show file system files
            parse();
        } else if(res.compare("Project") == 0) {
            //show files from FileWorker(already loaded)
            parseProject();
        }
    });

    touchDownCallback(std::bind(&Browser::handleTouchDown, this, std::placeholders::_1));
    touchUpCallback(std::bind(&Browser::handleTouchUp, this, std::placeholders::_1));
    tapCallback(std::bind(&Browser::handleTap, this, std::placeholders::_1));
    dragCallback(std::bind(&Browser::handleDrag, this, std::placeholders::_1));
    swipeCallback(std::bind(&Browser::handleSwipe, this, std::placeholders::_1));

    parse();
}

Browser::~Browser() {
    _elements.clear();
}

void Browser::parse() {
    struct dirent *entry;
    if(_lastParsedPath.empty()) _lastParsedPath = slr::SettingsManager::getDefaultStorage();

    DIR * dir = opendir(_lastParsedPath.c_str());
    if(dir == nullptr) {
        LOG_ERROR("Browser: Failed to parse path %s", _lastParsedPath.c_str());
        return;
    }

    int subdirCount = 0;
    int fileCount = 0;
    _folders.clear();
    _files.clear();

    while((entry = readdir(dir)) != NULL) {
        std::string temp;
        temp.append(entry->d_name);
        if(temp == "." || temp =="..") continue;
        if(temp.at(0) == '.') continue;
        if(entry->d_type == 4) {
            _folders.push_back(temp);
            subdirCount++;
        } else if(entry->d_type == 8) {
            _files.push_back(temp);
            fileCount++;
        }
    }
    
    closedir(dir);   
    
    std::sort(_folders.begin(), _folders.end());
    std::sort(_files.begin(), _files.end());

    std::size_t s = _folders.size()+_files.size();
    
    _elements.clear();
    _elements.reserve(s);

    int initY = FIRST_ITEM_Y;
    const int margin = 10;
    std::size_t subs = _folders.size();
    static std::string iconText;
    for(std::size_t i=0; i<s; ++i) {
        std::string & text = (i >= subs ? _files.at(i-subs) : _folders.at(i));
        
        iconText.clear();
        if(i < subs) {
            iconText = std::string(LV_SYMBOL_DIRECTORY);
        } else {
            //file
            if(text.substr(text.size()-4, text.size()) == ".wav") {
                iconText = std::string(LV_SYMBOL_AUDIO);
            } else if(text.substr(text.size()-6, text.size()) == ".slrpk") {
                iconText = std::string(LV_SYMBOL_IMAGE); 
            } else {
                iconText = std::string(LV_SYMBOL_FILE);
            }
            
        }

        std::string filesize;
        if(i >= subs) {
            //get file size
            std::string path = _lastParsedPath + text;
            struct stat st;
            if (stat(path.c_str(), &st) == 0) {
                filesize = std::to_string(static_cast<long long>(st.st_size)); //For regular files, the file size in bytes
            }
        }

        std::unique_ptr<element> el = std::make_unique<element>();
        el->init(this, iconText, text, filesize, initY);
        _elements.push_back(std::move(el));

        initY += (_lineHeight+margin);
    }

    _lblLastPath->setText(_lastParsedPath);
}

void Browser::goUp() {
    try {
        std::string tmp = _lastParsedPath.substr(0, _lastParsedPath.find_last_of("/"));
        std::string newPath = _lastParsedPath.substr(0, tmp.find_last_of("/")+1);
        _lastParsedPath = newPath;
        parse();
    } catch(...) {
        LOG_WARN("Are we parsed project files?");
    }
}

void Browser::parseProject() {
    _folders.clear();
    _files.clear();

    const std::vector<const slr::File*> list = slr::ControlEngine::fileWorker()->listFiles();
    
    _elements.clear();
    _elements.reserve(list.size());

    
    int initY = FIRST_ITEM_Y;
    const int margin = 10;
    std::size_t subs = _folders.size();
    static std::string iconText;
    for(std::size_t i=0; i<list.size(); ++i) {
        // std::string & text = (i >= subs ? _files.at(i-subs) : _folders.at(i));
        const std::string &text = list[i]->name();
        
        iconText.clear();
        //file
        if(text.substr(text.size()-4, text.size()) == ".wav") {
            iconText = std::string(LV_SYMBOL_AUDIO);
        } else if(text.substr(text.size()-6, text.size()) == ".slrpk") {
            iconText = std::string(LV_SYMBOL_IMAGE); 
        } else {
            iconText = std::string(LV_SYMBOL_FILE);
        }

        std::string filesize;
        if(i >= subs) {
            //get file size
            std::string path = list[i]->path(); //_lastParsedPath + text;
            struct stat st;
            if (stat(path.c_str(), &st) == 0) {
                filesize = std::to_string(static_cast<long long>(st.st_size)); //For regular files, the file size in bytes
            }
        }

        std::unique_ptr<element> el = std::make_unique<element>();
        el->init(this, iconText, text, filesize, initY);
        _elements.push_back(std::move(el));

        initY += (_lineHeight+margin);
    }

    _lblLastPath->setText("Project Files");
}

bool Browser::handleTouchDown(const GestLib::TouchDownEvent &down) {
    int notAbsX = down.x - getX();
    int notAbsY = down.y - getY();
    Label * lb = findLabel(notAbsX, notAbsY);

    if(lb) {
        lb->setTextColor(Colors::White);

        _lastTouched = lb;
    }

    return true;
}

bool Browser::handleTouchUp(const GestLib::TouchUpEvent &up) {
    if(_lastTouched) {
        _lastTouched->setTextColor(Colors::Black);
        _lastTouched = nullptr;
    } 

    return true;
}

bool Browser::handleTap(const GestLib::TapGesture &tap) { 
    int notAbsX = tap.x - getX();
    int notAbsY = tap.y - getY();

    std::size_t size = _folders.size();
    if(notAbsY < (static_cast<int>(size)*(_lineHeight+10))+FIRST_ITEM_Y) { //lineheight + margin
        //it's folder
        Label * lb = findLabel(notAbsX, notAbsY);

        if(lb) {
            // std::string text;
            // text = lb->text();
            _lastParsedPath.append(lb->text());
            _lastParsedPath.append("/");

            //because otherwise we'll be checking garbage -> 
            //label most probably will be deleted at that point
            _uictx->cancleGesture(lb);
            _lastTouched = nullptr;
            parse();
        }
    } else {
        //it's file
    }

    return true;
}

bool Browser::handleDrag(const GestLib::DragGesture & drag) {
    if(drag.state == GestLib::GestureState::Start) {
        LOG_INFO("Drag Start x: %d, y: %d", drag.x, drag.y);
        int notAbsX = drag.x - getX();
        int notAbsY = drag.y - getY();

        //find label under drag
        Label * lb = findLabel(notAbsX, notAbsY);

        if(lb == nullptr) {
            LOG_WARN("Failed to find label");
            return false;
        }
        // LOG_INFO("Found label: %s", lb->text().c_str());

        _dragndrop.clear();
        if(_ddCategory->selectedItem().compare("Project") == 0) {
            const std::vector<const slr::File*> list = slr::ControlEngine::fileWorker()->listFiles();
            for(auto &f : list) {
                if(f->name().compare(lb->text()) == 0) {
                    _dragndrop.append(f->path());
                }
            }
        } else {
            _dragndrop.append(_lastParsedPath);
            _dragndrop.append(lb->text());
            // _dragndrop = lb->text();
        }

        if(_dragndrop.empty()) {
            LOG_ERROR("path to file is empty");
            return false;
        }

        DragContext & ctx = *_uictx->dragContext();
        ctx.origin = this;
        ctx.startX = drag.x;
        ctx.startY = drag.y;
        ctx.payload.type = DragPayload::DataType::FilePath;
        ctx.payload.filePath.path = &_dragndrop;
        ctx.dragOnGoing = true;
        ctx.updateIconPos(drag.x, drag.y);
        ctx.showIcon();

        /* 
            TODO: show selector that will allow to select where we want to drag.
            that means we have to make transferGesture to selector and than from selector
            make another transfer to destination
        */
        
        _uictx->transferGesture(_uictx->dragSelector(), GestLib::Gestures::Drag);
        _uictx->_popManager->enableDragSelector();
        // return true;
    } else if(drag.state == GestLib::GestureState::Move) {
        LOG_INFO("Drag Move x: %d, y: %d, dx: %d, dy: %d", drag.x, drag.y, drag.dx, drag.dy);
    } else if(drag.state == GestLib::GestureState::End) {
        LOG_INFO("Drag End x: %d, y: %d", drag.x, drag.y);
    }

    return true;
}

bool Browser::handleSwipe(const GestLib::SwipeGesture &swipe) {
    if(swipe.state == GestLib::GestureState::Start) {

    } else if(swipe.state == GestLib::GestureState::Move) {
        std::size_t size = _elements.size();
        if(size == 0) return false;

        int totalHeight = static_cast<int>(size) * _lineHeight;
        if(totalHeight < (height()-FIRST_ITEM_Y)) return false;

        if(Math::abs(swipe.dy) < 4) return false;

        // LOG_INFO("Browser Swipe");
        int mod = swipe.dy*2;
        if(swipe.dy > 0) {
            //from bottom to top - want to scroll to last element
            LOG_INFO("Up");            
            int y = _elements.at(size-1)->_text->getY();
            if(y <= (height()-FIRST_ITEM_Y-40)) return true;

            int diff = (height()-FIRST_ITEM_Y-40) - y;
            if(diff > mod) mod = diff;

            for(std::size_t i=0; i<size; ++i) {
                element *el = _elements.at(i).get();
                Label *lb = el->_text;
                int cx = lb->getX();
                int cy = lb->getY();
                lb->setPos(cx, cy-mod);
                lv_obj_set_y(el->_icon, cy-mod);
                if(el->_fileSize) el->_fileSize->setPos(el->_fileSize->getX(), cy-mod);
            }
        } else if(swipe.dy < 0) {
            //from top to bottom - want to scroll to first element
            LOG_INFO("Down");
            int y = _elements.at(0)->_text->getY();
            if(y >= FIRST_ITEM_Y) return true;
            
            int diff = FIRST_ITEM_Y - y;
            if(diff < mod) mod = diff;

            for(std::size_t i=0; i<size; ++i) {
                element *el = _elements.at(i).get();
                Label *lb = el->_text;
                int cx = lb->getX();
                int cy = lb->getY();
                lb->setPos(cx, cy-mod);
                lv_obj_set_y(el->_icon, cy-mod);
                if(el->_fileSize) el->_fileSize->setPos(el->_fileSize->getX(), cy-mod);
            }
        }
    } else if(swipe.state == GestLib::GestureState::End) {

    }
    return true;
}

Label * Browser::findLabel(int x, int y) {
    std::size_t size = _elements.size();
    
    for(std::size_t i=0; i<size; ++i) {
        Label * lb = _elements.at(i)->_text;
        if(!lb->contains(x, y)) {
            continue;
        }

        return lb;
    }

    return nullptr;
}

Browser::element::~element() {
    lv_obj_delete(_icon); 
    delete _text;
    if(_fileSize) delete _fileSize;
}

void Browser::element::init(Browser *parent, const std::string &iconText, const std::string &labelText, std::string &size, int ypos) {
    lv_obj_t * icon = lv_label_create(parent->lvhost());
    lv_label_set_text(icon, iconText.c_str());
    lv_obj_set_size(icon, _lineHeight, _lineHeight);
    lv_obj_set_pos(icon, Layout::BROWSER_ELEMENT_ICON_X, ypos);
    lv_obj_set_style_text_font(icon, &BROWSER_ELEMENT_FONT, 0);

    Label * lb = new Label(parent, labelText);
    lb->setPos(_lineHeight+Layout::BROWSER_ELEMENT_ICON_X, ypos);
    lb->setSize(Layout::BROWSER_ELEMENT_TEXT_W, _lineHeight);
    lb->setFont(&BROWSER_ELEMENT_FONT);
    lb->setTextPos(5, 0);
    //ugh... animation is heavy thing :/
    // lv_obj_set_size(lb->label(), BROWSER_ELEMENT_TEXT_W, _lineHeight);
    // lv_label_set_long_mode(lb->label(), LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    // lv_obj_set_style_anim(lb->label(), &_browserElementAnimation, 0);
    lv_obj_add_style(lb->lvhost(), &Style::browserElementStyle, 0);
        

    if(!size.empty()) {
        _fileSize = new Label(parent, size);
        _fileSize->setPos(Layout::BROWSER_ELEMENT_TEXT_W - 100, ypos);
        _fileSize->setSize(150, _lineHeight);
        lv_obj_add_style(_fileSize->lvhost(), &Style::browserElementStyle, 0);
        lv_obj_set_style_border_width(_fileSize->lvhost(), 0, 0);
    }

    _icon = icon;
    _text = lb;
}

}