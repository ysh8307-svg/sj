#include "pch.h"
#include "SettingsPopupWnd.h"

#include <algorithm>
#include <filesystem>

namespace
{
    constexpr UINT IDC_BT_CONFIG_DIR = 60001;
    constexpr UINT IDC_BT_SETTING_DIR = 60002;
    constexpr UINT IDC_BT_RECIPE_DIR = 60003;
    constexpr UINT IDC_BT_LOG_DIR = 60004;
    constexpr UINT IDC_BT_DB_DIR = 60005;
    constexpr UINT IDC_BT_VISION_DIR = 60006;

    constexpr UINT IDC_BT_RELOAD = 60101;
    constexpr UINT IDC_BT_SAVE = 60102;
    constexpr UINT IDC_BT_CLOSE = 60103;

    constexpr UINT IDC_CB_BACKUP_SCHEDULE = 60201;
    constexpr UINT IDC_ED_BACKUP_NDAYS = 60210;
    constexpr UINT IDC_ED_BACKUP_RETENTION = 60211;

    static void RebuildLanguageCombo(CComboBox& cb, const std::wstring& settingDir, const std::wstring& currentCode)
    {
        cb.ResetContent();

        std::vector<std::wstring> codes;

        // settingDir\language\*.ini
        std::filesystem::path langDir(settingDir);
        langDir /= L"language";

        std::error_code ec;
        if (std::filesystem::exists(langDir, ec))
        {
            for (const auto& e : std::filesystem::directory_iterator(langDir, ec))
            {
                if (ec) break;
                if (!e.is_regular_file(ec)) continue;
                const auto ext = e.path().extension().wstring();
                if (_wcsicmp(ext.c_str(), L".ini") != 0)
                    continue;

                codes.push_back(e.path().stem().wstring()); // ko-KR
            }
        }

        // 정렬(표시 안정성)
        std::sort(codes.begin(), codes.end());

        // 항목 추가
        for (const auto& c : codes)
            cb.AddString(c.c_str());

        // 현재 선택 적용
        int sel = CB_ERR;
        if (!currentCode.empty())
            sel = cb.FindStringExact(-1, currentCode.c_str());
        if (sel == CB_ERR && cb.GetCount() > 0)
            sel = 0;

        cb.SetCurSel(sel);
    }
}

BEGIN_MESSAGE_MAP(CSettingsPopupWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDC_BT_RELOAD, &CSettingsPopupWnd::OnBnClickedReload)
    ON_BN_CLICKED(IDC_BT_SAVE, &CSettingsPopupWnd::OnBnClickedSave)
    ON_BN_CLICKED(IDC_BT_CLOSE, &CSettingsPopupWnd::OnBnClickedClose)
    ON_COMMAND_RANGE(IDC_BT_CONFIG_DIR, IDC_BT_VISION_DIR, &CSettingsPopupWnd::OnBnClickedBrowse)
    ON_CBN_SELCHANGE(IDC_CB_BACKUP_SCHEDULE, &CSettingsPopupWnd::OnCbnSelchangeBackupSchedule)
    ON_EN_SETFOCUS(IDC_ED_BACKUP_NDAYS, &CSettingsPopupWnd::OnEnSetfocusBackupNDays)
    ON_EN_SETFOCUS(IDC_ED_BACKUP_RETENTION, &CSettingsPopupWnd::OnEnSetfocusBackupRetention)
END_MESSAGE_MAP()

void CSettingsPopupWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0) return;
    if (!m_createdControls) return;
    LayoutControls();
    Invalidate(FALSE);
}

