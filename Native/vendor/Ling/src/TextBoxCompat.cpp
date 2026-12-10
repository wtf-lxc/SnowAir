#include "pch.h"
#include "../include/TextBox.h"
#include "../include/WinBase.h"
namespace Ling {
void TextBox::setSelectionRange(int a, int b) {
    a=std::clamp(a,0,(int)text.size()); b=std::clamp(b,0,(int)text.size());
    if(selAnchor==a && caretIndex==b) return;
    selAnchor=a; caretIndex=b; resetCaretPos(b); win->refresh();
}
void TextBox::setSelectionTextColor(Color c) { selectionTextColor_=c; hasSelectionTextColor_=true; win->refresh(); }
void TextBox::setSelectionBox(float top,float height) { selectionTop_=top; selectionHeight_=std::max(0.f,height); win->refresh(); }
void TextBox::setTextRangeColor(int a,int b,Color c) {
    for(auto& r:rangeColors_) if(r.start==a && r.end==b) { r.color=c; win->refresh(); return; }
    rangeColors_.push_back({a,b,c}); win->refresh();
}
void TextBox::setLineSpacing(float v) { lineSpacing_=std::max(0.f,v); buildLayout(); win->refresh(); }
void TextBox::setTextAlignCenter(bool v) { textAlignment_=v?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING; buildLayout(); win->refresh(); }
void TextBox::setTextAlignRight(bool v) { textAlignment_=v?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING; buildLayout(); win->refresh(); }
void TextBox::setSingleLine(bool v) { singleLine_=v; buildLayout(); win->refresh(); }
void TextBox::setScrollBarVisible(bool v) { scrollBarVisible_=v; buildLayout(); win->refresh(); }
void TextBox::setHeightAndReflow(float v) { setHeight(v); win->layout(); buildLayout(); win->refresh(); }
void TextBox::fitHeightToText(float maxHeight, float minHeight) {
    buildLayout();
    const float desired = textH()/win->dpi + getPaddingTop() + getPaddingBottom();
    setHeightAndReflow(std::clamp(desired, std::max(0.f,minHeight), std::max(minHeight,maxHeight)));
}
bool TextBox::isPosOverText(POINT pos) const {
    if(!textLayout || !const_cast<TextBox*>(this)->isPosIn(pos)) return false;
    const float d=win->dpi, scale=std::max(0.001f,hitTestScale());
    auto [pl,pt,pr,pb]=const_cast<TextBox*>(this)->getPadding();
    BOOL trailing=FALSE,inside=FALSE; DWRITE_HIT_TEST_METRICS hit{};
    textLayout->HitTestPoint((pos.x-x)/scale-pl*d,(pos.y-y+ancestorScrollY())/scale-pt*d+scrollY-vCenterOffset(),&trailing,&inside,&hit);
    return inside && hit.isText;
}
}
