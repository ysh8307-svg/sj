#include "pch.h"
#include "SignalCardView.h"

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

SignalCardView::SignalCardView()
{
}

void SignalCardView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    const COLORREF bg = m_theme ? m_theme->panelBg : RGB(45, 45, 45);
    const COLORREF bd = m_theme ? m_theme->border : RGB(70, 70, 70);

    const COLORREF tx = IsEnabled()
        ? (m_theme ? m_theme->textNormal : RGB(230, 230, 230))
        : (m_theme ? m_theme->textDisabled : RGB(200, 200, 200));

    // Stripe color policy
    COLORREF stripe = bd; // default(off)
    if (IsEnabled())
    {
        switch (m_state)
        {
        case State::On:
            stripe = (m_theme ? m_theme->okColor : RGB(0, 200, 0));
            break;
        case State::Alarm:
            stripe = (m_theme ? m_theme->ngColor : RGB(200, 40, 40));
            break;
        case State::Off:
        default:
            stripe = bd;
            break;
        }
    }

    // Background
    CBrush br(bg);
    dc->FillRect(&rc, &br);
    DrawRectBorder(dc, rc, bd);

    // Stripe
    if (m_stripeW > 0)
    {
        CRect rcStripe = rc;
        rcStripe.right = min(rcStripe.left + m_stripeW, rcStripe.right);
        CBrush brS(stripe);
        dc->FillRect(&rcStripe, &brS);
    }

    // Text row
    CRect rcText = rc;
    rcText.DeflateRect(10, 6);
    rcText.left += (m_stripeW > 0 ? m_stripeW : 0);
    rcText.bottom = rcText.top + 18;

    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(tx);

    // Left: title
    CRect rcTitle = rcText;
    // Right: value
    CRect rcValue = rcText;

    // Reserve right area for value (fixed width)
    const int valueW = 90;
    rcTitle.right = max(rcTitle.left, rcText.right - valueW);
    rcValue.left = rcTitle.right;

    dc->DrawText(m_title, (LPRECT)&rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    dc->DrawText(m_valueText, (LPRECT)&rcValue, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (oldFont) dc->SelectObject(oldFont);
}
