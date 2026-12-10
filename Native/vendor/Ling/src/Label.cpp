#include "pch.h"
#include "../include/Label.h"
#include "../include/WinBase.h"
#include "../include/Text.h"
#include "../include/TextBox.h"
namespace Ling {
Label::Label(WinBase* win) : Node(win) {
    text=makeChild<Text>();
    auto weak=getWeakThis();
    downTok_=win->onMouseDown.add([this,weak](POINT p,bool right) { if(!weak.lock())return; pressed_=!right && isPosIn(p); downPos_=p; });
    upTok_=win->onMouseUp.add([this,weak](POINT p,bool right) {
        if(!weak.lock())return;
        const bool click=pressed_ && !right && isPosIn(p) && std::abs(p.x-downPos_.x)<4 && std::abs(p.y-downPos_.y)<4;
        pressed_=false;
        if(click && selection_) onTextClick(this,selection_->hitTextIndex(p));
    });
    cursorTok_=win->onCursor.add([this,weak](bool* handled) {
        if(!weak.lock() || !handCursor_)return;
        POINT p{}; GetCursorPos(&p); ScreenToClient(this->win->hwnd,&p);
        if(isPosIn(p)) { SetCursor(LoadCursor(nullptr,IDC_HAND)); *handled=true; }
    });
}
Label::~Label() { win->onMouseDown.remove(downTok_); win->onMouseUp.remove(upTok_); win->onCursor.remove(cursorTok_); }
std::wstring Label::getText() { return selection_ ? selection_->getText() : text->getText(); }
void Label::setText(const std::wstring& s) { text->setText(s); if(selection_)selection_->setText(s); }
void Label::setFontSize(float v) { fontSize_=v; text->setFontSize(v); if(selection_)selection_->setFontSize(v); }
void Label::setFontFamily(const std::wstring& v) { fontFamily_=v; text->setFontFamily(v); if(selection_)selection_->setFontFamily(v); }
void Label::setColor(Color c) { color_=c; text->setColor(c); if(selection_)selection_->setColor(c); }
void Label::setFontWeight(int v) { fontWeight_=v; text->setFontWeight(v); if(selection_)selection_->setBold(v>=600); }
void Label::setSelectable(bool v) {
    if(v && !selection_) {
        selection_=makeChild<TextBox>(); selection_->setPadding(0); selection_->setReadOnly(true);
        selection_->setAutoSize(true); selection_->setFontSize(fontSize_); selection_->setFontFamily(fontFamily_);
        selection_->setColor(color_); selection_->setBold(fontWeight_>=600); selection_->setText(text->getText());
        selection_->setTextHoverCursor(!handCursor_);
    }
    if(v) { text->hide(); selection_->show(); } else { text->show(); if(selection_)selection_->hide(); }
    win->refresh();
}
void Label::setHandCursor(bool v) { handCursor_=v; if(selection_)selection_->setTextHoverCursor(!v); }
void Label::setTextRangeColor(int a,int b,Color c) { if(!selection_)setSelectable(true); selection_->setTextRangeColor(a,b,c); }
}
