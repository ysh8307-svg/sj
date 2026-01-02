#include "pch.h"
#include "CardView.h"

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

CardView::CardView()
{
}

void CardView::ClearChildren()
{
    m_children.clear();
    Invalidate();
}

void CardView::AddChild(BaseView* child)
{
    if (!child) return;
    m_children.push_back(child);

    // Child에도 동일 Host/Theme 주입(컨테이너 패턴)
    // 기존: BindHost + SetTheme 분리 → 누락/순서 문제 발생
    // 변경: Bind로 통합(Host/Theme는 항상 같이 주입)
    child->Bind(m_host, m_theme);

    Invalidate();
}

CRect CardView::GetContentRect() const
{
    CRect rc = GetRect();
    rc.DeflateRect(10, 10);

    // Title 높이(고정)
    rc.top += 22;
    return rc;
}

void CardView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    const COLORREF bg = m_theme ? m_theme->panelBg : RGB(45, 45, 45);
    const COLORREF bd = m_theme ? m_theme->border : RGB(70, 70, 70);
    const COLORREF tx = IsEnabled()
        ? (m_theme ? m_theme->textNormal : RGB(230, 230, 230))
        : (m_theme ? m_theme->textDisabled : RGB(200, 200, 200));

    CBrush br(bg);
    dc->FillRect(&rc, &br);
    DrawRectBorder(dc, rc, bd);

    // Title
    CRect rcTitle = rc;
    rcTitle.DeflateRect(10, 6);
    rcTitle.bottom = rcTitle.top + 18;

    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontNormal)
        oldFont = dc->SelectObject(m_theme->fontNormal);

    dc->SetBkMode(TRANSPARENT);
    dc->SetTextColor(tx);
    dc->DrawText(m_title, (LPRECT)&rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // Children draw는 Screen WM_PAINT에서 "일괄 호출"하는 편이 더 단순하므로
    // CardView는 여기서 강제 호출하지 않는다.
    // (다만 카드 단독 사용 시 필요하면 아래 루프를 사용해도 된다.)
    for (auto* v : m_children)
    {
        if (v) v->Draw(dc);
    }

    if (oldFont) dc->SelectObject(oldFont);
}

static BaseView* HitChild(const std::vector<BaseView*>& ch, CPoint pt)
{
    for (auto it = ch.rbegin(); it != ch.rend(); ++it) // 위에 그린게 우선
    {
        BaseView* v = *it;
        if (v && v->HitTest(pt))
            return v;
    }
    return nullptr;
}

bool CardView::OnMouseMove(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    if (auto* child = HitChild(m_children, pt))
        return child->OnMouseMove(pt);

    return HitTest(pt);
}

bool CardView::OnLButtonDown(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    if (auto* child = HitChild(m_children, pt))
        return child->OnLButtonDown(pt);

    return HitTest(pt);
}

bool CardView::OnLButtonUp(CPoint pt)
{
    if (!IsVisible() || !IsEnabled()) return false;

    if (auto* child = HitChild(m_children, pt))
        return child->OnLButtonUp(pt);

    return HitTest(pt);
}
