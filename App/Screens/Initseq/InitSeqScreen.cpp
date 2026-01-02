#include "pch.h"
#include "InitSeqScreen.h"

BEGIN_MESSAGE_MAP(CInitSeqScreen, CBaseScreenWnd)
    ON_WM_PAINT()
END_MESSAGE_MAP()

void CInitSeqScreen::OnPaint()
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
    dc.DrawText(_T("INIT SEQ"), &rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Body (placeholder)
    dc.SelectObject(oldFont);

    CFont fontBody;
    fontBody.CreatePointFont(160, _T("Segoe UI"));
    oldFont = dc.SelectObject(&fontBody);

    dc.SetTextColor(RGB(210, 210, 210));

    CString msg;
    msg = _T("This page is reserved for device initialization / sequence control.\n")
        _T("Current milestone: UI placeholder only (no control).\n\n")
        _T("Planned items:\n")
        _T("- Init sequence status\n")
        _T("- Initialization actions (Admin only)\n")
        _T("- Interlock & alarm summary\n");

    CRect rcBody = rc;
    rcBody.DeflateRect(20, 100, 20, 20);
    dc.DrawText(msg, &rcBody, DT_LEFT | DT_TOP | DT_WORDBREAK);

    dc.SelectObject(oldFont);
}
