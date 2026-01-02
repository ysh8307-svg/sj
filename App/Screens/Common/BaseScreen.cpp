#include "pch.h"
#include "BaseScreen.h"

BOOL CBaseScreenWnd::CreateScreen(CWnd * pParent)
{
    const CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)(COLOR_WINDOW + 1),
        nullptr);

    // 중요: Screen은 처음엔 숨김 생성(WS_VISIBLE 제거)
    // 전환/표시는 ScreenManager가 단일 경로로 제어한다.
    return CreateEx(0, cls, _T("Screen"),
        WS_CHILD, CRect(0, 0, 0, 0),
        pParent, 0);
}
