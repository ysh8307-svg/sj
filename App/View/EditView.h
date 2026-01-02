#pragma once
/*
    EditView.h
    - 숫자 입력 전용 View
    - 포커스/편집 버퍼/단위 표시만 담당
    - 로직/제어는 Host가 ViewEvent를 받아 처리
*/

#include "BaseView.h"
#include "ViewEvent.h"

class EditView : public BaseView
{
public:
    EditView(int viewId);

    void SetValue(double v);
    double GetValue() const { return m_value; }

    void SetRange(double minV, double maxV);
    void SetAllowFloat(bool allow);
    void SetUnit(const CString& unit);

    void SetFocus(bool focus);
    bool HasFocus() const { return m_hasFocus; }

    bool IsEditing() const { return m_editing; }

public:
    void Draw(CDC* dc) override;

    bool OnMouseMove(CPoint pt) override;
    bool OnLButtonDown(CPoint pt) override;
    bool OnLButtonUp(CPoint pt) override;

    bool OnChar(UINT ch) override;
    bool OnKeyDown(UINT vk) override;

private:
    void BeginEdit();
    void CommitEdit();
    void CancelEdit();

    void SyncTextFromValue();
    bool TryParseText(double& out) const;
    void Clamp(double& v) const;

    bool CanAppendChar(wchar_t ch) const;
    void FireEvent(ViewEventType type, CPoint pt = CPoint(0, 0), double v = 0.0);

private:
    int     m_viewId = 0;

    double  m_value = 0.0;
    double  m_minV = -1.0e100;
    double  m_maxV = 1.0e100;

    bool    m_allowFloat = true;
    CString m_unit;

    bool    m_hasFocus = false;
    bool    m_editing = false;
    bool    m_tracking = false;

    CString m_text;
    double  m_beforeEditValue = 0.0;
};