BOOL CSettingsPopupWnd::CreatePopup(CWnd* pParent, IAppServices* services)
{
    m_services = services;

    // Brushes
    m_brBg.DeleteObject();
    m_brPanel.DeleteObject();
    m_brEdit.DeleteObject();
    m_brBg.CreateSolidBrush(m_bg);
    m_brPanel.CreateSolidBrush(m_panel);
    m_brEdit.CreateSolidBrush(m_editBg);

    // Fonts
    m_fontBase.DeleteObject();
    m_fontSmall.DeleteObject();
    m_fontBase.CreatePointFont(100, _T("Segoe UI")); // ~10pt
    m_fontSmall.CreatePointFont(90, _T("Segoe UI")); // ~9pt

    // Popup rect
    CRect rc(200, 120, 980, 940);

    // 요구사항: 캡션/타이틀/X 제거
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
    UpdateEnableStates();
    return TRUE;
}

void CSettingsPopupWnd::ShowPopup()
{
    ShowWindow(SW_SHOW);
    SetForegroundWindow();
}

void CSettingsPopupWnd::HidePopup()
{
    ShowWindow(SW_HIDE);
}

bool CSettingsPopupWnd::IsShown() const
{
    return (GetSafeHwnd() != nullptr) && IsWindowVisible() != FALSE;
}

CString CSettingsPopupWnd::T(const wchar_t* key) const
{
    if (!m_services)
        return CString(key);
    const std::wstring s = m_services->GetText(key);
    return CString(s.c_str());
}

