#include "pch.h"
#include "framework.h"

#include "App/Shell/AppMessageBoxWnd.h"

#include <windows.h>

// (주의) 문자열 하드코딩 금지 규약:
// - 제목/본문/버튼 라벨은 Shell(MainFrm)에서 해석된 문자열을 전달받아 표시한다.

BEGIN_MESSAGE_MAP(CAppMessageBoxWnd::CMsgBtn, CButton)
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_MOUSELEAVE, &CAppMessageBoxWnd::CMsgBtn::OnMouseLeave)
END_MESSAGE_MAP()

void CAppMessageBoxWnd::CMsgBtn::SetTheme(COLORREF bg, COLORREF border, COLORREF text, COLORREF bgHot)
{
    m_bg = bg; m_border = border; m_text = text; m_bgHot = bgHot;
}

void CAppMessageBoxWnd::CMsgBtn::TrackLeave()
{
    TRACKMOUSEEVENT tme{};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = GetSafeHwnd();
    ::TrackMouseEvent(&tme);
}

void CAppMessageBoxWnd::CMsgBtn::OnMouseMove(UINT nFlags, CPoint point)
{
    if (!m_hover)
    {
        m_hover = true;
        TrackLeave();
        Invalidate(FALSE);
    }
    CButton::OnMouseMove(nFlags, point);
}

LRESULT CAppMessageBoxWnd::CMsgBtn::OnMouseLeave(WPARAM, LPARAM)
{
    if (m_hover)
    {
        m_hover = false;
        Invalidate(FALSE);
    }
    return 0;
}

void CAppMessageBoxWnd::CMsgBtn::DrawItem(LPDRAWITEMSTRUCT dis)
{
    CDC dc;
    dc.Attach(dis->hDC);

    CRect rc(dis->rcItem);
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bg = m_bg;
    if (m_hover)
        bg = m_bgHot;
    if (pressed)
        bg = m_bg; // pressed는 기본 배경으로 충분(눌림 효과는 border로 표현)

    dc.FillSolidRect(rc, bg);
    dc.Draw3dRect(rc, m_border, m_border);

    CString text;
    GetWindowText(text);

    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(m_text);

    CFont* oldFont = nullptr;
    if (GetFont())
        oldFont = dc.SelectObject(GetFont());

    rc.DeflateRect(8, 2);
    dc.DrawText(text, rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (oldFont)
        dc.SelectObject(oldFont);

    dc.Detach();
}

BEGIN_MESSAGE_MAP(CAppMessageBoxWnd, CWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
    ON_WM_CLOSE()
    ON_COMMAND(IDC_BTN_OK, &CAppMessageBoxWnd::OnBtnOk)
    ON_COMMAND(IDC_BTN_YES, &CAppMessageBoxWnd::OnBtnYes)
    ON_COMMAND(IDC_BTN_NO, &CAppMessageBoxWnd::OnBtnNo)
END_MESSAGE_MAP()

bool CAppMessageBoxWnd::CreatePopup(CWnd* pOwner)
{
    if (GetSafeHwnd() != nullptr)
        return true;

    const DWORD style = WS_POPUP | WS_VISIBLE;
    const DWORD exStyle = WS_EX_TOOLWINDOW;

    CRect rc(0, 0, 520, 220);
    return CreateEx(exStyle, AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW)),
        L"", style, rc, pOwner, 0) != FALSE;
}

void CAppMessageBoxWnd::ShowMessage(CWnd* pOwner, const AppMessage& msg,
    const CString& okText, const CString& yesText, const CString& noText)
{
    if (::GetCapture() != nullptr)
        ::ReleaseCapture();

    m_msg = msg;
    m_hOwner = (pOwner ? pOwner->GetSafeHwnd() : nullptr);

    m_okText = okText;
    m_yesText = yesText;
    m_noText = noText;

    if (GetSafeHwnd() == nullptr)
        CreatePopup(pOwner);

    EnsureControls();
    ApplyThemeToFonts();
    ApplyMessageToControls();
    LayoutControls();
    ApplyThemeToButtons();

    ShowWindow(SW_SHOW);
    BringWindowToTop();
    SetForegroundWindow();

    CenterToOwnerWorkArea(pOwner);
}

