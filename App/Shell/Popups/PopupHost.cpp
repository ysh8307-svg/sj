#include "pch.h"
#include "App/Shell/Popups/PopupHost.h"

#include <memory>
#include <windows.h>

void PopupHost::Bind(CWnd* ownerFrame, IAppServices* services, CWnd* topBar, CWnd* host)
{
    m_ownerFrame = ownerFrame;
    m_services = services;
    m_topBar = topBar;
    m_host = host;
}

void PopupHost::ToggleSettingsPopup(const AppSettings& s)
{
    if (!m_ownerFrame)
        return;

    if (m_settingsPopup.GetSafeHwnd() == nullptr)
    {
        // SettingsPopup는 IAppServices를 필요로 한다.
        m_settingsPopup.CreatePopup(m_ownerFrame, m_services);
    }

    if (m_settingsPopup.IsShown())
    {
        m_settingsPopup.HidePopup();
        return;
    }

    m_settingsPopup.LoadFromSettings(s);
    RepositionSettingsPopup();
    m_settingsPopup.ShowPopup();
}

void PopupHost::ToggleIoPopup()
{
    if (!m_ownerFrame)
        return;

    if (m_ioPopup.GetSafeHwnd() == nullptr)
    {
        // IoPopup는 IAppServices를 필요로 한다.
        m_ioPopup.CreatePopup(m_ownerFrame, m_services);
        if (m_theme)
            m_ioPopup.BindTheme(m_theme);
    }

    if (m_ioPopup.IsShown())
    {
        m_ioPopup.HidePopup();
        return;
    }

    RepositionIoPopup();
    m_ioPopup.ShowPopup();
}

void PopupHost::RepositionIoPopup()
{
    if (!m_ownerFrame || m_ioPopup.GetSafeHwnd() == nullptr)
        return;

    CRect rcFrame;
    m_ownerFrame->GetWindowRect(&rcFrame);

    CRect rcPop;
    m_ioPopup.GetWindowRect(&rcPop);

    const int popW = rcPop.Width();
    const int popH = rcPop.Height();

    const int x = rcFrame.left + (rcFrame.Width() - popW) / 2;
    const int y = rcFrame.top + (rcFrame.Height() - popH) / 2;

    m_ioPopup.SetWindowPos(
        nullptr, x, y, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
    );
}

void PopupHost::LoadSettingsToPopup(const AppSettings& s)
{
    if (m_settingsPopup.GetSafeHwnd() == nullptr)
        return;
    m_settingsPopup.LoadFromSettings(s);
}

AppSettings PopupHost::CollectSettingsFromPopup() const
{
    if (m_settingsPopup.GetSafeHwnd() == nullptr)
        return AppSettings{};
    return m_settingsPopup.CollectSettings();
}

void PopupHost::RepositionSettingsPopup()
{
    if (!m_ownerFrame || m_settingsPopup.GetSafeHwnd() == nullptr)
        return;

    CRect rcFrame;
    m_ownerFrame->GetWindowRect(&rcFrame);

    CRect rcPop;
    m_settingsPopup.GetWindowRect(&rcPop);

    const int popW = rcPop.Width();
    const int popH = rcPop.Height();

    const int x = rcFrame.left + (rcFrame.Width() - popW) / 2;
    const int y = rcFrame.top + (rcFrame.Height() - popH) / 2;

    m_settingsPopup.SetWindowPos(
        nullptr, x, y, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
    );
}

bool PopupHost::EnsureKeypadPopup()
{
    if (!m_ownerFrame)
        return false;
    return m_keypadPopup.CreatePopup(m_ownerFrame) ? true : false;
}

