#include "pch.h"
#include "ButtonView.h"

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

ButtonView::ButtonView(int viewId, const CString& text)
    : m_viewId(viewId), m_text(text)
{
}

void ButtonView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    COLORREF bg = ResolveBackgroundColor();
    COLORREF bd = ResolveBorderColor();
    COLORREF tx = ResolveTextColor();

    CBrush br(bg);
    dc->FillRect(&rc, &br);
    DrawRectBorder(dc, rc, bd);

    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(tx);
    dc->DrawText(m_text, (LPRECT)&rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (oldFont) dc->SelectObject(oldFont);
}

bool ButtonView::OnMouseMove(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    const bool inside = HitTest(pt);

    if (m_tracking)
    {
        // Down 상태에서 밖으로 나가면 Hover로, 안이면 Pressed로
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

bool ButtonView::OnLButtonDown(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (!HitTest(pt)) return false;

    m_tracking = true;
    m_state = ViewState::Pressed;
    Invalidate();
    return true;
}

bool ButtonView::OnLButtonUp(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    const bool wasTracking = m_tracking;
    m_tracking = false;

    const bool inside = HitTest(pt);
    m_state = inside ? ViewState::Hover : ViewState::Normal;
    Invalidate();

    if (!wasTracking || !inside) return wasTracking;

    // 클릭 성립 → Host로 이벤트 전달
    if (m_host)
    {
        ViewEvent ev;
        ev.type = ViewEventType::Click;
        ev.viewId = m_viewId;
        ev.point = pt;
        m_host->OnViewEvent(ev);
    }
    return true;
}

COLORREF ButtonView::ResolveBackgroundColor() const
{
    const ViewTheme* t = m_theme;
    if (!IsEnabled())
        return t ? t->btnBgDisabled : RGB(45, 45, 45);

    switch (m_state)
    {
    case ViewState::Hover:   return t ? t->btnBgHover : RGB(55, 55, 55);
    case ViewState::Pressed: return t ? t->btnBgPressed : RGB(35, 35, 35);
    default:                 return t ? t->btnBgNormal : RGB(45, 45, 45);
    }
}

COLORREF ButtonView::ResolveBorderColor() const
{
    const ViewTheme* t = m_theme;
    if (!IsEnabled())
        return t ? t->btnBorderDisabled : RGB(70, 70, 70);

    switch (m_state)
    {
    case ViewState::Hover:   return t ? t->btnBorderHover : RGB(100, 100, 100);
    case ViewState::Pressed: return t ? t->btnBorderPressed : RGB(120, 120, 120);
    default:                 return t ? t->btnBorderNormal : RGB(80, 80, 80);
    }
}

COLORREF ButtonView::ResolveTextColor() const
{
    const ViewTheme* t = m_theme;
    return IsEnabled() ? (t ? t->textNormal : RGB(230, 230, 230))
        : (t ? t->textDisabled : RGB(200, 200, 200));
}
