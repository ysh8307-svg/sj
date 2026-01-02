#pragma once

#include <afxwin.h>
#include <memory>

#include "App/Shell/AppMessageBoxWnd.h"
#include "App/Screens/Settings/SettingsPopupWnd.h"
#include "App/Screens/Io/IoPopupWnd.h"
#include "App/Screens/Keypad/KeypadPopupWnd.h"
#include "Interfaces/Result/AppMessage.h"
#include "Interfaces/IAppServices.h"
#include "App/View/ViewTheme.h"

// =========================================================
// PopupHost
// - ˾  νϽ Ծ Shell(MainFrm) ϱ   ü
// - Settings/Keypad/AppMessageBox  ˾ //ǥø   Ѵ.
// =========================================================
class PopupHost
{
public:
    PopupHost() = default;

    // MainFrm  , HWND ȿ    ȣ
    void Bind(CWnd* ownerFrame, IAppServices* services, CWnd* topBar, CWnd* host);

    // Theme는 Shell(MainFrm)에서 소유한다. (PopupHost/Popup은 참조만)
    void BindTheme(const ViewTheme* theme)
    {
        m_theme = theme;
        if (m_msgBox.GetSafeHwnd() != nullptr) m_msgBox.BindTheme(theme);
        if (m_ioPopup.GetSafeHwnd() != nullptr) m_ioPopup.BindTheme(theme);
    }

    // Settings Popup
    void ToggleSettingsPopup(const AppSettings& s);
    // IO Popup
    void ToggleIoPopup();
    // SettingsPopup  ȯ
    void LoadSettingsToPopup(const AppSettings& s);
    AppSettings CollectSettingsFromPopup() const;
    void RepositionSettingsPopup();

    void RepositionIoPopup();

    // Keypad
    bool EnsureKeypadPopup();
    LRESULT OnShowKeypad(WPARAM wParam, LPARAM lParam);
    LRESULT OnKeypadResult(WPARAM wParam, LPARAM lParam);

    // AppMessageBox (Shell-only)
    void ShowAppMessage(const AppMessage& m);
    void CloseAppMessage();
    bool IsExitConfirmPending() const { return m_exitConfirmPending; }
    void SetExitConfirmPending(bool v) { m_exitConfirmPending = v; }
    LRESULT OnAppMsgBoxResult(WPARAM wParam, LPARAM lParam);

private:
    CWnd* m_ownerFrame = nullptr;
    IAppServices* m_services = nullptr;

    CWnd* m_topBar = nullptr;
    CWnd* m_host = nullptr;

    const ViewTheme* m_theme = nullptr;

    CSettingsPopupWnd m_settingsPopup;
    CIoPopupWnd m_ioPopup;
    CKeypadPopupWnd m_keypadPopup;
    CAppMessageBoxWnd m_msgBox;

    bool m_exitConfirmPending = false;
};
