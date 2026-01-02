#include "pch.h"
#include "EditView.h"
#include <cwctype>   // iswdigit
#include <cstdlib>   // wcstod

static void DrawRectBorder(CDC* dc, const CRect& rc, COLORREF color)
{
    CPen pen(PS_SOLID, 1, color);
    CPen* old = dc->SelectObject(&pen);
    dc->MoveTo(rc.left, rc.top);
    dc->LineTo(rc.right - 1, rc.top);
    dc->LineTo(rc.right - 1, rc.bottom - 1);
    dc->LineTo(rc.left, rc.bottom - 1);
    dc->LineTo(rc.left, rc.top);
    dc->SelectObject(old);
}

EditView::EditView(int viewId)
    : m_viewId(viewId)
{
    SyncTextFromValue();
}

void EditView::SetValue(double v)
{
    Clamp(v);
    m_value = v;

    if (!m_editing)
        SyncTextFromValue();

    Invalidate();
}

void EditView::SetRange(double minV, double maxV)
{
    m_minV = minV;
    m_maxV = maxV;

    double v = m_value;
    Clamp(v);
    if (v != m_value)
        SetValue(v);
}

void EditView::SetAllowFloat(bool allow)
{
    m_allowFloat = allow;

    // 모드가 바뀌면 표시 문자열을 재생성
    if (!m_editing)
        SyncTextFromValue();

    Invalidate();
}

void EditView::SetUnit(const CString& unit)
{
    m_unit = unit;
    Invalidate();
}

void EditView::SetFocus(bool focus)
{
    if (m_hasFocus == focus)
        return;

    m_hasFocus = focus;

    if (m_hasFocus)
    {
        BeginEdit();
        FireEvent(ViewEventType::FocusGained);
    }
    else
    {
        // 정책: 포커스가 빠지면 확정
        if (m_editing)
            CommitEdit();

        FireEvent(ViewEventType::FocusLost);
    }

    Invalidate();
}

void EditView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    // 테마 기본값
    COLORREF bg = m_theme ? m_theme->editBg : RGB(35, 35, 35);
    COLORREF bd = m_theme ? m_theme->editBorder : RGB(70, 70, 70);
    COLORREF tx = m_theme ? m_theme->editText : RGB(235, 235, 235);
    COLORREF unitTx = m_theme ? m_theme->editUnitText : RGB(180, 180, 180);
    COLORREF focusBd = m_theme ? m_theme->focusBorder : RGB(180, 220, 255);

    if (!IsEnabled())
        tx = m_theme ? m_theme->textDisabled : RGB(200, 200, 200);

    // 배경/테두리
    CBrush br(bg);
    dc->FillRect(&rc, &br);

    const COLORREF borderToUse = (m_hasFocus && IsEnabled()) ? focusBd : bd;
    DrawRectBorder(dc, rc, borderToUse);

    // 폰트
    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    dc->SetBkMode(TRANSPARENT);

    // 내부 패딩
    CRect rcInner = rc;
    rcInner.DeflateRect(8, 2);

    // 단위 영역(오른쪽)
    CRect rcUnit = rcInner;
    if (!m_unit.IsEmpty())
    {
        rcUnit.left = rcInner.right - 60;
        if (rcUnit.left < rcInner.left + 20)
            rcUnit.left = rcInner.left + 20;
    }
    else
    {
        rcUnit.left = rcInner.right;
    }

    CRect rcText = rcInner;
    rcText.right = rcUnit.left - 6;

    // 값 표시
    dc->SetTextColor(tx);
    dc->DrawText(m_text, (LPRECT)&rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // 단위 표시
    if (!m_unit.IsEmpty())
    {
        dc->SetTextColor(unitTx);
        dc->DrawText(m_unit, (LPRECT)&rcUnit, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (oldFont) dc->SelectObject(oldFont);
}

bool EditView::OnMouseMove(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    const bool inside = HitTest(pt);

    if (m_tracking)
    {
        m_state = inside ? ViewState::Pressed : ViewState::Hover;
        Invalidate();
        return true;
    }

    if (inside)
    {
        if (m_state != ViewState::Hover)
        {
            m_state = ViewState::Hover;
            Invalidate();
        }
        return true;
    }

    if (m_state != ViewState::Normal)
    {
        m_state = ViewState::Normal;
        Invalidate();
    }
    return false;
}

bool EditView::OnLButtonDown(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (!HitTest(pt)) return false;

    // 포커스 요청: Host가 실제 포커스 전환을 수행해야 한다.
    FireEvent(ViewEventType::FocusGained, pt);

    m_tracking = true;
    m_state = ViewState::Pressed;
    Invalidate();
    return true;
}

bool EditView::OnLButtonUp(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    m_tracking = false;

    const bool inside = HitTest(pt);
    m_state = inside ? ViewState::Hover : ViewState::Normal;
    Invalidate();

    return inside;
}

bool EditView::OnChar(UINT ch)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (!m_hasFocus) return false;

    if (ch == 13) { CommitEdit(); return true; }  // Enter
    if (ch == 27) { CancelEdit(); return true; }  // ESC

    if (ch == 8) // Backspace
    {
        if (!m_text.IsEmpty())
        {
            m_text.Delete(m_text.GetLength() - 1, 1);
            Invalidate();

            double v;
            if (TryParseText(v))
            {
                Clamp(v);
                FireEvent(ViewEventType::ValueChanging, CPoint(0, 0), v);
            }
        }
        return true;
    }

    const wchar_t wch = (wchar_t)ch;
    if (!CanAppendChar(wch))
        return true;

    m_text.AppendChar(wch);
    Invalidate();

    double v;
    if (TryParseText(v))
    {
        Clamp(v);
        FireEvent(ViewEventType::ValueChanging, CPoint(0, 0), v);
    }
    return true;
}

bool EditView::OnKeyDown(UINT vk)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (!m_hasFocus) return false;

    if (vk == VK_RETURN) { CommitEdit(); return true; }
    if (vk == VK_ESCAPE) { CancelEdit(); return true; }
    return false;
}

