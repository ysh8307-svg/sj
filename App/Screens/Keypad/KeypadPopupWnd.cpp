#include "pch.h"
#include "KeypadPopupWnd.h"

#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CKeypadPopupWnd::CKeyBtn, CButton)
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_MOUSELEAVE, &CKeypadPopupWnd::CKeyBtn::OnMouseLeave)
END_MESSAGE_MAP()

void CKeypadPopupWnd::CKeyBtn::SetTheme(COLORREF bg, COLORREF border, COLORREF text, COLORREF bgHot)
{
    m_bg = bg; m_border = border; m_text = text; m_bgHot = bgHot;
}

void CKeypadPopupWnd::CKeyBtn::TrackLeave()
{
    TRACKMOUSEEVENT tme{};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = m_hWnd;
    ::TrackMouseEvent(&tme);
}

void CKeypadPopupWnd::CKeyBtn::OnMouseMove(UINT nFlags, CPoint point)
{
    if (!m_hover)
    {
        m_hover = true;
        Invalidate(FALSE);
        TrackLeave();
    }
    CButton::OnMouseMove(nFlags, point);
}

LRESULT CKeypadPopupWnd::CKeyBtn::OnMouseLeave(WPARAM, LPARAM)
{
    if (m_hover)
    {
        m_hover = false;
        Invalidate(FALSE);
    }
    return 0;
}

void CKeypadPopupWnd::CKeyBtn::DrawItem(LPDRAWITEMSTRUCT dis)
{
    CDC dc;
    dc.Attach(dis->hDC);

    const CRect rc(dis->rcItem);
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;

    COLORREF bg = m_hover ? m_bgHot : m_bg;
    if (pressed) bg = RGB(85, 85, 85);
    if (disabled) bg = RGB(45, 45, 45);

    CBrush br(bg);
    dc.FillRect(rc, &br);

    CPen pen(PS_SOLID, 1, m_border);
    CPen* oldPen = dc.SelectObject(&pen);
    dc.MoveTo(rc.left, rc.top);
    dc.LineTo(rc.right - 1, rc.top);
    dc.LineTo(rc.right - 1, rc.bottom - 1);
    dc.LineTo(rc.left, rc.bottom - 1);
    dc.LineTo(rc.left, rc.top);
    dc.SelectObject(oldPen);

    CString text;
    GetWindowText(text);

    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(disabled ? RGB(140, 140, 140) : (m_primary ? RGB(255, 255, 255) : m_text));

    CRect tr = rc;
    tr.DeflateRect(6, 4);
    dc.DrawText(text, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    dc.Detach();
}

BEGIN_MESSAGE_MAP(CKeypadPopupWnd, CWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_CTLCOLOR()
    ON_COMMAND(IDC_BTN_OK, &CKeypadPopupWnd::OnCommandOk)
    ON_COMMAND(IDC_BTN_CANCEL, &CKeypadPopupWnd::OnCommandCancel)
    ON_CONTROL_RANGE(BN_CLICKED, IDC_BTN_BASE, IDC_BTN_CANCEL, &CKeypadPopupWnd::OnBtnClicked)
END_MESSAGE_MAP()

BOOL CKeypadPopupWnd::CreatePopup(CWnd* pParent)
{
    if (GetSafeHwnd())
        return TRUE;

    m_brBg.DeleteObject();
    m_brEdit.DeleteObject();
    m_brBg.CreateSolidBrush(m_bg);
    m_brEdit.CreateSolidBrush(m_editBg);

    m_fontDisp.DeleteObject();
    m_fontBtn.DeleteObject();
    m_fontDisp.CreatePointFont(130, _T("Segoe UI")); // ~13pt
    m_fontBtn.CreatePointFont(110, _T("Segoe UI"));  // ~11pt

    // Default size (will be used for positioning clamp)
    CRect rc(0, 0, 340, 420);

    DWORD style = WS_POPUP | WS_BORDER;
    DWORD exStyle = WS_EX_DLGMODALFRAME;

    CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)GetStockObject(NULL_BRUSH),
        nullptr);

    if (!CreateEx(exStyle, cls, _T(""), style, rc, pParent, 0))
        return FALSE;

    CreateControls();
    LayoutControls();
    return TRUE;
}

int CKeypadPopupWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    return 0;
}

