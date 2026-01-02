#include "pch.h"
#include "ListView.h"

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

ListView::ListView()
{
}

ListView::~ListView()
{
}

void ListView::SetColumns(const std::vector<Column>& cols)
{
    m_cols = cols;
    Invalidate();
}

void ListView::SetRows(const std::vector<Row>& rows)
{
    m_rows = rows;
    Invalidate();
}

void ListView::ClearRows()
{
    m_rows.clear();
    Invalidate();
}

void ListView::AddRow(const Row& row)
{
    m_rows.push_back(row);
    Invalidate();
}

void ListView::SetHeaderHeight(int h)
{
    if (h < 0) h = 0;
    m_headerH = h;
    Invalidate();
}

void ListView::SetRowHeight(int h)
{
    if (h < 1) h = 1;
    m_rowH = h;
    Invalidate();
}

void ListView::Draw(CDC* dc)
{
    if (!IsVisible())
        return;

    const CRect rc = GetRect();

    const ViewTheme* t = m_theme;
    const COLORREF bg = t ? t->panelBg : RGB(45, 45, 45);
    const COLORREF bd = t ? t->border : RGB(70, 70, 70);

    CBrush br(bg);
    dc->FillRect(&rc, &br);
    DrawRectBorder(dc, rc, bd);

    // 헤더/로우 영역 분할
    CRect rcHeader = rc;
    rcHeader.bottom = min(rcHeader.top + m_headerH, rc.bottom);

    CRect rcRows = rc;
    rcRows.top = rcHeader.bottom;

    if (m_headerH > 0)
        DrawHeader(dc, rcHeader);

    DrawRows(dc, rcRows);
}

void ListView::BuildColumnRects(const CRect& rc, std::vector<CRect>& out) const
{
    out.clear();
    if (m_cols.empty())
        return;

    // 고정폭 합 + auto(-1) 개수
    int fixedSum = 0;
    int autoCount = 0;
    for (const auto& c : m_cols)
    {
        if (c.width < 0) autoCount++;
        else fixedSum += c.width;
    }

    const int totalW = max(0, rc.Width());
    int remain = max(0, totalW - fixedSum);
    int autoW = (autoCount > 0) ? (remain / autoCount) : 0;

    int x = rc.left;
    for (const auto& c : m_cols)
    {
        const int w = (c.width < 0) ? autoW : c.width;
        CRect cell(x, rc.top, min(x + w, rc.right), rc.bottom);
        out.push_back(cell);
        x += w;
        if (x >= rc.right) break;
    }
}

void ListView::DrawHeader(CDC* dc, const CRect& rcHeader)
{
    const ViewTheme* t = m_theme;
    const COLORREF bd = t ? t->border : RGB(70, 70, 70);
    const COLORREF tx = t ? t->textNormal : RGB(230, 230, 230);
    const COLORREF bg = t ? t->btnBgNormal : RGB(45, 45, 45); // 헤더는 버튼 톤 재사용

    CBrush br(bg);
    dc->FillRect(&rcHeader, &br);
    DrawRectBorder(dc, rcHeader, bd);

    std::vector<CRect> colRc;
    BuildColumnRects(rcHeader, colRc);

    CFont* oldFont = nullptr;
    if (t && t->fontNormal)
        oldFont = dc->SelectObject(t->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(tx);

    for (size_t i = 0; i < colRc.size() && i < m_cols.size(); ++i)
    {
        CRect rcCell = colRc[i];
        rcCell.DeflateRect(8, 0);

        const UINT align = (m_cols[i].align == DT_CENTER) ? DT_CENTER :
            (m_cols[i].align == DT_RIGHT) ? DT_RIGHT : DT_LEFT;

        dc->DrawText(m_cols[i].title, (LPRECT)&rcCell,
            align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        // 컬럼 구분선
        const int x = colRc[i].right - 1;
        dc->MoveTo(x, rcHeader.top + 2);
        dc->LineTo(x, rcHeader.bottom - 2);
    }

    if (oldFont) dc->SelectObject(oldFont);
}

void ListView::DrawRows(CDC* dc, const CRect& rcRows)
{
    if (rcRows.Height() <= 0)
        return;

    const ViewTheme* t = m_theme;
    const COLORREF bd = t ? t->border : RGB(70, 70, 70);
    const COLORREF tx = t ? t->textNormal : RGB(230, 230, 230);
    const COLORREF rowBg0 = t ? t->panelBg : RGB(45, 45, 45);
    const COLORREF rowBg1 = t ? t->btnBgPressed : RGB(35, 35, 35); // 교차행 톤

    std::vector<CRect> colRc;
    // 행마다 동일한 컬럼 폭 사용
    CRect rcAnyRow = rcRows;
    rcAnyRow.bottom = min(rcAnyRow.top + m_rowH, rcRows.bottom);
    BuildColumnRects(rcAnyRow, colRc);

    CFont* oldFont = nullptr;
    if (t && t->fontNormal)
        oldFont = dc->SelectObject(t->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(tx);

    int y = rcRows.top;
    for (size_t r = 0; r < m_rows.size(); ++r)
    {
        if (y >= rcRows.bottom)
            break;

        CRect rcRow(rcRows.left, y, rcRows.right, min(y + m_rowH, rcRows.bottom));

        // 교차 배경
        CBrush br((r % 2) ? rowBg1 : rowBg0);
        dc->FillRect(&rcRow, &br);

        // 하단 구분선
        dc->MoveTo(rcRow.left, rcRow.bottom - 1);
        dc->LineTo(rcRow.right, rcRow.bottom - 1);

        // 셀 텍스트
        for (size_t c = 0; c < colRc.size() && c < m_cols.size(); ++c)
        {
            CRect rcCell = colRc[c];
            rcCell.top = rcRow.top;
            rcCell.bottom = rcRow.bottom;
            rcCell.DeflateRect(8, 0);

            CString text;
            if (c < m_rows[r].cells.size())
                text = m_rows[r].cells[c];

            const UINT align = (m_cols[c].align == DT_CENTER) ? DT_CENTER :
                (m_cols[c].align == DT_RIGHT) ? DT_RIGHT : DT_LEFT;

            dc->DrawText(text, (LPRECT)&rcCell,
                align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            // 컬럼 구분선
            const int x = colRc[c].right - 1;
            dc->MoveTo(x, rcRow.top + 2);
            dc->LineTo(x, rcRow.bottom - 2);
        }

        y += m_rowH;
    }

    // 외곽선(이미 Draw에서 테두리 있음) + 행영역 경계선 강화
    DrawRectBorder(dc, rcRows, bd);

    if (oldFont) dc->SelectObject(oldFont);
}