void EditView::BeginEdit()
{
    if (m_editing)
        return;

    m_editing = true;
    m_beforeEditValue = m_value;
    SyncTextFromValue();
}

void EditView::CommitEdit()
{
    if (!m_editing)
        return;

    double v;
    if (TryParseText(v))
    {
        Clamp(v);
        m_value = v;
        SyncTextFromValue();
        FireEvent(ViewEventType::ValueCommitted, CPoint(0, 0), m_value);
    }
    else
    {
        // 파싱 실패 → 롤백
        m_value = m_beforeEditValue;
        SyncTextFromValue();
        FireEvent(ViewEventType::EditCanceled);
    }

    m_editing = false;
    Invalidate();
}

void EditView::CancelEdit()
{
    if (!m_editing)
        return;

    m_value = m_beforeEditValue;
    SyncTextFromValue();
    m_editing = false;
    Invalidate();

    FireEvent(ViewEventType::EditCanceled);
}

void EditView::SyncTextFromValue()
{
    if (!m_allowFloat)
    {
        const int iv = (int)(m_value >= 0 ? (m_value + 0.5) : (m_value - 0.5));
        m_text.Format(L"%d", iv);
        return;
    }

    CString tmp;
    tmp.Format(L"%.3f", m_value);

    // 뒤 0 제거
    while (tmp.GetLength() > 0 && tmp[tmp.GetLength() - 1] == L'0')
        tmp.Delete(tmp.GetLength() - 1, 1);
    if (tmp.GetLength() > 0 && tmp[tmp.GetLength() - 1] == L'.')
        tmp.Delete(tmp.GetLength() - 1, 1);

    m_text = tmp;
}

bool EditView::TryParseText(double& out) const
{
    if (m_text.IsEmpty())
        return false;

    const wchar_t* s = m_text.GetString();
    wchar_t* end = nullptr;

    const double v = wcstod(s, &end);
    if (end == s) return false;

    while (*end == L' ' || *end == L'\t') ++end;
    if (*end != 0) return false;

    out = v;
    return true;
}

void EditView::Clamp(double& v) const
{
    if (v < m_minV) v = m_minV;
    if (v > m_maxV) v = m_maxV;

    if (!m_allowFloat)
        v = (v >= 0) ? (double)((int)(v + 0.5)) : (double)((int)(v - 0.5));
}

bool EditView::CanAppendChar(wchar_t ch) const
{
    if (iswdigit(ch)) return true;

    if (ch == L'-')
        return m_text.IsEmpty();

    if (ch == L'.')
    {
        if (!m_allowFloat) return false;
        return (m_text.Find(L'.') < 0);
    }

    return false;
}

void EditView::FireEvent(ViewEventType type, CPoint pt, double v)
{
    if (!m_host) return;

    ViewEvent ev;
    ev.type = type;
    ev.viewId = m_viewId;
    ev.point = pt;
    ev.value = v;
    m_host->OnViewEvent(ev);
}
