#include "pch.h"
#include "ToggleButtonView.h"

ToggleButtonView::ToggleButtonView(int viewId, const CString& text)
    : m_viewId(viewId), m_text(text)
{
}

void ToggleButtonView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    const COLORREF bg = ResolveBgColor();
    const COLORREF bd = ResolveBorderColor();

    // Minimal button effect (bg + border)
    {
        CBrush br(bg);
        dc->FillRect(&rc, &br);

        CPen pen(PS_SOLID, 1, bd);
        CPen* oldPen = dc->SelectObject(&pen);
        CBrush* oldBrush = (CBrush*)dc->SelectStockObject(NULL_BRUSH);
        dc->Rectangle(&rc);
        if (oldBrush) dc->SelectObject(oldBrush);
        if (oldPen) dc->SelectObject(oldPen);
    }

    // Text
    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    CRect textRc = rc;
    textRc.DeflateRect(6, 0);
    if (m_state == ViewState::Pressed)
        textRc.OffsetRect(0, 1);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(ResolveTextColor());
    dc->DrawText(m_text, (LPRECT)&textRc,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (oldFont) dc->SelectObject(oldFont);
}

COLORREF ToggleButtonView::ResolveBgColor() const
{
    const ViewTheme* t = m_theme;

    if (!IsEnabled())
        return t ? t->btnBgDisabled : RGB(30, 30, 30);

    // Checked는 "선택"이므로 Hover보다 한 톤 진하게
    if (m_checked)
    {
        if (m_state == ViewState::Pressed)
            return t ? t->btnBgPressed : RGB(38, 38, 38);
        return t ? t->btnBgHover : RGB(68, 68, 68);
    }

    switch (m_state)
    {
    case ViewState::Hover:   return t ? t->btnBgHover : RGB(68, 68, 68);
    case ViewState::Pressed: return t ? t->btnBgPressed : RGB(38, 38, 38);
    default:                 return t ? t->btnBgNormal : RGB(55, 55, 55);
    }
}

COLORREF ToggleButtonView::ResolveBorderColor() const
{
    const ViewTheme* t = m_theme;

    if (!IsEnabled())
        return t ? t->btnBorderDisabled : RGB(65, 65, 65);

    // Checked일 때는 포커스 톤으로 강조
    if (m_checked)
        return t ? t->focusBorder : RGB(180, 220, 255);

    switch (m_state)
    {
    case ViewState::Hover:   return t ? t->btnBorderHover : RGB(110, 110, 110);
    case ViewState::Pressed: return t ? t->btnBorderPressed : RGB(75, 75, 75);
    default:                 return t ? t->btnBorderNormal : RGB(85, 85, 85);
    }
}

COLORREF ToggleButtonView::ResolveTextColor() const
{
    const ViewTheme* t = m_theme;

    if (!IsEnabled())
        return t ? t->textDisabled : RGB(200, 200, 200);

    if (m_checked)
        return t ? t->textEmphasis : RGB(255, 220, 120);

    switch (m_state)
    {
    case ViewState::Hover:   return t ? t->textNormal : RGB(230, 230, 230);
    case ViewState::Pressed: return t ? t->textNormal : RGB(230, 230, 230);
    default:                 return t ? t->textDim : RGB(180, 180, 180);
    }
}

bool ToggleButtonView::OnMouseMove(CPoint pt)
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

bool ToggleButtonView::OnLButtonDown(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (!HitTest(pt)) return false;

    m_tracking = true;
    m_state = ViewState::Pressed;
    Invalidate();
    return true;
}

bool ToggleButtonView::OnLButtonUp(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    const bool wasTracking = m_tracking;
    m_tracking = false;

    const bool inside = HitTest(pt);
    m_state = inside ? ViewState::Hover : ViewState::Normal;
    Invalidate();

    if (!wasTracking || !inside) return wasTracking;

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