LRESULT PopupHost::OnShowKeypad(WPARAM, LPARAM lParam)
{
    std::unique_ptr<KeypadOpenParams> p(reinterpret_cast<KeypadOpenParams*>(lParam));
    if (!p || p->hTarget == nullptr)
        return 0;

    if (!::IsWindow(p->hTarget))
        return 0;

    if (!EnsureKeypadPopup())
        return 0;

    // Read initial text from target edit
    CString initial;
    ::GetWindowText(p->hTarget, initial.GetBufferSetLength(512), 512);
    initial.ReleaseBuffer();

    // Determine monitor work area based on anchor rect
    RECT rcAnchor = p->rcAnchor;
    HMONITOR hm = ::MonitorFromRect(&rcAnchor, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    ::GetMonitorInfo(hm, &mi);
    RECT wa = mi.rcWork;

    // Popup size
    CRect rcPop;
    m_keypadPopup.GetWindowRect(&rcPop);
    const int popW = rcPop.Width();
    const int popH = rcPop.Height();

    auto clamp = [](int v, int lo, int hi) { return (v < lo) ? lo : (v > hi) ? hi : v; };

    // Placement: below anchor -> flip above if needed -> clamp to work area.
    int x = rcAnchor.left;
    int y = rcAnchor.bottom + 6;

    if (y + popH > wa.bottom)
        y = rcAnchor.top - popH - 6;

    y = clamp(y, wa.top + 4, wa.bottom - popH - 4);
    x = clamp(x, wa.left + 4, wa.right - popW - 4);

    m_keypadPopup.SetWindowPos(nullptr, x, y, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    m_keypadPopup.ShowFor(*p, initial);
    return 0;
}

LRESULT PopupHost::OnKeypadResult(WPARAM, LPARAM lParam)
{
    std::unique_ptr<KeypadResult> r(reinterpret_cast<KeypadResult*>(lParam));
    if (!r || r->hTarget == nullptr)
        return 0;

    if (!::IsWindow(r->hTarget))
        return 0;

    if (r->accepted)
    {
        ::SetWindowText(r->hTarget, r->text);
        ::SendMessage(r->hTarget, EM_SETSEL, 0, -1);
    }

    return 0;
}

void PopupHost::ShowAppMessage(const AppMessage& m)
{
    if (!m_ownerFrame)
        return;

    if (::GetCapture() != nullptr)
        ::ReleaseCapture();

    if (m_msgBox.GetSafeHwnd() == nullptr)
    {
        m_msgBox.CreatePopup(m_ownerFrame);
        m_msgBox.BindTheme(m_theme);
    }

    // 입력 차단(유사 모달): TopBar/Host를 비활성화한다.
    if (m_topBar) m_topBar->EnableWindow(FALSE);
    if (m_host) m_host->EnableWindow(FALSE);

    const CString ok = (m_services != nullptr) ? CString(m_services->GetText(L"BTN_OK").c_str()) : CString(_T("OK"));
    const CString yes = (m_services != nullptr) ? CString(m_services->GetText(L"BTN_YES").c_str()) : CString(_T("YES"));
    const CString no = (m_services != nullptr) ? CString(m_services->GetText(L"BTN_NO").c_str()) : CString(_T("NO"));

    m_msgBox.BindTheme(m_theme);

    m_msgBox.ShowMessage(m_ownerFrame, m, ok, yes, no);
}

void PopupHost::CloseAppMessage()
{
    if (m_msgBox.GetSafeHwnd() != nullptr)
        m_msgBox.HideMessage();

    if (m_topBar) m_topBar->EnableWindow(TRUE);
    if (m_host) m_host->EnableWindow(TRUE);
}

LRESULT PopupHost::OnAppMsgBoxResult(WPARAM wParam, LPARAM lParam)
{
    const MsgResult r = static_cast<MsgResult>(wParam);
    const int msgId = static_cast<int>(lParam);

    CloseAppMessage();

    // Exit confirm path (async)
    if (m_exitConfirmPending && msgId == 3001)
    {
        m_exitConfirmPending = false;
        if (r == MsgResult::Yes && m_ownerFrame)
        {
            m_ownerFrame->PostMessage(WM_CLOSE);
        }
        return 0;
    }

    return 0;
}