void CKeypadPopupWnd::CreateControls()
{
    // Display (read-only edit)
    m_disp.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT | ES_AUTOHSCROLL | ES_READONLY,
        CRect(0, 0, 0, 0), this, IDC_DISP);
    m_disp.SetFont(&m_fontDisp);

    auto themeBtn = [&](CKeyBtn& b, bool primary = false)
    {
        b.SetTheme(m_panel, m_border, m_editText, RGB(75, 75, 75));
        b.SetIsPrimary(primary);
    };

    // Digits
    for (int i = 0; i < 10; ++i)
    {
        CString t; t.Format(_T("%d"), i);
        m_btnDigit[i].Create(t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_BASE + i);
        m_btnDigit[i].SetFont(&m_fontBtn);
        themeBtn(m_btnDigit[i]);
    }

    // Ops
    m_btnDot.Create(_T("."), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_DOT);
    m_btnSign.Create(_T("+/-"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_SIGN);
    m_btnBs.Create(_T("←"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_BS);
    m_btnClr.Create(_T("C"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_CLR);

    m_btnOk.Create(_T("OK"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_OK);
    m_btnCancel.Create(_T("Cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, CRect(0, 0, 0, 0), this, IDC_BTN_CANCEL);

    m_btnDot.SetFont(&m_fontBtn);
    m_btnSign.SetFont(&m_fontBtn);
    m_btnBs.SetFont(&m_fontBtn);
    m_btnClr.SetFont(&m_fontBtn);
    m_btnOk.SetFont(&m_fontBtn);
    m_btnCancel.SetFont(&m_fontBtn);

    themeBtn(m_btnDot);
    themeBtn(m_btnSign);
    themeBtn(m_btnBs);
    themeBtn(m_btnClr);
    themeBtn(m_btnCancel);
    themeBtn(m_btnOk, true);
}

void CKeypadPopupWnd::LayoutControls()
{
    CRect rc; GetClientRect(&rc);
    const int pad = 10;
    const int gap = 8;

    int y = pad;
    const int dispH = 44;
    m_disp.MoveWindow(pad, y, rc.Width() - pad * 2, dispH);
    y += dispH + gap;

    const int bw = (rc.Width() - pad * 2 - gap * 3) / 4;
    const int bh = 56;

    auto place = [&](CWnd& w, int col, int row)
    {
        int x = pad + col * (bw + gap);
        int yy = y + row * (bh + gap);
        w.MoveWindow(x, yy, bw, bh);
    };

    // Grid (4 cols x 5 rows)
    // Row0: 7 8 9 BS
    place(m_btnDigit[7], 0, 0); place(m_btnDigit[8], 1, 0); place(m_btnDigit[9], 2, 0); place(m_btnBs, 3, 0);
    // Row1: 4 5 6 C
    place(m_btnDigit[4], 0, 1); place(m_btnDigit[5], 1, 1); place(m_btnDigit[6], 2, 1); place(m_btnClr, 3, 1);
    // Row2: 1 2 3 +/-
    place(m_btnDigit[1], 0, 2); place(m_btnDigit[2], 1, 2); place(m_btnDigit[3], 2, 2); place(m_btnSign, 3, 2);
    // Row3: 0 . (empty) (empty)
    place(m_btnDigit[0], 0, 3); place(m_btnDot, 1, 3);
    // Row4: Cancel OK
    place(m_btnCancel, 0, 4);
    m_btnCancel.MoveWindow(pad, y + 4 * (bh + gap), bw * 2 + gap, bh);
    m_btnOk.MoveWindow(pad + (bw * 2 + gap) + gap, y + 4 * (bh + gap), bw * 2 + gap, bh);

    // Enable based on request
    m_btnSign.EnableWindow(m_last.allowSign ? TRUE : FALSE);
    m_btnDot.EnableWindow(m_last.allowDecimal ? TRUE : FALSE);
}

void CKeypadPopupWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (m_disp.GetSafeHwnd())
        LayoutControls();
}

HBRUSH CKeypadPopupWnd::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (pWnd->GetSafeHwnd() == m_disp.GetSafeHwnd())
    {
        pDC->SetTextColor(m_editText);
        pDC->SetBkColor(m_editBg);
        return (HBRUSH)m_brEdit.GetSafeHandle();
    }

    pDC->SetTextColor(m_text);
    pDC->SetBkColor(m_bg);
    return (HBRUSH)m_brBg.GetSafeHandle();
}

void CKeypadPopupWnd::ShowFor(const KeypadOpenParams& p, const CString& initialText)
{
    m_last = p;
    SetBuffer(initialText);

    LayoutControls();
    ShowWindow(SW_SHOW);
    SetForegroundWindow();
    m_disp.SetFocus();
}

void CKeypadPopupWnd::HidePopup()
{
    ShowWindow(SW_HIDE);
}

CString CKeypadPopupWnd::GetText() const
{
    return m_buf;
}

void CKeypadPopupWnd::SetBuffer(const CString& s)
{
    m_buf = s;
    m_buf.Trim();

    // normalize spaces
    m_disp.SetWindowText(m_buf);
}

void CKeypadPopupWnd::AppendDigit(int d)
{
    if (d < 0 || d > 9) return;

    // If buffer is "0", replace with digit unless decimal is present.
    if (m_buf == _T("0"))
        m_buf.Empty();
    if (m_buf == _T("-0"))
        m_buf = _T("-");

    CString t; t.Format(_T("%d"), d);
    m_buf += t;
    m_disp.SetWindowText(m_buf);
}

void CKeypadPopupWnd::AppendDot()
{
    if (!m_last.allowDecimal) return;
    if (m_buf.Find(_T('.')) >= 0) { ::MessageBeep(MB_ICONWARNING); return; }

    if (m_buf.IsEmpty() || m_buf == _T("-"))
        m_buf += _T("0");
    m_buf += _T(".");
    m_disp.SetWindowText(m_buf);
}

void CKeypadPopupWnd::ToggleSign()
{
    if (!m_last.allowSign) return;

    if (m_buf.IsEmpty())
    {
        m_buf = _T("-");
    }
    else if (m_buf[0] == _T('-'))
    {
        m_buf = m_buf.Mid(1);
    }
    else
    {
        m_buf = _T("-") + m_buf;
    }
    m_disp.SetWindowText(m_buf);
}

void CKeypadPopupWnd::Backspace()
{
    if (m_buf.IsEmpty()) return;
    m_buf.Delete(m_buf.GetLength() - 1, 1);
    if (m_buf == _T("-")) m_buf.Empty();
    m_disp.SetWindowText(m_buf);
}

void CKeypadPopupWnd::ClearAll()
{
    m_buf.Empty();
    m_disp.SetWindowText(m_buf);
}

bool CKeypadPopupWnd::CanAcceptOk() const
{
    CString s = m_buf;
    s.Trim();
    if (s.IsEmpty()) return false;
    if (s == _T("-")) return false;
    if (s == _T(".")) return false;
    if (s == _T("-.")) return false;

    // basic format check: optional sign, digits, optional dot+digits
    bool sawDot = false;
    int i = 0;
    if (s[0] == _T('-') || s[0] == _T('+')) i = 1;
    int digits = 0;
    for (; i < s.GetLength(); ++i)
    {
        TCHAR c = s[i];
        if (c >= _T('0') && c <= _T('9')) { digits++; continue; }
        if (c == _T('.') && !sawDot) { sawDot = true; continue; }
        return false;
    }
    return digits > 0;
}

void CKeypadPopupWnd::OnCommandOk()
{
    if (!CanAcceptOk())
    {
        ::MessageBeep(MB_ICONWARNING);
        return;
    }

    HidePopup();

    KeypadResult* r = new KeypadResult();
    r->hTarget = m_last.hTarget;
    r->accepted = true;
    r->text = m_buf;
    if (GetParent())
        GetParent()->PostMessage(WM_APP_KEYPAD_RESULT, 0, reinterpret_cast<LPARAM>(r));
    else
        delete r;
}

void CKeypadPopupWnd::OnCommandCancel()
{
    HidePopup();

    KeypadResult* r = new KeypadResult();
    r->hTarget = m_last.hTarget;
    r->accepted = false;
    r->text = m_buf;
    if (GetParent())
        GetParent()->PostMessage(WM_APP_KEYPAD_RESULT, 0, reinterpret_cast<LPARAM>(r));
    else
        delete r;
}

BOOL CKeypadPopupWnd::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN)
    {
        if (pMsg->wParam == VK_ESCAPE)
        {
            OnCommandCancel();
            return TRUE;
        }
        if (pMsg->wParam == VK_RETURN)
        {
            OnCommandOk();
            return TRUE;
        }
        if (pMsg->wParam == VK_BACK)
        {
            Backspace();
            return TRUE;
        }

        // Allow numeric keypad input too
        if (pMsg->wParam >= '0' && pMsg->wParam <= '9')
        {
            AppendDigit((int)pMsg->wParam - '0');
            return TRUE;
        }
        if (pMsg->wParam == VK_OEM_PERIOD || pMsg->wParam == VK_DECIMAL)
        {
            AppendDot();
            return TRUE;
        }
    }

    return CWnd::PreTranslateMessage(pMsg);
}

void CKeypadPopupWnd::OnBtnClicked(UINT id)
{
    if (id >= IDC_BTN_BASE && id <= IDC_BTN_BASE + 9)
    {
        AppendDigit((int)(id - IDC_BTN_BASE));
        return;
    }

    switch (id)
    {
    case IDC_BTN_DOT: AppendDot(); break;
    case IDC_BTN_SIGN: ToggleSign(); break;
    case IDC_BTN_BS: Backspace(); break;
    case IDC_BTN_CLR: ClearAll(); break;
    case IDC_BTN_OK: OnCommandOk(); break;
    case IDC_BTN_CANCEL: OnCommandCancel(); break;
    default: break;
    }
}
