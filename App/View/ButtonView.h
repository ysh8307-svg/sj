#pragma once
/*
    ButtonView.h
    - 일반 사각 버튼(View)
    - Hover/Pressed 상태와 Click 이벤트만 처리
*/

#include "BaseView.h"
#include "ViewEvent.h"

class ButtonView : public BaseView
{
public:
    ButtonView(int viewId, const CString& text);

    void SetText(const CString& text) { m_text = text; Invalidate(); }
    const CString& GetText() const { return m_text; }

    void Draw(CDC* dc) override;

    bool OnMouseMove(CPoint pt) override;
    bool OnLButtonDown(CPoint pt) override;
    bool OnLButtonUp(CPoint pt) override;

private:
    COLORREF ResolveBackgroundColor() const;
    COLORREF ResolveBorderColor() const;
    COLORREF ResolveTextColor() const;

private:
    int     m_viewId = 0;
    CString m_text;

    bool    m_tracking = false; // Down~Up 추적
};
