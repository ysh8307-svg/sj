#include "pch.h"
#include "ContentHostWnd.h"
#include "App/Infra/Logger.h"

BEGIN_MESSAGE_MAP(CContentHostWnd, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

BOOL CContentHostWnd::CreateHost(CWnd* pParent, UINT id)
{

    const CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)GetStockObject(NULL_BRUSH),
        nullptr);

    return CreateEx(0, cls, _T("ContentHost"), WS_CHILD | WS_VISIBLE,
        CRect(0, 0, 0, 0), pParent, id);
}

BOOL CContentHostWnd::OnEraseBkgnd(CDC*)
{

    return TRUE;
}

void CContentHostWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    dc.FillSolidRect(&rc, RGB(24, 24, 24));
}

void CContentHostWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
    ForwardMouse(WM_LBUTTONDOWN, nFlags, point);
}

void CContentHostWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
    ForwardMouse(WM_LBUTTONUP, nFlags, point);
}

void CContentHostWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    ForwardMouse(WM_MOUSEMOVE, nFlags, point);
}

void CContentHostWnd::ForwardMouse(UINT msg, UINT nFlags, CPoint point)
{
    // ContentHost는 현재 표시 중인 Screen(자식창 1개)에만 입력을 전달한다.
    CWnd* pChild = GetWindow(GW_CHILD);
    if (!pChild || !::IsWindow(pChild->GetSafeHwnd()))
        return;

    // Host 좌표 -> Screen 좌표
    CPoint pt = point;
    ClientToScreen(&pt);
    pChild->ScreenToClient(&pt);

    if (msg == WM_LBUTTONDOWN)
    {
        pChild->SetFocus();
        SetCapture();
    }
    else if (msg == WM_LBUTTONUP)
    {
        if (GetCapture() == this) ReleaseCapture();
    }

    pChild->SendMessage(msg, nFlags, MAKELPARAM(pt.x, pt.y));
}

