#pragma once
/*
    App/View/ToggleButtonView.h

    [역할]
    - 탭/토글 선택 UI에 사용하는 버튼 View
    - Checked 상태를 표시할 수 있다.

    [산업/유지보수 원칙]
    - View는 표시(UI)만 담당하고 제어/정책 판단 금지.
    - 입력 이벤트는 ViewHost로 전달한다.
*/

#include "BaseView.h"
#include "ViewEvent.h"

class ToggleButtonView : public BaseView
{
public:
    ToggleButtonView(int viewId, const CString& text);

    void SetText(const CString& text) { m_text = text; Invalidate(); }
    const CString& GetText() const { return m_text; }

    void SetChecked(bool checked) { m_checked = checked; Invalidate(); }
    bool IsChecked() const { return m_checked; }

    // BaseView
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
    bool    m_checked = false;
    bool    m_tracking = false;
};
