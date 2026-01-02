#include "pch.h"
#include "LabelView.h"

LabelView::LabelView()
{
}

LabelView::LabelView(const CString& text)
    : m_text(text)
{
}

void LabelView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    const COLORREF tx = IsEnabled()
        ? (m_theme ? m_theme->textNormal : RGB(230, 230, 230))
        : (m_theme ? m_theme->textDisabled : RGB(200, 200, 200));

    dc->SetTextColor(tx);
    dc->DrawText(m_text, (LPRECT)&rc, m_format);

    if (oldFont) dc->SelectObject(oldFont);
}
