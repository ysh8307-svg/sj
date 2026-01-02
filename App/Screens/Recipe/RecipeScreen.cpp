#include "pch.h"
#include "RecipeScreen.h"

// ============================================================================
// Input verification button (standalone, no dependency on Servo view framework)
// ============================================================================
static void DrawTestButton(CDC& dc, const CRect& rc, const CString& text, bool hover, bool down)
{
    const COLORREF bgNormal = RGB(45, 45, 45);
    const COLORREF bgHover = RGB(60, 60, 60);
    const COLORREF bgDown = RGB(30, 30, 30);
    const COLORREF bd = RGB(90, 90, 90);

    const COLORREF bg = down ? bgDown : (hover ? bgHover : bgNormal);
    dc.FillSolidRect(&rc, bg);

    CPen pen(PS_SOLID, 2, bd);
    CPen* oldPen = dc.SelectObject(&pen);
    CBrush* oldBrush = (CBrush*)dc.SelectStockObject(NULL_BRUSH);
    dc.RoundRect(&rc, CPoint(8, 8));
    dc.SelectObject(oldBrush);
    dc.SelectObject(oldPen);

    CFont font;
    font.CreatePointFont(140, _T("Segoe UI"));
    CFont* oldFont = dc.SelectObject(&font);

    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(RGB(235, 235, 235));

    CRect rt = rc;
    if (down)
        rt.OffsetRect(1, 1); // slight 3D pressed feel

    dc.DrawText(text, &rt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    dc.SelectObject(oldFont);
}

BEGIN_MESSAGE_MAP(CRecipeScreen, CBaseScreenWnd)
    ON_WM_PAINT()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
END_MESSAGE_MAP()

void CRecipeScreen::OnPaint()
{
    CPaintDC dc(this);
    CRect rc; GetClientRect(&rc);
    dc.FillSolidRect(&rc, RGB(18, 18, 22));

    dc.SetBkMode(TRANSPARENT);

    // Title
    CFont fontTitle;
    fontTitle.CreatePointFont(240, _T("Segoe UI"));
    CFont* oldFont = dc.SelectObject(&fontTitle);

    dc.SetTextColor(RGB(230, 230, 230));

    CRect rcTitle = rc;
    rcTitle.DeflateRect(20, 20);
    rcTitle.bottom = rcTitle.top + 60;
    dc.DrawText(_T("RECIPE"), &rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    dc.SelectObject(oldFont);

    // Body (placeholder)
    CFont fontBody;
    fontBody.CreatePointFont(160, _T("Segoe UI"));
    oldFont = dc.SelectObject(&fontBody);

    dc.SetTextColor(RGB(210, 210, 210));

    CString msg;
    msg = _T("Recipe management page (List + Edit) (placeholder).\n")
        _T("Current milestone: UI placeholder only (no data persistence).\n\n")
        _T("Planned items:\n")
        _T("- Recipe list & search\n")
        _T("- Recipe editor\n")
        _T("- Summary for MAIN screen\n")
        _T("- Admin-only access + Stop-only access\n");

    CRect rcBody = rc;
    rcBody.DeflateRect(20, 100, 20, 20);
    dc.DrawText(msg, &rcBody, DT_LEFT | DT_TOP | DT_WORDBREAK);

    dc.SelectObject(oldFont);

    // --- Test button layout (top-right) ---
    // Define button rect in client coordinates every paint so it tracks resize.
    m_btnRc = rc;
    m_btnRc.DeflateRect(20, 20);
    m_btnRc.left = m_btnRc.right - 220;
    m_btnRc.top = rcTitle.top;
    m_btnRc.bottom = m_btnRc.top + 44;

    CString btnText;
    btnText.Format(_T("TEST CLICK (%d)"), m_clickCount);
    DrawTestButton(dc, m_btnRc, btnText, m_btnHover, m_btnDown);
}

void CRecipeScreen::OnMouseMove(UINT nFlags, CPoint point)
{
    const bool hoverNow = m_btnRc.PtInRect(point) ? true : false;
    if (hoverNow != m_btnHover)
    {
        m_btnHover = hoverNow;
        Invalidate(FALSE);
    }
    CWnd::OnMouseMove(nFlags, point);
}

void CRecipeScreen::OnLButtonDown(UINT nFlags, CPoint point)
{
    if (m_btnRc.PtInRect(point))
    {
        m_btnDown = true;
        SetCapture();
        Invalidate(FALSE);
        return;
    }
    CWnd::OnLButtonDown(nFlags, point);
}

void CRecipeScreen::OnLButtonUp(UINT nFlags, CPoint point)
{
    const bool wasDown = m_btnDown;
    if (GetCapture() == this)
        ReleaseCapture();

    m_btnDown = false;

    if (wasDown)
    {
        if (m_btnRc.PtInRect(point))
        {
            ++m_clickCount;
        }
        Invalidate(FALSE);
        return;
    }

    CWnd::OnLButtonUp(nFlags, point);
}
