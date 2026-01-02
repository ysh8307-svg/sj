#include "pch.h"
#include "CameraScreen.h"

BEGIN_MESSAGE_MAP(CCameraScreen, CBaseScreenWnd)
    ON_WM_PAINT()
END_MESSAGE_MAP()

void CCameraScreen::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);

    // Background
    dc.FillSolidRect(&rc, RGB(10, 10, 10));

    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(RGB(180, 220, 255));

    // ===== Font: 작게 =====
    CFont font;
    font.CreatePointFont(140, _T("Segoe UI")); // 기존보다 작게
    CFont* pOldFont = dc.SelectObject(&font);

    // ===== Text: 현재 화면 이름만 =====
    CString s = _T("    VISION");

    dc.DrawText(s, &rc, DT_LEFT | DT_TOP | DT_SINGLELINE);

    // Restore
    dc.SelectObject(pOldFont);
}
