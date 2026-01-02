#include "pch.h"
#include "GridView.h"

GridView::GridView()
{
    SetGrid(1, 1);
}

void GridView::SetGrid(int rows, int cols)
{
    if (rows < 1) rows = 1;
    if (cols < 1) cols = 1;

    m_rows = rows;
    m_cols = cols;
    m_cells.assign(m_rows * m_cols, nullptr);
    Invalidate();
}

void GridView::Clear()
{
    std::fill(m_cells.begin(), m_cells.end(), nullptr);
    Invalidate();
}

void GridView::SetChild(int r, int c, BaseView* child)
{
    if (r < 0 || r >= m_rows) return;
    if (c < 0 || c >= m_cols) return;

    m_cells[Index(r, c)] = child;
    if (child)
    {
        // Host/Theme 주입은 Bind 하나로 통일한다.
        // (BindHost/SetTheme 분리는 제거)
        child->Bind(m_host, m_theme);
    }
}

void GridView::Layout()
{
    // 균등 분할 레이아웃(실무에선 margin/padding 추가 가능)
    CRect rc = GetRect();
    const int w = rc.Width();
    const int h = rc.Height();

    const int cellW = (m_cols > 0) ? (w / m_cols) : w;
    const int cellH = (m_rows > 0) ? (h / m_rows) : h;

    for (int r = 0; r < m_rows; ++r)
    {
        for (int c = 0; c < m_cols; ++c)
        {
            BaseView* child = m_cells[Index(r, c)];
            if (!child) continue;

            CRect cell;
            cell.left = rc.left + c * cellW;
            cell.top = rc.top + r * cellH;
            cell.right = (c == m_cols - 1) ? rc.right : (cell.left + cellW);
            cell.bottom = (r == m_rows - 1) ? rc.bottom : (cell.top + cellH);

            child->SetRect(cell);
        }
    }
    Invalidate();
}

void GridView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    for (auto* v : m_cells)
    {
        if (v) v->Draw(dc);
    }
}

BaseView* GridView::HitChild(CPoint pt) const
{
    for (auto it = m_cells.rbegin(); it != m_cells.rend(); ++it)
    {
        BaseView* v = *it;
        if (v && v->HitTest(pt))
            return v;
    }
    return nullptr;
}

bool GridView::OnMouseMove(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (auto* v = HitChild(pt)) return v->OnMouseMove(pt);
    return HitTest(pt);
}

bool GridView::OnLButtonDown(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (auto* v = HitChild(pt)) return v->OnLButtonDown(pt);
    return HitTest(pt);
}

bool GridView::OnLButtonUp(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;
    if (auto* v = HitChild(pt)) return v->OnLButtonUp(pt);
    return HitTest(pt);
}
