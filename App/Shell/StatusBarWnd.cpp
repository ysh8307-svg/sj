#include "pch.h"
#include "StatusBarWnd.h"



BEGIN_MESSAGE_MAP(CStatusBarWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CStatusBarWnd::CreateBar(CWnd* pParent, UINT id)
{
    const CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)GetStockObject(NULL_BRUSH), // white flash 방지
        nullptr);

    return CreateEx(0, cls, _T("StatusBar"),
        WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), pParent, id);
}

void CStatusBarWnd::UpdateUi(const StateSnapshot& ss, const CString& lastCmdText)
{
    m_last = ss;
    m_lastCmdText = lastCmdText;
    Invalidate(FALSE);
}

BOOL CStatusBarWnd::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE; // OnPaint에서 전체를 채운다.
}

CString CStatusBarWnd::ScreenCaption(ScreenType t) const
{
    // UI 문자열은 Shell에서 해석된 텍스트를 Push 받아 사용한다.
    const wchar_t* key = nullptr;
    switch (t)
    {
    case ScreenType::Home:    key = L"SCR_MAIN";   break;
    case ScreenType::InitSeq: key = L"SCR_INIT";   break;
    case ScreenType::Servo:   key = L"SCR_MOTOR";  break;
    case ScreenType::Recipe:  key = L"SCR_RECIPE"; break;
    case ScreenType::Camera:  key = L"SCR_VISION"; break;
    default:                  key = nullptr;       break;
    }

    if (key)
    {
        const auto it = m_text.find(CString(key));
        if (it != m_text.end())
            return it->second;
    }

    // 누락 시 최소 fallback(개발 단계)
    switch (t)
    {
    case ScreenType::Home:    return _T("MAIN");
    case ScreenType::InitSeq: return _T("INIT");
    case ScreenType::Servo:   return _T("MOTOR");
    case ScreenType::Recipe:  return _T("RECIPE");
    case ScreenType::Camera:  return _T("VISION");
    default:                  return _T("");
    }
}

void CStatusBarWnd::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);

    // Theme 기반 색/폰트만 사용한다.
    const COLORREF bg = (m_theme) ? m_theme->statusBarBg : RGB(30, 30, 30);
    const COLORREF fg = (m_theme) ? m_theme->statusBarText : RGB(180, 220, 255);

    dc.FillSolidRect(&rc, bg);
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(fg);

    // 폰트는 Theme 캐시를 사용한다. (GDI 생성 금지)
    CFont* oldFont = nullptr;
    if (m_theme && m_theme->fontStatus)
        oldFont = dc.SelectObject(m_theme->fontStatus);

    const CString sLeft = ScreenCaption(m_last.activeScreen);
    const CString sRight = m_lastCmdText;

    CRect rcText = rc;
    rcText.DeflateRect((m_theme) ? m_theme->padX : 10, 6);

    dc.DrawText(sLeft, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    if (!sRight.IsEmpty())
        dc.DrawText(sRight, &rcText, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (oldFont)
        dc.SelectObject(oldFont);
}
