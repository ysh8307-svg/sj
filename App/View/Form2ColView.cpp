#include "pch.h"
#include "Form2ColView.h"
#include "ViewTheme.h"

Form2ColView::Form2ColView()
{
}

void Form2ColView::SetRows(const std::vector<Row>& rows)
{
    m_rows = rows;
    Invalidate();
}

void Form2ColView::ClearRows()
{
    m_rows.clear();
    Invalidate();
}

void Form2ColView::SetValue(int index, const CString& value)
{
    if (index < 0 || index >= (int)m_rows.size())
        return;

    m_rows[index].value = value;
    Invalidate();
}

void Form2ColView::Draw(CDC* dc)
{
    if (!dc || !m_theme)
        return;

    CRect rc = m_rc;
    dc->FillSolidRect(rc, m_theme->panelBg);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(m_theme->textNormal);

    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontBody)
    {
        oldFont = dc->SelectObject(m_theme->fontBody);
    }

    int y = rc.top + 6;

    for (const auto& r : m_rows)
    {
        if (y + m_rowH > rc.bottom)
            break;

        // label
        CRect rcLabel(rc.left + 8, y, rc.left + m_labelW, y + m_rowH);
        dc->DrawText(r.label, rcLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // value
        CRect rcValue(rc.left + m_labelW + 8, y, rc.right - 8, y + m_rowH);
        dc->DrawText(r.value, rcValue, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        y += m_rowH;
    }
    if (oldFont)
        { 
        dc->SelectObject(oldFont);
        }
}