void CAppMessageBoxWnd::HideMessage()
{
    if (GetSafeHwnd() == nullptr)
        return;

    ShowWindow(SW_HIDE);
}

int CAppMessageBoxWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    EnsureControls();
    return 0;
}

void CAppMessageBoxWnd::EnsureControls()
{
    if (m_controlsReady)
        return;

    // title
    m_lblTitle.Create(L"", WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), this);

    // body
    m_lblBody.Create(L"", WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), this);

    // buttons (owner draw)
    m_btnOk.Create(L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_OK);
    m_btnYes.Create(L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_YES);
    m_btnNo.Create(L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_NO);

    m_controlsReady = true;
}

void CAppMessageBoxWnd::ApplyThemeToFonts()
{
    // GDI(Font) 생성/소유는 UiContext(ViewTheme 소유자)에서만 수행한다.
    // 팝업은 Theme가 제공하는 폰트를 "참조"만 해서 적용한다.
    if (!m_theme)
        return;

    if (m_theme->fontTitle)
        m_lblTitle.SetFont(m_theme->fontTitle);
    if (m_theme->fontBody)
        m_lblBody.SetFont(m_theme->fontBody);

    // 버튼은 Body 폰트를 사용한다.
    if (m_theme->fontBody)
    {
        m_btnOk.SetFont(m_theme->fontBody);
        m_btnYes.SetFont(m_theme->fontBody);
        m_btnNo.SetFont(m_theme->fontBody);
    }
}

void CAppMessageBoxWnd::ApplyMessageToControls()
{
    // 제목/본문
    m_lblTitle.SetWindowTextW(m_msg.title.GetString());
    m_lblBody.SetWindowTextW(m_msg.text.GetString());

    // 버튼 표시
    m_btnOk.ShowWindow(m_msg.buttons == MsgButtons::Ok ? SW_SHOW : SW_HIDE);
    m_btnYes.ShowWindow((m_msg.buttons == MsgButtons::YesNo) ? SW_SHOW : SW_HIDE);
    m_btnNo.ShowWindow((m_msg.buttons == MsgButtons::YesNo) ? SW_SHOW : SW_HIDE);

    if (m_msg.buttons == MsgButtons::Ok)
    {
        m_btnOk.SetWindowTextW(m_okText);
        m_btnOk.SetIsPrimary(true);
    }
    else
    {
        m_btnYes.SetWindowTextW(m_yesText);
        m_btnNo.SetWindowTextW(m_noText);
        m_btnYes.SetIsPrimary(true);
        m_btnNo.SetIsPrimary(false);
    }
}

void CAppMessageBoxWnd::ApplyThemeToButtons()
{
    // Theme가 없으면 버튼은 기본(검정/흰)으로 보일 수 있다. (크래시 방지)
    if (!m_theme)
        return;

    m_btnOk.SetTheme(m_theme->btnBgNormal, m_theme->btnBorderNormal, m_theme->btnTextNormal, m_theme->btnBgHover);
    m_btnYes.SetTheme(m_theme->btnBgNormal, m_theme->btnBorderNormal, m_theme->btnTextNormal, m_theme->btnBgHover);
    m_btnNo.SetTheme(m_theme->btnBgNormal, m_theme->btnBorderNormal, m_theme->btnTextNormal, m_theme->btnBgHover);
}

