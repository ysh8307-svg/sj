#pragma once
/*
    TextButtonView.h
    - "텍스트만" 강조되는 버튼 (TopBar 스타일)
    - 배경을 최소화하고 텍스트 색으로 상태를 표현
*/

#include "BaseView.h"
#include "ViewEvent.h"

class TextButtonView : public BaseView
{
public:
    TextButtonView(int viewId, const CString& text);

    void SetText(const CString& text) { m_text = text; Invalidate(); }
    const CString& GetText() const { return m_text; }

    void Draw(CDC* dc) override;

    bool OnMouseMove(CPoint pt) override;
    bool OnLButtonDown(CPoint pt) override;
    bool OnLButtonUp(CPoint pt) override;

private:
    COLORREF ResolveBgColor() const;
    COLORREF ResolveBorderColor() const;
    COLORREF ResolveTextColor() const;

private:
    int     m_viewId = 0;
    CString m_text;
    bool    m_tracking = false;
};
