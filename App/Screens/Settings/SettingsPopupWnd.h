#pragma once

#include <afxwin.h>
#include <string>

#include "Interfaces/IAppServices.h"
#include "App/Services/Setting/SettingsStore.h"
#include "App/Screens/Keypad/KeypadPopupWnd.h"

// Settings popup (software-only). UI/입력 전용, 파일 I/O 금지.
// 요구사항:
// - 상단 캡션바/타이틀/X 제거 (WS_CAPTION/WS_SYSMENU 미사용)
// - 상단 "설정" 타이틀/설명 텍스트 영역 제거
class CSettingsPopupWnd : public CWnd
{
public:
    BOOL CreatePopup(CWnd* pParent, IAppServices* services);

    void ShowPopup();
    void HidePopup();
    bool IsShown() const;

    void LoadFromSettings(const AppSettings& s);
    AppSettings CollectSettings() const;

protected:
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnClose();
    afx_msg void OnBnClickedReload();
    afx_msg void OnBnClickedSave();
    afx_msg void OnBnClickedClose();
    afx_msg void OnBnClickedBrowse(UINT id);
    afx_msg void OnCbnSelchangeBackupSchedule();
    afx_msg void OnEnSetfocusBackupNDays();
    afx_msg void OnEnSetfocusBackupRetention();

    DECLARE_MESSAGE_MAP()

private:
    CString T(const wchar_t* key) const; // GetText wrapper
    void CreateControls();
    void LayoutControls();
    void UpdateEnableStates();

    void SetEditText(CEdit& e, const std::wstring& s);
    std::wstring GetEditText(const CEdit& e) const;

private:
    IAppServices* m_services = nullptr;

    // Theme (dark)
    COLORREF m_bg = RGB(45, 45, 45);
    COLORREF m_panel = RGB(55, 55, 55);
    COLORREF m_border = RGB(70, 70, 70);
    COLORREF m_text = RGB(210, 210, 210);
    COLORREF m_editBg = RGB(35, 35, 35);
    COLORREF m_editText = RGB(235, 235, 235);

    CBrush m_brBg;
    CBrush m_brPanel;
    CBrush m_brEdit;

    CFont m_fontBase;
    CFont m_fontSmall;

    // Groups
    CButton m_grpPath;
    CButton m_grpLang;
    CButton m_grpStartup;
    CButton m_grpBackup;
    CButton m_grpUi;
    CButton m_grpError;

    // PATH controls
    CStatic m_lbConfigDir;
    CEdit   m_edConfigDir;
    CButton m_btConfigDir;

    CStatic m_lbSettingDir;
    CEdit   m_edSettingDir;
    CButton m_btSettingDir;

    CStatic m_lbRecipeDir;
    CEdit   m_edRecipeDir;
    CButton m_btRecipeDir;

    CStatic m_lbLogDir;
    CEdit   m_edLogDir;
    CButton m_btLogDir;

    CStatic m_lbDbDir;
    CEdit   m_edDbDir;
    CButton m_btDbDir;

    CStatic m_lbVisionDir;
    CEdit   m_edVisionDir;
    CButton m_btVisionDir;

    // LANGUAGE
    CStatic   m_lbLanguage;
    CComboBox m_cbLanguage;
    CStatic   m_lbLangApply;
    CStatic   m_stLangApplyValue;

    // STARTUP
    CButton m_ckAutoStart;
    CButton m_ckRestoreLast;
    CButton m_ckSingleInstance;

    // BACKUP
    CButton   m_ckBackupOnChange;
    CStatic   m_lbBackupSchedule;
    CComboBox m_cbBackupSchedule;
    CStatic   m_lbBackupNDays;
    CEdit     m_edBackupNDays;
    CStatic   m_lbBackupRetention;
    CEdit     m_edBackupRetention;

    // UI
    CStatic   m_lbUiScale;
    CComboBox m_cbUiScale;
    CButton   m_ckStartFullscreen;
    CButton   m_ckAlwaysOnTop;
    CButton   m_ckShowStatusBar;

    // ERROR
    CButton m_ckCollectLogOnError;
    CButton m_ckAutoRestartFatal;

    // Bottom buttons
    CButton m_btReload;
    CButton m_btSave;
    CButton m_btClose;

    bool m_createdControls = false;
};