void CSettingsPopupWnd::CreateControls()
{
    if (m_createdControls)
        return;

    // Groups
    auto mkGroup = [&](CButton& g, const wchar_t* key)
    {
        g.Create(T(key), WS_CHILD | WS_VISIBLE | BS_GROUPBOX, CRect(0, 0, 0, 0), this, 0);
        g.SetFont(&m_fontSmall);
    };
    mkGroup(m_grpPath, L"GROUP_PATH");
    mkGroup(m_grpLang, L"GROUP_LANGUAGE");
    mkGroup(m_grpStartup, L"GROUP_STARTUP");
    mkGroup(m_grpBackup, L"GROUP_BACKUP");
    mkGroup(m_grpUi, L"GROUP_UI");
    mkGroup(m_grpError, L"GROUP_ERROR");

    auto mkLabel = [&](CStatic& st, const wchar_t* key)
    {
        st.Create(T(key), WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), this);
        st.SetFont(&m_fontBase);
    };
    auto mkEdit = [&](CEdit& e)
    {
        e.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, CRect(0, 0, 0, 0), this, 0);
        e.SetFont(&m_fontBase);
    };
    auto mkBrowse = [&](CButton& b, UINT id)
    {
        b.Create(_T("..."), WS_CHILD | WS_VISIBLE | WS_TABSTOP, CRect(0, 0, 0, 0), this, id);
        b.SetFont(&m_fontBase);
    };

    // PATH
    mkLabel(m_lbConfigDir, L"PATH_CONFIG");  mkEdit(m_edConfigDir);  mkBrowse(m_btConfigDir, IDC_BT_CONFIG_DIR);
    mkLabel(m_lbSettingDir, L"PATH_SETTING"); mkEdit(m_edSettingDir); mkBrowse(m_btSettingDir, IDC_BT_SETTING_DIR);
    mkLabel(m_lbRecipeDir, L"PATH_RECIPE");  mkEdit(m_edRecipeDir);  mkBrowse(m_btRecipeDir, IDC_BT_RECIPE_DIR);
    mkLabel(m_lbLogDir, L"PATH_LOG");     mkEdit(m_edLogDir);     mkBrowse(m_btLogDir, IDC_BT_LOG_DIR);
    mkLabel(m_lbDbDir, L"PATH_DB");      mkEdit(m_edDbDir);      mkBrowse(m_btDbDir, IDC_BT_DB_DIR);
    mkLabel(m_lbVisionDir, L"PATH_VISION");  mkEdit(m_edVisionDir);  mkBrowse(m_btVisionDir, IDC_BT_VISION_DIR);

    // LANGUAGE
    mkLabel(m_lbLanguage, L"LANGUAGE");
    m_cbLanguage.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, CRect(0, 0, 0, 0), this, 0);
    m_cbLanguage.SetFont(&m_fontBase);

    mkLabel(m_lbLangApply, L"LANG_APPLY");
    m_stLangApplyValue.Create(T(L"LANG_APPLY_RESTART"), WS_CHILD | WS_VISIBLE, CRect(0, 0, 0, 0), this);
    m_stLangApplyValue.SetFont(&m_fontBase);

    // 체크박스는 멀티라인/상단정렬을 켜야 DPI/한글에서 글리프가 잘리지 않는다.
    const DWORD ckStyle = WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | BS_MULTILINE | BS_TOP;

    // STARTUP
    m_ckAutoStart.Create(T(L"AUTO_START"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckRestoreLast.Create(T(L"RESTORE_LAST"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckSingleInstance.Create(T(L"SINGLE_INSTANCE"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckAutoStart.SetFont(&m_fontBase);
    m_ckRestoreLast.SetFont(&m_fontBase);
    m_ckSingleInstance.SetFont(&m_fontBase);

    // BACKUP
    m_ckBackupOnChange.Create(T(L"BACKUP_ON_CHANGE"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckBackupOnChange.SetFont(&m_fontBase);

    mkLabel(m_lbBackupSchedule, L"BACKUP_SCHEDULE");
    m_cbBackupSchedule.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, CRect(0, 0, 0, 0), this, IDC_CB_BACKUP_SCHEDULE);
    m_cbBackupSchedule.SetFont(&m_fontBase);
    m_cbBackupSchedule.AddString(T(L"BACKUP_SCHEDULE_NONE"));
    m_cbBackupSchedule.AddString(T(L"BACKUP_SCHEDULE_ON_START"));
    m_cbBackupSchedule.AddString(T(L"BACKUP_SCHEDULE_DAILY"));
    m_cbBackupSchedule.AddString(T(L"BACKUP_SCHEDULE_EVERY_N_DAYS"));

    mkLabel(m_lbBackupNDays, L"BACKUP_N_DAYS");
    mkEdit(m_edBackupNDays);
    m_edBackupNDays.SetDlgCtrlID(IDC_ED_BACKUP_NDAYS);
    mkLabel(m_lbBackupRetention, L"BACKUP_RETENTION");
    mkEdit(m_edBackupRetention);
    m_edBackupRetention.SetDlgCtrlID(IDC_ED_BACKUP_RETENTION);

    // UI
    mkLabel(m_lbUiScale, L"UI_SCALE");
    m_cbUiScale.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, CRect(0, 0, 0, 0), this, 0);
    m_cbUiScale.SetFont(&m_fontBase);
    m_cbUiScale.AddString(T(L"UI_SCALE_100"));
    m_cbUiScale.AddString(T(L"UI_SCALE_125"));
    m_cbUiScale.AddString(T(L"UI_SCALE_150"));

    m_ckStartFullscreen.Create(T(L"START_FULLSCREEN"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckAlwaysOnTop.Create(T(L"ALWAYS_ON_TOP"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckShowStatusBar.Create(T(L"SHOW_STATUSBAR"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckStartFullscreen.SetFont(&m_fontBase);
    m_ckAlwaysOnTop.SetFont(&m_fontBase);
    m_ckShowStatusBar.SetFont(&m_fontBase);

    // ERROR
    m_ckCollectLogOnError.Create(T(L"COLLECT_LOG_ON_ERROR"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckAutoRestartFatal.Create(T(L"AUTO_RESTART_FATAL"), ckStyle, CRect(0, 0, 0, 0), this, 0);
    m_ckCollectLogOnError.SetFont(&m_fontBase);
    m_ckAutoRestartFatal.SetFont(&m_fontBase);

    // Bottom buttons
    m_btReload.Create(T(L"BTN_RELOAD"), WS_CHILD | WS_VISIBLE | WS_TABSTOP, CRect(0, 0, 0, 0), this, IDC_BT_RELOAD);
    m_btClose.Create(T(L"BTN_CLOSE"), WS_CHILD | WS_VISIBLE | WS_TABSTOP, CRect(0, 0, 0, 0), this, IDC_BT_CLOSE);
    m_btSave.Create(T(L"BTN_SAVE"), WS_CHILD | WS_VISIBLE | WS_TABSTOP, CRect(0, 0, 0, 0), this, IDC_BT_SAVE);

    m_btReload.SetFont(&m_fontBase);
    m_btClose.SetFont(&m_fontBase);
    m_btSave.SetFont(&m_fontBase);

    m_createdControls = true;
}

void CSettingsPopupWnd::LayoutControls()
{
    CRect rc; GetClientRect(&rc);

    const int pad = 12;
    const int bottomH = 56;
    const int colGap = 10;

    const int labelW = 120;
    const int browseW = 36;

    // --- DPI/폰트에 따라 실제 픽셀 높이 기반으로 배치 산출 (겹침 방지 핵심) ---
    CClientDC dc(this);
    CFont* oldFont = dc.SelectObject(&m_fontBase);
    TEXTMETRIC tm{};
    dc.GetTextMetrics(&tm);
    dc.SelectObject(oldFont);

    const int fontH = tm.tmHeight;                  // 실제 픽셀 글자 높이
    const int rowH = (std::max)(28, fontH + 10);     // 체크박스/라벨 1줄 높이
    const int editH = (std::max)(26, fontH + 8);      // edit 높이
    const int gapY = (std::max)(10, fontH / 3 + 6);  // 세로 간격

    // Body area (상단부터 바로 시작)
    CRect rcBody(rc.left + pad, rc.top + pad, rc.right - pad, rc.bottom - bottomH);

    // Two-column body
    const int midX = rcBody.left + (rcBody.Width() / 2);
    CRect rcLeft(rcBody.left, rcBody.top, midX - colGap / 2, rcBody.bottom);
    CRect rcRight(midX + colGap / 2, rcBody.top, rcBody.right, rcBody.bottom);

    // Left: PATH + LANGUAGE
    const int pathH = 30 + (rowH + gapY) * 6 + 18;
    m_grpPath.MoveWindow(rcLeft.left, rcLeft.top, rcLeft.Width(), pathH);
    m_grpLang.MoveWindow(rcLeft.left, rcLeft.top + pathH + pad, rcLeft.Width(), 30 + rowH * 2 + gapY + 14);

    // Right: Startup, Backup, UI, Error (rowH/gapY 기반)
    const int rightW = rcRight.Width();
    int y = rcRight.top;

    const int startupH = 30 + (rowH * 3) + (gapY * 2) + 10;
    const int backupH = 30 + (rowH * 3) + (gapY * 2) + 22;
    const int uiH = 30 + (rowH * 4) + (gapY * 3) + 10;
    const int errorH = 30 + (rowH * 2) + (gapY * 1) + 10;

    m_grpStartup.MoveWindow(rcRight.left, y, rightW, startupH); y += startupH + pad;
    m_grpBackup.MoveWindow(rcRight.left, y, rightW, backupH);   y += backupH + pad;
    m_grpUi.MoveWindow(rcRight.left, y, rightW, uiH);           y += uiH + pad;
    m_grpError.MoveWindow(rcRight.left, y, rightW, errorH);

    // PATH rows
    auto placePathRow = [&](int idx, CStatic& lb, CEdit& ed, CButton& bt)
    {
        const int gx = rcLeft.left + pad;
        const int gy = rcLeft.top + 30 + idx * (rowH + gapY);
        const int gw = rcLeft.Width() - pad * 2;

        lb.MoveWindow(gx, gy + 3, labelW, rowH);
        ed.MoveWindow(gx + labelW + 8, gy, gw - labelW - 8 - browseW - 6, editH);
        bt.MoveWindow(gx + gw - browseW, gy - 1, browseW, editH + 2);
    };

    placePathRow(0, m_lbConfigDir, m_edConfigDir, m_btConfigDir);
    placePathRow(1, m_lbSettingDir, m_edSettingDir, m_btSettingDir);
    placePathRow(2, m_lbRecipeDir, m_edRecipeDir, m_btRecipeDir);
    placePathRow(3, m_lbLogDir, m_edLogDir, m_btLogDir);
    placePathRow(4, m_lbDbDir, m_edDbDir, m_btDbDir);
    placePathRow(5, m_lbVisionDir, m_edVisionDir, m_btVisionDir);

    // LANGUAGE
    {
        CRect g; m_grpLang.GetWindowRect(&g); ScreenToClient(&g);

        int gx = g.left + pad;
        int gy = g.top + 30;
        int gw = g.Width() - pad * 2;

        m_lbLanguage.MoveWindow(gx, gy + 3, labelW, rowH);
        m_cbLanguage.MoveWindow(gx + labelW + 8, gy, gw - labelW - 8, 200);

        gy += rowH + gapY;
        m_lbLangApply.MoveWindow(gx, gy + 3, labelW, rowH);
        m_stLangApplyValue.MoveWindow(gx + labelW + 8, gy + 3, gw - labelW - 8, rowH);
    }

    // STARTUP
    {
        CRect g; m_grpStartup.GetWindowRect(&g); ScreenToClient(&g);

        int gx = g.left + pad;
        int gy = g.top + 30;
        int gw = g.Width() - pad * 2;

        m_ckAutoStart.MoveWindow(gx, gy, gw, rowH);      gy += rowH + gapY;
        m_ckRestoreLast.MoveWindow(gx, gy, gw, rowH);    gy += rowH + gapY;
        m_ckSingleInstance.MoveWindow(gx, gy, gw, rowH);
    }

    // BACKUP (retention right aligned)
    {
        CRect g; m_grpBackup.GetWindowRect(&g); ScreenToClient(&g);

        int gx = g.left + pad;
        int gy = g.top + 30;
        int gw = g.Width() - pad * 2;

        m_ckBackupOnChange.MoveWindow(gx, gy, gw, rowH);
        gy += rowH + gapY;

        m_lbBackupSchedule.MoveWindow(gx, gy + 3, labelW, rowH);
        m_cbBackupSchedule.MoveWindow(gx + labelW + 8, gy, gw - labelW - 8, 200);
        gy += rowH + gapY;

        // --- N일 + 보관 개수 (겹침 방지: 우측 보관개수 고정, 좌측 N일 폭 자동 제한) ---
        const int retEditW = 80;
        const int retLabelW = 80;
        const int retEditX = gx + gw - retEditW;
        const int retLabelX = retEditX - 6 - retLabelW;

        // 우측: 보관 개수(고정)
        m_lbBackupRetention.MoveWindow(retLabelX, gy + 3, retLabelW, rowH);
        m_edBackupRetention.MoveWindow(retEditX, gy, retEditW, editH);

        // 좌측: N일(남는 폭만 사용)
        const int nEditMinW = 60;
        const int nEditMaxW = 90;

        int available = (retLabelX - 10) - (gx + labelW + 8); // N일 edit이 쓸 수 있는 최대 폭
        int nEditW = max(nEditMinW, min(available, nEditMaxW));

        m_lbBackupNDays.MoveWindow(gx, gy + 3, labelW, rowH);
        m_edBackupNDays.MoveWindow(gx + labelW + 8, gy, nEditW, editH);
    }

    // UI
    {
        CRect g; m_grpUi.GetWindowRect(&g); ScreenToClient(&g);

        int gx = g.left + pad;
        int gy = g.top + 30;
        int gw = g.Width() - pad * 2;

        m_lbUiScale.MoveWindow(gx, gy + 3, labelW, rowH);
        m_cbUiScale.MoveWindow(gx + labelW + 8, gy, 140, 200);
        gy += rowH + gapY;

        m_ckStartFullscreen.MoveWindow(gx, gy, gw, rowH); gy += rowH + gapY;
        m_ckAlwaysOnTop.MoveWindow(gx, gy, gw, rowH);     gy += rowH + gapY;
        m_ckShowStatusBar.MoveWindow(gx, gy, gw, rowH);
    }

    // ERROR
    {
        CRect g; m_grpError.GetWindowRect(&g); ScreenToClient(&g);

        int gx = g.left + pad;
        int gy = g.top + 30;
        int gw = g.Width() - pad * 2;

        m_ckCollectLogOnError.MoveWindow(gx, gy, gw, rowH); gy += rowH + gapY;
        m_ckAutoRestartFatal.MoveWindow(gx, gy, gw, rowH);
    }

    // Bottom buttons
    const int bh = (std::max)(30, fontH + 14);
    const int by = rc.bottom - 42;

    // 왼쪽: 다시읽기 + 저장
    const int bwOther = 90;
    const int bwSave = 100;

    int leftX = rc.left + pad;
    m_btReload.MoveWindow(leftX, by, bwOther, bh);

    leftX += bwOther + 10;
    m_btSave.MoveWindow(leftX, by, bwSave, bh);

    // 오른쪽: 닫기
    int rightX = rc.right - pad - bwOther;
    m_btClose.MoveWindow(rightX, by, bwOther, bh);
}

void CSettingsPopupWnd::UpdateEnableStates()
{
    int sel = m_cbBackupSchedule.GetCurSel();
    const bool needN = (sel == 3);
    m_lbBackupNDays.EnableWindow(needN);
    m_edBackupNDays.EnableWindow(needN);
}

void CSettingsPopupWnd::SetEditText(CEdit& e, const std::wstring& s)
{
    e.SetWindowTextW(s.c_str());
}

std::wstring CSettingsPopupWnd::GetEditText(const CEdit& e) const
{
    CString t;
    e.GetWindowText(t);
    return std::wstring(t.GetString());
}

void CSettingsPopupWnd::LoadFromSettings(const AppSettings& s)
{
    if (!m_createdControls)
        return;

    SetEditText(m_edConfigDir, s.configDir);
    SetEditText(m_edSettingDir, s.settingDir);
    SetEditText(m_edRecipeDir, s.recipeDir);
    SetEditText(m_edLogDir, s.logDir);
    SetEditText(m_edDbDir, s.dbDir);
    SetEditText(m_edVisionDir, s.visionDir);

    RebuildLanguageCombo(m_cbLanguage, s.settingDir, s.languageCode);

    m_ckAutoStart.SetCheck(s.autoStart ? BST_CHECKED : BST_UNCHECKED);
    m_ckRestoreLast.SetCheck(s.restoreLastState ? BST_CHECKED : BST_UNCHECKED);
    m_ckSingleInstance.SetCheck(s.singleInstance ? BST_CHECKED : BST_UNCHECKED);

    m_ckBackupOnChange.SetCheck(s.autoBackupOnChange ? BST_CHECKED : BST_UNCHECKED);

    int schIdx = 2;
    if (s.backupSchedule == L"NONE") schIdx = 0;
    else if (s.backupSchedule == L"ON_START") schIdx = 1;
    else if (s.backupSchedule == L"DAILY") schIdx = 2;
    else if (s.backupSchedule == L"EVERY_N_DAYS") schIdx = 3;
    m_cbBackupSchedule.SetCurSel(schIdx);

    {
        CString tmp;
        tmp.Format(_T("%d"), s.backupIntervalDays);
        m_edBackupNDays.SetWindowText(tmp);
        tmp.Format(_T("%d"), s.backupRetentionCount);
        m_edBackupRetention.SetWindowText(tmp);
    }

    int scaleIdx = 0;
    if (s.uiScale == 125) scaleIdx = 1;
    else if (s.uiScale == 150) scaleIdx = 2;
    m_cbUiScale.SetCurSel(scaleIdx);

    m_ckStartFullscreen.SetCheck(s.startFullscreen ? BST_CHECKED : BST_UNCHECKED);
    m_ckAlwaysOnTop.SetCheck(s.alwaysOnTop ? BST_CHECKED : BST_UNCHECKED);
    m_ckShowStatusBar.SetCheck(s.showStatusBar ? BST_CHECKED : BST_UNCHECKED);

    m_ckCollectLogOnError.SetCheck(s.collectLogOnError ? BST_CHECKED : BST_UNCHECKED);
    m_ckAutoRestartFatal.SetCheck(s.autoRestartFatal ? BST_CHECKED : BST_UNCHECKED);

    UpdateEnableStates();
}

AppSettings CSettingsPopupWnd::CollectSettings() const
{
    AppSettings s;

    s.configDir = GetEditText(m_edConfigDir);
    s.settingDir = GetEditText(m_edSettingDir);
    s.recipeDir = GetEditText(m_edRecipeDir);
    s.logDir = GetEditText(m_edLogDir);
    s.dbDir = GetEditText(m_edDbDir);
    s.visionDir = GetEditText(m_edVisionDir);

    {
        CString code;
        m_cbLanguage.GetWindowText(code);
        s.languageCode = std::wstring(code.GetString());
    }

    s.autoStart = (m_ckAutoStart.GetCheck() == BST_CHECKED);
    s.restoreLastState = (m_ckRestoreLast.GetCheck() == BST_CHECKED);
    s.singleInstance = (m_ckSingleInstance.GetCheck() == BST_CHECKED);

    s.autoBackupOnChange = (m_ckBackupOnChange.GetCheck() == BST_CHECKED);

    switch (m_cbBackupSchedule.GetCurSel())
    {
    case 0: s.backupSchedule = L"NONE"; break;
    case 1: s.backupSchedule = L"ON_START"; break;
    case 2: s.backupSchedule = L"DAILY"; break;
    case 3: s.backupSchedule = L"EVERY_N_DAYS"; break;
    default: s.backupSchedule = L"DAILY"; break;
    }

    {
        CString t;
        m_edBackupNDays.GetWindowText(t);
        s.backupIntervalDays = _ttoi(t);
        if (s.backupIntervalDays <= 0) s.backupIntervalDays = 7;

        m_edBackupRetention.GetWindowText(t);
        s.backupRetentionCount = _ttoi(t);
        if (s.backupRetentionCount <= 0) s.backupRetentionCount = 10;
    }

    int scaleIdx = m_cbUiScale.GetCurSel();
    s.uiScale = (scaleIdx == 1) ? 125 : (scaleIdx == 2) ? 150 : 100;

    s.startFullscreen = (m_ckStartFullscreen.GetCheck() == BST_CHECKED);
    s.alwaysOnTop = (m_ckAlwaysOnTop.GetCheck() == BST_CHECKED);
    s.showStatusBar = (m_ckShowStatusBar.GetCheck() == BST_CHECKED);

    s.collectLogOnError = (m_ckCollectLogOnError.GetCheck() == BST_CHECKED);
    s.autoRestartFatal = (m_ckAutoRestartFatal.GetCheck() == BST_CHECKED);

    return s;
}

void CSettingsPopupWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc; GetClientRect(&rc);

    dc.FillSolidRect(&rc, m_bg);

    // Bottom bar only
    const int bottomH = 56;
    CRect rcBottom(rc.left, rc.bottom - bottomH, rc.right, rc.bottom);
    dc.FillSolidRect(&rcBottom, m_panel);
    dc.FillSolidRect(rc.left, rcBottom.top, rc.Width(), 1, m_border);
}

BOOL CSettingsPopupWnd::OnEraseBkgnd(CDC*)
{
    return TRUE;
}

HBRUSH CSettingsPopupWnd::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_STATIC)
    {
        pDC->SetTextColor(m_text);
        pDC->SetBkMode(TRANSPARENT);
        return (HBRUSH)m_brBg;
    }

    if (nCtlColor == CTLCOLOR_EDIT)
    {
        pDC->SetTextColor(m_editText);
        pDC->SetBkColor(m_editBg);
        return (HBRUSH)m_brEdit;
    }

    // Do not override CTLCOLOR_BTN (checkbox/radio/buttons): let Windows draw
    return CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
}

void CSettingsPopupWnd::OnClose()
{
    HidePopup();
}

void CSettingsPopupWnd::OnBnClickedReload()
{
    if (m_services)
        m_services->Request(ActionType::SettingsReload);
}

void CSettingsPopupWnd::OnBnClickedSave()
{
    if (m_services)
        m_services->Request(ActionType::SettingsSave);
}

void CSettingsPopupWnd::OnBnClickedClose()
{
    HidePopup();
}

void CSettingsPopupWnd::OnBnClickedBrowse(UINT id)
{
    CEdit* target = nullptr;
    switch (id)
    {
    case IDC_BT_CONFIG_DIR:  target = &m_edConfigDir;  break;
    case IDC_BT_SETTING_DIR: target = &m_edSettingDir; break;
    case IDC_BT_RECIPE_DIR:  target = &m_edRecipeDir;  break;
    case IDC_BT_LOG_DIR:     target = &m_edLogDir;     break;
    case IDC_BT_DB_DIR:      target = &m_edDbDir;      break;
    case IDC_BT_VISION_DIR:  target = &m_edVisionDir;  break;
    default: break;
    }
    if (!target)
        return;

    CString cur;
    target->GetWindowText(cur);

    // 규약: DoModal 금지. 폴더 선택 모달을 직접 띄우지 않는다.
    // - 경로는 사용자가 직접 입력한다.
    // - 필요 시 Shell(MainFrm)에서 별도 UX(비모달)로 제공하도록 Ui Command로 요청한다.
    if (m_services)
    {
        AppCommand cmd;
        cmd.category = CommandCategory::Ui;
        cmd.cmd = (std::uint16_t)UiCmd::SettingsBrowseNotSupported;
        cmd.arg0 = (std::int32_t)id;
        m_services->Request(cmd);
    }
}

void CSettingsPopupWnd::OnCbnSelchangeBackupSchedule()
{
    UpdateEnableStates();
}


void CSettingsPopupWnd::OnEnSetfocusBackupNDays()
{
    if (GetParent() == nullptr)
        return;

    KeypadOpenParams* p = new KeypadOpenParams();
    p->hTarget = m_edBackupNDays.GetSafeHwnd();
    m_edBackupNDays.GetWindowRect(&p->rcAnchor);
    p->allowSign = false;      // days: positive only
    p->allowDecimal = false;   // days: integer only

    GetParent()->PostMessage(WM_APP_SHOW_KEYPAD, 0, reinterpret_cast<LPARAM>(p));
}

void CSettingsPopupWnd::OnEnSetfocusBackupRetention()
{
    if (GetParent() == nullptr)
        return;

    KeypadOpenParams* p = new KeypadOpenParams();
    p->hTarget = m_edBackupRetention.GetSafeHwnd();
    m_edBackupRetention.GetWindowRect(&p->rcAnchor);
    p->allowSign = false;      // count: positive only
    p->allowDecimal = false;   // count: integer only

    GetParent()->PostMessage(WM_APP_SHOW_KEYPAD, 0, reinterpret_cast<LPARAM>(p));
}
