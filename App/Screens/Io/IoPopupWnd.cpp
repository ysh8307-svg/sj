#include "pch.h"
#include "IoPopupWnd.h"

namespace
{
    constexpr UINT IDC_BT_CLOSE = 71001;
}

BEGIN_MESSAGE_MAP(CIoPopupWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDC_BT_CLOSE, &CIoPopupWnd::OnBnClickedClose)
END_MESSAGE_MAP()

CIoPopupWnd::CIoPopupWnd() = default;

void CIoPopupWnd::BindTheme(const ViewTheme* theme)
{
    m_theme = theme;
    Invalidate(FALSE);
}

CString CIoPopupWnd::T(TextKey k) const
{
    if (!m_services)
        return CString(_T(""));
    return CString(m_services->GetText(TextKeyName(k)).c_str());
}

BOOL CIoPopupWnd::CreatePopup(CWnd* pParent, IAppServices* services)
{
    m_services = services;

    // 중앙 배치용 기본 크기
    CRect rc(200, 140, 1040, 820);

    // 요구사항: 캡션/타이틀/X 제거
    DWORD style = WS_POPUP | WS_BORDER;
    DWORD exStyle = WS_EX_DLGMODALFRAME;

    CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)GetStockObject(NULL_BRUSH),
        nullptr);

    if (!CreateEx(exStyle, cls, _T("IoPopup"), style, rc, pParent, 0))
        return FALSE;

    EnsureControls();
    LayoutControls();
    ShowWindow(SW_HIDE);
    return TRUE;
}

void CIoPopupWnd::EnsureControls()
{
    if (m_created)
        return;

    // 타이틀
    m_lbTitle.Create(_T(""), WS_CHILD | WS_VISIBLE, CRect(0, 0, 10, 10), this, 0);
    if (m_theme && m_theme->fontTitle)
        m_lbTitle.SetFont(m_theme->fontTitle);

    // 본문(베이스 안내)
    m_lbBody.Create(_T(""), WS_CHILD | WS_VISIBLE, CRect(0, 0, 10, 10), this, 0);
    if (m_theme && m_theme->fontBody)
        m_lbBody.SetFont(m_theme->fontBody);

    // 닫기
    m_btClose.Create(_T(""), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, CRect(0, 0, 10, 10), this, IDC_BT_CLOSE);
    if (m_theme && m_theme->fontBody)
        m_btClose.SetFont(m_theme->fontBody);

    m_created = true;
}

void CIoPopupWnd::LayoutControls()
{
    if (!m_created)
        return;

    CRect rc; GetClientRect(&rc);

    const int pad = (m_theme ? m_theme->padX : 16);
    const int titleH = (m_theme ? m_theme->titleBarH : 34);
    const int btnW = 120;
    const int btnH = (m_theme ? m_theme->btnH : 28);

    CRect rcTitle(rc.left + pad, rc.top + pad, rc.right - pad, rc.top + pad + titleH);
    m_lbTitle.MoveWindow(&rcTitle);

    CRect rcBody(rc.left + pad, rcTitle.bottom + 10, rc.right - pad, rc.bottom - pad - btnH - 10);
    m_lbBody.MoveWindow(&rcBody);

    CRect rcClose(rc.right - pad - btnW, rc.bottom - pad - btnH, rc.right - pad, rc.bottom - pad);
    m_btClose.MoveWindow(&rcClose);

    // 텍스트 갱신(레이아웃 시점에 1회)
    m_lbTitle.SetWindowText(T(TextKey::TITLE_IO_MONITOR));
    m_lbBody.SetWindowText(T(TextKey::TXT_COMMON_MSG_NOT_IMPLEMENTED));
    m_btClose.SetWindowText(T(TextKey::TXT_COMMON_CLOSE));
}

void CIoPopupWnd::ShowPopup()
{
    if (GetSafeHwnd() == nullptr)
        return;
    ShowWindow(SW_SHOWNORMAL);
    BringWindowToTop();
}

void CIoPopupWnd::HidePopup()
{
    if (GetSafeHwnd() == nullptr)
        return;
    ShowWindow(SW_HIDE);
}

bool CIoPopupWnd::IsShown() const
{
    return (GetSafeHwnd() != nullptr) && (IsWindowVisible() != FALSE);
}

void CIoPopupWnd::OnBnClickedClose()
{
    HidePopup();
}

void CIoPopupWnd::OnClose()
{
    HidePopup();
}

void CIoPopupWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0) return;
    if (!m_created) return;
    LayoutControls();
    Invalidate(FALSE);
}

BOOL CIoPopupWnd::OnEraseBkgnd(CDC*)
{
    return TRUE;
}

HBRUSH CIoPopupWnd::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    UNREFERENCED_PARAMETER(nCtlColor);

    if (!m_theme)
        return (HBRUSH)GetStockObject(NULL_BRUSH);

    pDC->SetBkMode(TRANSPARENT);
    pDC->SetTextColor(m_theme->textNormal);

    if (m_theme->brAppBg)
        return (HBRUSH)m_theme->brAppBg->GetSafeHandle();
    return (HBRUSH)GetStockObject(NULL_BRUSH);
}

void CIoPopupWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc; GetClientRect(&rc);

    // Theme가 바인딩되지 않았으면 그리지 않는다. (GDI/색상 상수 하드코딩 금지)
    if (!m_theme)
        return;

    dc.FillSolidRect(&rc, m_theme->appBg);

    // 패널 영역(본문)
    const int pad = m_theme->padX;
    CRect rcPanel = rc;
    rcPanel.DeflateRect(pad, pad + 44, pad, pad + 44);
    dc.FillSolidRect(&rcPanel, m_theme->panelBg2);

    // 테두리
    if (m_theme->penBorderThin)
    {
        CPen* old = dc.SelectObject(m_theme->penBorderThin);
        dc.SelectStockObject(NULL_BRUSH);
        dc.Rectangle(&rc);
        dc.SelectObject(old);
    }
}