void CAppMessageBoxWnd::LayoutControls()
{
    if (GetSafeHwnd() == nullptr)
        return;

    CRect rc;
    GetClientRect(&rc);

    const int margin = 14;
    const int titleH = (m_theme ? m_theme->titleBarH : 34);
    const int btnW = 90;
    const int btnH = 32;
    const int gap = 10;

    CRect rcTitle = rc;
    rcTitle.DeflateRect(1, 1);
    rcTitle.bottom = rcTitle.top + titleH;

    CRect rcBody = rc;
    rcBody.DeflateRect(margin, margin);
    rcBody.top = rcTitle.bottom + 8;
    rcBody.bottom -= (btnH + margin + 6);

    m_lblTitle.MoveWindow(rcTitle);
    m_lblBody.MoveWindow(rcBody);

    // buttons
    CRect rcBtnArea = rc;
    rcBtnArea.left += margin;
    rcBtnArea.right -= margin;
    rcBtnArea.bottom -= margin;
    rcBtnArea.top = rcBtnArea.bottom - btnH;

    if (m_msg.buttons == MsgButtons::Ok)
    {
        CRect b = rcBtnArea;
        b.left = b.right - btnW;
        m_btnOk.MoveWindow(b);
    }
    else
    {
        CRect b2 = rcBtnArea;
        b2.left = b2.right - btnW;
        m_btnNo.MoveWindow(b2);

        CRect b1 = b2;
        b1.OffsetRect(-(btnW + gap), 0);
        m_btnYes.MoveWindow(b1);
    }
}

void CAppMessageBoxWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    LayoutControls();
}

void CAppMessageBoxWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);

    const COLORREF bg = m_theme ? m_theme->popupBg : ::GetSysColor(COLOR_3DFACE);
    const COLORREF border = m_theme ? m_theme->popupBorder : ::GetSysColor(COLOR_3DSHADOW);
    const COLORREF titleBg = m_theme ? m_theme->popupTitleBarBg : ::GetSysColor(COLOR_3DFACE);

    dc.FillSolidRect(rc, bg);
    dc.Draw3dRect(rc, border, border);

    const int titleH = (m_theme ? m_theme->titleBarH : 34);
    CRect rcTitle = rc;
    rcTitle.DeflateRect(1, 1);
    rcTitle.bottom = rcTitle.top + titleH;
    dc.FillSolidRect(rcTitle, titleBg);
}

HBRUSH CAppMessageBoxWnd::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (!m_theme)
        return (HBRUSH)CWnd::OnCtlColor(pDC, pWnd, nCtlColor);

    const bool isTitle = (pWnd && pWnd->GetSafeHwnd() == m_lblTitle.GetSafeHwnd());
    const bool isBody = (pWnd && pWnd->GetSafeHwnd() == m_lblBody.GetSafeHwnd());

    if (isTitle)
    {
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(m_theme->popupTitleText);
        return (HBRUSH)::GetStockObject(NULL_BRUSH);
    }

    if (isBody)
    {
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(m_theme->textNormal); // 내부 글 흰색 계열
        return (HBRUSH)::GetStockObject(NULL_BRUSH);
    }

    return (HBRUSH)CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
}

BOOL CAppMessageBoxWnd::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg && pMsg->message == WM_KEYDOWN)
    {
        if (pMsg->wParam == VK_ESCAPE)
        {
            OnBtnNo();
            return TRUE;
        }
        if (pMsg->wParam == VK_RETURN)
        {
            if (m_msg.buttons == MsgButtons::Ok)
                OnBtnOk();
            else
                OnBtnYes();
            return TRUE;
        }
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void CAppMessageBoxWnd::PostResult(MsgResult r)
{
    if (m_hOwner)
        ::PostMessage(m_hOwner, WM_APP_MSGBOX_RESULT, (WPARAM)r, (LPARAM)m_msg.msgId);
}

void CAppMessageBoxWnd::OnBtnOk()
{
    PostResult(MsgResult::Ok);
    HideMessage();
}

void CAppMessageBoxWnd::OnBtnYes()
{
    PostResult(MsgResult::Yes);
    HideMessage();
}

void CAppMessageBoxWnd::OnBtnNo()
{
    PostResult(MsgResult::No);
    HideMessage();
}

void CAppMessageBoxWnd::OnClose()
{
    OnBtnNo();
}

void CAppMessageBoxWnd::CenterToOwnerWorkArea(CWnd* pOwner)
{
    if (!pOwner)
        return;

    CRect rcOwner;
    pOwner->GetWindowRect(&rcOwner);

    CRect rc;
    GetWindowRect(&rc);

    const int w = rc.Width();
    const int h = rc.Height();

    const int x = rcOwner.left + (rcOwner.Width() - w) / 2;
    const int y = rcOwner.top + (rcOwner.Height() - h) / 2;

    SetWindowPos(nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
