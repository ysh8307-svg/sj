#include "pch.h"
#include "Interfaces/TextKeys.h"
#include "framework.h"
#include "afxdialogex.h"
#include "Vision_SJ.h"
#include "MainFrm.h"
#include "resource.h"

#include "App/Infra/Logger.h"
#include "App/Infra/LogCatalog.h"
#include "App/Infra/AppPaths.h"
#include "App/Shell/UiTextResolver.h"

#include <algorithm>
#include <vector>
#include <memory>
#include <windows.h>

// =========================================================
// 화면명(로그용)
// - 로그 Args는 짧은 텍스트만 사용한다.
// =========================================================
static const wchar_t* ScreenName(ScreenType t)
{
    switch (t)
    {
    case ScreenType::Home:    return L"Home";
    case ScreenType::InitSeq: return L"InitSeq";
    case ScreenType::Servo:   return L"Servo";
    case ScreenType::Recipe:  return L"Recipe";
    case ScreenType::Camera:  return L"Camera";
    default:                  return L"Unknown";
    }
}

// ---------------------------------------------------------
// MainFrm 로그/reqId 헬퍼
// ---------------------------------------------------------
std::uint32_t CMainFrame::NextUiReqId()
{
    // 0은 미사용 값으로 둔다.
    ++m_uiReqSeq;
    if (m_uiReqSeq == 0) ++m_uiReqSeq;
    return m_uiReqSeq;
}


std::map<CString, CString> CMainFrame::BuildTopBarTextMap() const
{
    std::map<CString, CString> out;

    // SettingsManager가 보유한 UI 텍스트 카탈로그에서 TopBar에 필요한 키만 해석해서 Push한다.
    const UiTextManager& catalog = m_settingsMgr.Text();

    auto Add = [&](TextKey k)
    {
        const wchar_t* key = TextKeyName(k);
        const std::wstring resolved = UiTextResolver::Resolve(catalog, key);
        out.emplace(CString(key), CString(resolved.c_str()));
    };

    // TopBarWnd에서 사용하는 Key 목록(버튼 라벨)
    Add(TextKey::BTN_MAIN);
    Add(TextKey::BTN_HOME);
    Add(TextKey::BTN_INIT);
    Add(TextKey::BTN_START);
    Add(TextKey::BTN_STOP);
    Add(TextKey::BTN_MOTOR);
    Add(TextKey::BTN_VISION);
    Add(TextKey::BTN_RECIPE);
    Add(TextKey::BTN_USER);
    Add(TextKey::BTN_LOG);
    Add(TextKey::BTN_SETTINGS);
    Add(TextKey::BTN_IO_MONITOR);
    Add(TextKey::BTN_MON1);
    Add(TextKey::BTN_MON2);
    Add(TextKey::BTN_EXIT);

    return out;
}

std::map<CString, CString> CMainFrame::BuildStatusBarTextMap() const
{
    std::map<CString, CString> out;

    const UiTextManager& catalog = m_settingsMgr.Text();

    auto Add = [&](const wchar_t* key)
    {
        const std::wstring resolved = UiTextResolver::Resolve(catalog, key);
        out.emplace(CString(key), CString(resolved.c_str()));
    };

    // StatusBarWnd에서 사용하는 Key 목록
    Add(L"SCR_MAIN");
    Add(L"SCR_INIT");
    Add(L"SCR_MOTOR");
    Add(L"SCR_RECIPE");
    Add(L"SCR_VISION");
    Add(L"STAT_OK");
    Add(L"STAT_FAIL");

    return out;
}

void CMainFrame::LogUiClick(const wchar_t* btnName)
{
    LogArgs a; a.Clear();
    a.Add(LogArg::FromText(btnName ? btnName : L""));
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_UI_CLICK, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
}

void CMainFrame::LogUiNav(ScreenType target, bool denied, const CString* denyReason, std::uint32_t reqId)
{
    LogArgs a; a.Clear();
    a.Add(LogArg::FromText(ScreenName(target)));
    if (denied && denyReason)
        a.Add(LogArg::FromText(*denyReason));

    LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = ScreenName(m_controller.GetSnapshot().activeScreen);

    Logger::Instance().Log(denied ? LogLevel::Warn : LogLevel::Info,
        denied ? LogKey::LOG_UI_NAV_DENIED : LogKey::LOG_UI_NAV_REQ,
        a, &ctx, __FILE__, __LINE__, __FUNCTION__);
}

void CMainFrame::LogUiAction(const wchar_t* actionName, std::uint32_t reqId)
{
    LogArgs a; a.Clear();
    a.Add(LogArg::FromText(actionName ? actionName : L""));
    LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = ScreenName(m_controller.GetSnapshot().activeScreen);
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a, &ctx, __FILE__, __LINE__, __FUNCTION__);
}


namespace
{
    // [Shell] 키오스크 기본 배치: 모니터 작업 영역(WorkArea)로 프레임을 확장한다.
    // - 해상도/좌표 하드코딩 금지
    // - 최소 Win32(SystemParametersInfoW)만 사용
    static void EnsureKioskWorkArea(CWnd* wnd)
    {
        if (!wnd || wnd->GetSafeHwnd() == nullptr)
            return;

        RECT wa{};
        if (!::SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0))
            return;

        const int w = (wa.right > wa.left) ? (wa.right - wa.left) : 0;
        const int h = (wa.bottom > wa.top) ? (wa.bottom - wa.top) : 0;
        if (w <= 0 || h <= 0)
            return;

        wnd->SetWindowPos(nullptr, wa.left, wa.top, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    }

    static void ForceHideDocViewForShell(CFrameWnd* frame)
    {
        if (!frame) return;
        CWnd* view = frame->GetActiveView();
        if (!view) return;

        // Doc/View는 UI로 사용하지 않는다. 입력/포커스/모달 Owner 혼선을 막기 위해
        // 강제로 비활성+숨김+0사이즈로 고정한다.
        view->EnableWindow(FALSE);
        view->ShowWindow(SW_HIDE);
        view->SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_HIDEWINDOW);
    }

    // [Shell] About: DoModal 금지 규약에 따라 AppMessageBoxWnd로만 표시한다.

    static CString CategoryToText(CommandCategory cat)
    {
        switch (cat)
        {
        case CommandCategory::System: return _T("SYSTEM");
        case CommandCategory::Servo:  return _T("SERVO");
        case CommandCategory::Recipe: return _T("RECIPE");
        case CommandCategory::Camera: return _T("CAMERA");
        case CommandCategory::Ui:     return _T("UI");
        default:                      return _T("UNKNOWN");
        }
    }
}


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_TIMER()
    ON_MESSAGE(WM_APP_SHOW_KEYPAD, &CMainFrame::OnAppShowKeypad)
    ON_MESSAGE(WM_APP_KEYPAD_RESULT, &CMainFrame::OnAppKeypadResult)
    ON_MESSAGE(WM_APP_MSGBOX_RESULT, &CMainFrame::OnAppMsgBoxResult)
    ON_WM_CLOSE()
    ON_WM_ERASEBKGND()
    ON_COMMAND(ID_APP_ABOUT, &CMainFrame::OnAppAbout)

    // 화면 이동
    ON_COMMAND(IDC_A_MAIN_HOME, &CMainFrame::OnCmdHome)
    ON_COMMAND(IDC_A_MAIN_RECIPE, &CMainFrame::OnCmdRecipe)
    ON_COMMAND(IDC_A_MAIN_VISION, &CMainFrame::OnCmdVision)
    ON_COMMAND(IDC_A_MAIN_MOTOR, &CMainFrame::OnCmdMotor)

    // 초기화/시작/정지
    ON_COMMAND(IDC_A_MAIN_INIT, &CMainFrame::OnCmdInit)
    ON_COMMAND(IDC_A_MAIN_START, &CMainFrame::OnCmdStart)
    ON_COMMAND(IDC_A_MAIN_STOP, &CMainFrame::OnCmdStop)

    // 사용자/로그(로그/히스토리 모두 수용)
    ON_COMMAND(IDC_A_MAIN_USER, &CMainFrame::OnCmdUser)
    ON_COMMAND(IDC_A_MAIN_LOG, &CMainFrame::OnCmdLog)
    ON_COMMAND(IDC_A_MAIN_HISTORY, &CMainFrame::OnCmdLog)

    // 설정
    ON_COMMAND(IDC_A_MAIN_SETTING, &CMainFrame::OnCmdSetting)

    // 모니터/종료
    ON_COMMAND(IDC_A_MAIN_MONITOR1, &CMainFrame::OnCmdMon1)
    ON_COMMAND(IDC_A_MAIN_MONITOR2, &CMainFrame::OnCmdMon2)
    ON_COMMAND(IDC_A_MAIN_EXIT, &CMainFrame::OnCmdExit)
END_MESSAGE_MAP()
// 메인 프레임 생성자: 서비스 객체 연결(AppController 등)과 기본 멤버 초기화

CMainFrame::CMainFrame() noexcept
    : m_controller(m_systemState, m_interlock, m_seq, m_servoMgr, m_settingsMgr)
{
}
// 메인 프레임 소멸자: 타이머 등 셸 리소스 정리

CMainFrame::~CMainFrame()
{
    // 3-Loop 규약: Servo 폴링 루프는 Service에서 종료 처리
    m_servoMgr.Shutdown();

    if (m_uiTimer != 0)
    {
        KillTimer(m_uiTimer);
        m_uiTimer = 0;
    }
}

// 표준 명령: About
// 규약: 모달 화면은 메인 프레임에서만 실행하며 소유자는 메인 프레임으로 고정한다.
void CMainFrame::OnAppAbout()
{
    // 규약: DoModal 금지. Shell(MainFrm) 단일 메시지 박스(AppMessageBoxWnd)만 사용한다.
    if (::GetCapture() != nullptr)
        ::ReleaseCapture();

    AppMessage m;
    m.msgId = 2100;
    m.severity = MsgSeverity::Info;
    m.buttons = MsgButtons::Ok;
    m.title = GetText(L"TITLE_ABOUT").c_str();
    m.text = GetText(L"MSG_ABOUT").c_str();
    m.src = _T("About");
    ShowAppMessage(m);
}
// [Shell] 프레임 윈도우 스타일(키오스크/프레임리스) 설정. 캡션/테두리 제거 및 플래시 방지 플래그 적용.

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CFrameWnd::PreCreateWindow(cs))
        return FALSE;

    // 프레임리스 키오스크 스타일
    cs.style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU |
        WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    cs.style |= WS_POPUP;
    cs.style |= WS_CLIPCHILDREN | WS_CLIPSIBLINGS; // 초기 플래시 방지

    return TRUE;
}
// [Shell] Shell 초기화 진입점. TopBar/StatusBar/Host 생성, 설정/언어 로드, Screen 생성·Bind·등록, 초기 화면 진입, UI Timer 시작.

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    // Shell: 메뉴 제거(산업 UI 기준)
    SetMenu(nullptr);
    DrawMenuBar();

    if (!m_topBar.CreateBar(this, 1001))     return -1;
    m_topBar.BindServices(this);
    if (!m_statusBar.CreateBar(this, 1003))  return -1;
    if (!m_host.CreateHost(this, 1002))      return -1;

    // 팝업 단일 인스턴스 호스트 바인딩
    m_popups.Bind(this, this, &m_topBar, &m_host);
    m_popups.BindTheme(&m_uiCtx.theme);

    // Role (현 단계: ADMIN 고정)
    m_systemState.SetRole(UserRole::Admin);

    // Settings + Language (applied on startup)
    // - config\app.ini is the single source of truth
    // - UI 언어 리소스는 settingDir\language\<CODE>.ini 에서만 로드한다.
    const bool settingsOk = m_settingsMgr.Initialize(AppPaths::DefaultAppIniPath());

    // UI 텍스트 키 누락 검증(산업 현장 디버깅 강제)
    // - 누락 정책(DEV/PROD)은 UiTextResolver에서 처리한다.
    // - 여기서는 누락을 로그로 반드시 남긴다.
    if (settingsOk)
    {
        const UiTextManager& c = m_settingsMgr.Text();
        for (const TextKey k : kAllTextKeys)
        {
            const wchar_t* name = TextKeyName(k);
            if (name == nullptr || name[0] == 0)
                continue;

            if (!c.Contains(std::wstring(name)))
            {
                LogArgs a; a.Clear();
                a.Add(LogArg::FromText(name));
                Logger::Instance().Log(LogLevel::Warn, LogKey::LOG_UI_TEXT_MISSING_KEY, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
            }
        }
    }

    // Resolve log directory from settings (empty => <exe>\logs)
    const std::wstring wLogDir = m_settingsMgr.GetLogDir();
    const CString logDir = wLogDir.empty() ? CString(_T("")) : CString(wLogDir.c_str());

    // Logger init (JSONL)
    // - If app.ini has [PATH] LogDir, use it; otherwise default to <exe>\logs
    Logger::Instance().Init(_T("Vision_Sj"), logDir);
    {
        LogArgs a; a.Clear();
        Logger::Instance().Log(LogLevel::Info, LogKey::LOG_SYS_APP_START, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
    }

    // Servo service init (HW open etc.)
    if (!m_servoMgr.Initialize())
    {
        LogArgs a; a.Clear();
        Logger::Instance().Log(LogLevel::Error, LogKey::LOG_SERVO_INIT_FAIL, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
        m_systemState.SetAlarm(true);
    }
    else
    {
        LogArgs a; a.Clear();
        Logger::Instance().Log(LogLevel::Info, LogKey::LOG_SERVO_INIT_OK, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
    }

    // UI 언어 리소스는 SettingsManager.Initialize()에서 로드한다.
    (void)settingsOk;

    // TopBar 텍스트 Push
    UiApply::ApplyTopBarText(m_topBar, BuildTopBarTextMap());

    // StatusBar 텍스트 Push
    UiApply::ApplyStatusBarText(m_statusBar, BuildStatusBarTextMap());

    // Servo axes config (JSON)
    {
        const auto& st = m_settingsMgr.Get();
        std::wstring fullJson = st.configDir;
        if (!fullJson.empty() && fullJson.back() != L'\\')
            fullJson += L"\\";
        fullJson += st.servoAxesJson;

        std::wstring err;
        if (!m_servoAxes.Load(fullJson, &err))
        {
            const std::wstring title = GetText(L"SERVO_ERR_AXES_LOAD_TITLE");
            const std::wstring base = GetText(L"SERVO_ERR_AXES_LOAD_FAIL");
            std::wstring msg = base;
            if (!err.empty())
            {
                msg += L"\n";
                msg += err;
            }

            CString log;
            log.Format(L"ServoAxes load failed: %s", err.c_str());
            {
                LogArgs a; a.Clear();
                a.Add(LogArg::FromText(err.c_str()));
                Logger::Instance().Log(LogLevel::Error, LogKey::LOG_SYS_SERVO_AXES_LOAD_FAIL, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
            }

            {
                AppMessage m;
                m.msgId = 1001;
                m.severity = MsgSeverity::Error;
                m.buttons = MsgButtons::Ok;
                m.title = title.c_str();
                m.text = msg.c_str();
                m.src = _T("ServoAxes");
                ShowAppMessage(m);
            }
        }
    }

    // Screens: host 하위에서 생성 + 인터페이스 주입
    // 중요: Screen이 CreateScreen() 내부에서 Txt(GetText)로 UI 문자열을 초기화하므로,
    //        반드시 Bind(services) 이후에 CreateScreen()을 호출해야 한다.
    m_home.Bind(this);
    m_initSeq.Bind(this);
    m_servo.Bind(this);
    m_recipe.Bind(this);
    m_camera.Bind(this);

    m_home.CreateScreen(&m_host);
    m_initSeq.CreateScreen(&m_host);
    m_servo.CreateScreen(&m_host);
    m_recipe.CreateScreen(&m_host);
    m_camera.CreateScreen(&m_host);


    // ScreenManager 단일 전환 경로
    m_screenMgr.SetHost(&m_host);
    m_screenMgr.Register(ScreenType::Home, &m_home);
    m_screenMgr.Register(ScreenType::InitSeq, &m_initSeq);
    m_screenMgr.Register(ScreenType::Servo, &m_servo);
    m_screenMgr.Register(ScreenType::Recipe, &m_recipe);
    m_screenMgr.Register(ScreenType::Camera, &m_camera);

    Navigate(ScreenType::Home);

    // UI Timer(단일 루프)
    if (m_uiTimer == 0)
        m_uiTimer = SetTimer(1, 1000, nullptr);

    // 키오스크 기본 배치(모니터 작업 영역)
    // - WS_POPUP 프레임은 최초 크기가 0일 수 있으므로 여기서 확정한다.
    EnsureKioskWorkArea(this);

    // 초기 레이아웃 동기화
    {
        CRect rc;
        GetClientRect(&rc);
        LayoutShell(rc.Width(), rc.Height());
    }

    // 즉시 페인트(플래시 방지)
    m_topBar.Invalidate(FALSE);
    m_topBar.UpdateWindow();
    m_statusBar.Invalidate(FALSE);
    m_statusBar.UpdateWindow();
    m_host.Invalidate(FALSE);
    m_host.UpdateWindow();

    return 0;
}
// [Shell] 리사이즈 이벤트. Shell 레이아웃(LayoutShell)만 갱신.

void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
    CFrameWnd::OnSize(nType, cx, cy);
    LayoutShell(cx, cy);
}
// [Shell] 배경 erase 최소화(흰색 플래시 방지). 고정 배경색으로 채우고 TRUE 반환.

BOOL CMainFrame::OnEraseBkgnd(CDC* pDC)
{
    if (!pDC) return TRUE;

    CRect rc;
    GetClientRect(&rc);

    // 기본 흰색 erase 방지
    pDC->FillSolidRect(&rc, m_uiCtx.theme.topBarBg);
    return TRUE;
}
// [Shell] TopBar/StatusBar/Host 배치 및 Z-order 정렬. Host 크기 변화 시 ScreenManager.ResizeAll 동기화.

void CMainFrame::LayoutShell(int cx, int cy)
{
    if (cx <= 0 || cy <= 0) return;

    const int topH = m_uiCtx.theme.topBarH;
    const int statusH = m_uiCtx.theme.statusBarH;

    const bool hasTop = (m_topBar.GetSafeHwnd() != nullptr);
    const bool hasStatus = (m_statusBar.GetSafeHwnd() != nullptr);
    const bool hasHost = (m_host.GetSafeHwnd() != nullptr);

    if (hasTop)
        m_topBar.MoveWindow(0, 0, cx, topH, TRUE);

    if (hasStatus)
        m_statusBar.MoveWindow(0, topH, cx, statusH, TRUE);

    if (hasHost)
    {
        int hostH = cy - (topH + statusH);
        if (hostH < 0) hostH = 0;
        m_host.MoveWindow(0, topH + statusH, cx, hostH, TRUE);
    }

    // Z-order
    if (hasTop)
        m_topBar.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    if (hasStatus)
        m_statusBar.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    if (hasHost)
    {
        m_host.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        ForceHideDocViewForShell(this);
    }

    if (hasHost)
    {
        CRect rcHost;
        m_host.GetClientRect(&rcHost);
        m_screenMgr.ResizeAll(rcHost);
    }
}
// [Shell] 단일 UI 루프 트리거. Timer tick에서 PushUiUpdate로 Snapshot을 화면에 Push.

void CMainFrame::OnTimer(UINT_PTR id)
{
    if (id == m_uiTimer)
    {
        PushUiUpdate();
    }

    CFrameWnd::OnTimer(id);

}
// [Shell] StateSnapshot 생성(AppController) → TopBar/StatusBar/현재 Screen으로 Push(표시 전용 갱신).

void CMainFrame::PushUiUpdate()
{
    const StateSnapshot ss = GetSnapshot();

    // StatusBar의 lastCmd 문자열은 Shell(MainFrm)에서만 해석한다.
    // - Screen/StatusBar는 문자열 생성/포맷 금지
    CString lastCmdText;
    if (ss.lastCmd.seq != 0)
    {
        const UiTextManager& catalog = m_settingsMgr.Text();
        const CString okText(UiTextResolver::Resolve(catalog, L"STAT_OK").c_str());
        const CString failText(UiTextResolver::Resolve(catalog, L"STAT_FAIL").c_str());

        CString base = LogCatalog::Format(ss.lastCmd.key, ss.lastCmd.args);

        CString rid;
        if (ss.lastCmd.reqId != 0)
            rid.Format(L"#%u ", ss.lastCmd.reqId);

        if (ss.lastCmd.ok)
        {
            lastCmdText.Format(L"%s%s %s", (LPCTSTR)rid, (LPCTSTR)base, (LPCTSTR)okText);
        }
        else if (ss.lastCmd.hasReason)
        {
            CString reason = LogCatalog::Format(ss.lastCmd.reasonKey, ss.lastCmd.reasonArgs);
            lastCmdText.Format(L"%s%s %s - %s", (LPCTSTR)rid, (LPCTSTR)base, (LPCTSTR)failText, (LPCTSTR)reason);
        }
        else
        {
            lastCmdText.Format(L"%s%s %s", (LPCTSTR)rid, (LPCTSTR)base, (LPCTSTR)failText);
        }
    }

    m_topBar.UpdateUi(ss);
    m_statusBar.UpdateUi(ss, lastCmdText);

    if (auto cur = m_screenMgr.Current())
        cur->Update(ss);
}
// [Shell] 종료 처리. Timer 정지 및 이벤트 로그 기록 후 프레임 종료.

void CMainFrame::OnClose()
{
    // 3-Loop 규약: Servo 폴링 루프는 Service에서 종료 처리
    m_servoMgr.Shutdown();

    if (m_uiTimer != 0)
    {
        KillTimer(m_uiTimer);
        m_uiTimer = 0;
    }

    {
        LogArgs a; a.Clear();
        Logger::Instance().Log(LogLevel::Info, LogKey::LOG_SYS_APP_CLOSE, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
    }
    CFrameWnd::OnClose();
}


// ===== PopupHost wrappers (Shell-only) =====
void CMainFrame::ShowAppMessage(const AppMessage& m)
{
    m_popups.ShowAppMessage(m);
}

LRESULT CMainFrame::OnAppMsgBoxResult(WPARAM wParam, LPARAM lParam)
{
    return m_popups.OnAppMsgBoxResult(wParam, lParam);
}

// ===== IAppServices =====
// [IAppServices] 화면 전환 단일 경로. Gate 정책 확인 후 AppController/ScreenManager에 전환 반영 및 로그 기록.
void CMainFrame::Navigate(ScreenType target)
{
    const std::uint32_t reqId = NextUiReqId();

    CString deny;
    if (!CheckGateForNavigate(target, deny))
    {
        { AppMessage m; m.msgId = 2001; m.severity = MsgSeverity::Warning; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_WARNING").c_str(); m.text = GetText(L"MSG_GATE_ADMIN_REQUIRED").c_str(); m.src = _T("Gate"); ShowAppMessage(m); }
        LogUiNav(target, true, &deny, reqId);
        return;
    }

    LogUiNav(target, false, nullptr, reqId);

    m_controller.SetActiveScreen(target);
    m_screenMgr.SwitchTo(target);

}
// [IAppServices] 제어 요청 단일 경로. Gate 정책 확인 후 Service(AppController/SettingsStore)에 요청 전달 및 결과 처리.

void CMainFrame::Request(ActionType action)
{
    const std::uint32_t reqId = NextUiReqId();

    CString deny;
    if (!CheckGateForRequest(action, deny))
    {
        { AppMessage m; m.msgId = 2001; m.severity = MsgSeverity::Warning; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_WARNING").c_str(); m.text = GetText(L"MSG_GATE_ADMIN_REQUIRED").c_str(); m.src = _T("Gate"); ShowAppMessage(m); }

        LogArgs a; a.Clear();
        a.Add(LogArg::FromText(L"ACTION"));
        a.Add(LogArg::FromText(deny));
        LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = ScreenName(m_controller.GetSnapshot().activeScreen);
        Logger::Instance().Log(LogLevel::Warn, LogKey::LOG_UI_REQ_DENIED, a, &ctx, __FILE__, __LINE__, __FUNCTION__);
        return;
    }

    // action name (log)
    const wchar_t* actionName = L"UNKNOWN";
    switch (action)
    {
    case ActionType::Init: actionName = L"INIT"; break;
    case ActionType::StartCycle: actionName = L"START"; break;
    case ActionType::StopCycle: actionName = L"STOP"; break;
    case ActionType::SettingsReload: actionName = L"SETTINGS_RELOAD"; break;
    case ActionType::SettingsSave: actionName = L"SETTINGS_SAVE"; break;
    default: break;
    }
    LogUiAction(actionName, reqId);

    const wchar_t* screenNow = ScreenName(m_controller.GetSnapshot().activeScreen);

    // Controller 처리(TopBar 정책)
    if (action == ActionType::Init || action == ActionType::StartCycle || action == ActionType::StopCycle)
    {
        m_controller.Request(action, reqId, screenNow);
        return;
    }

    // Settings 계열은 Controller 단일 진입점에서 처리한다.
    // - Shell(MainFrm)은 UI 입력/표시(팝업, 메시지)만 담당하고 파일 I/O/정책은 Service로 이관한다.
    if (action == ActionType::SettingsReload)
    {
        const bool ok = m_controller.HandleSettingsReload(reqId, screenNow);
        if (ok)
        {
            // UI 반영은 Shell에서 수행한다(표시 전용).
            UiApply::ApplyTopBarText(m_topBar, BuildTopBarTextMap());
            UiApply::ApplyStatusBarText(m_statusBar, BuildStatusBarTextMap());
            UiApply::InvalidateIfValid(&m_statusBar);
            UiApply::InvalidateIfValid(&m_host);
        }
        else
        {
            AppMessage m; m.msgId = 2002; m.severity = MsgSeverity::Warning; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_WARNING").c_str(); m.text = GetText(L"MSG_SETTINGS_RELOAD_FAIL").c_str(); m.src = _T("Settings"); ShowAppMessage(m);
        }
        return;
    }

    if (action == ActionType::SettingsSave)
    {
        // UI(팝업)에서 입력된 값을 수집하는 것은 Shell의 표시 책임 범위로 허용한다.
        const AppSettings s = m_popups.CollectSettingsFromPopup();
        const bool ok = m_controller.HandleSettingsSave(s, reqId, screenNow);

        if (ok)
        {
            UiApply::ApplyTopBarText(m_topBar, BuildTopBarTextMap());
            UiApply::ApplyStatusBarText(m_statusBar, BuildStatusBarTextMap());
            UiApply::InvalidateIfValid(&m_statusBar);
            UiApply::InvalidateIfValid(&m_host);

            AppMessage m; m.msgId = 2003; m.severity = MsgSeverity::Info; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_INFO").c_str(); m.text = GetText(L"MSG_SETTINGS_SAVED_RESTART").c_str(); m.src = _T("Settings"); ShowAppMessage(m);
        }
        else
        {
            AppMessage m; m.msgId = 2004; m.severity = MsgSeverity::Warning; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_WARNING").c_str(); m.text = GetText(L"MSG_SETTINGS_SAVE_FAIL").c_str(); m.src = _T("Settings"); ShowAppMessage(m);
        }
        return;
    }
}


void CMainFrame::Request(const AppCommand& cmd)
{
    // Shell은 "전달"만 수행한다.
    // 단, UI 계열 커맨드는 Shell(MainFrm)이 직접 처리한다. (모달/Owner/표시 정책 단일화)
    if (cmd.category == CommandCategory::Ui)
    {
        // TopBar 등의 UI 입력은 UiCmd로 전달되며, Shell(MainFrm)이 단일로 처리한다.
        // - Screen/TopBar/Popup에서 직접 모달/종료/모니터 이동을 호출하지 않도록 강제.
        const UiCmd ui = (UiCmd)cmd.cmd;

        switch (ui)
        {
        case UiCmd::SettingsBrowseNotSupported:
        {
            // 규약: DoModal 금지. Shell에서 안내 메시지로만 처리한다.
            AppMessage m;
            m.msgId = 2201;
            m.severity = MsgSeverity::Info;
            m.buttons = MsgButtons::Ok;
            m.title = GetText(L"TITLE_INFO").c_str();
            m.text = GetText(L"MSG_PATH_BROWSE_NOT_SUPPORTED").c_str();
            m.src = _T("Settings");
            ShowAppMessage(m);
            return;
        }
        case UiCmd::User:     OnCmdUser();   return;
        case UiCmd::Log:      OnCmdLog();    return;
        case UiCmd::Setting:  OnCmdSetting(); return;
        case UiCmd::IoMonitor: OnCmdIoMonitor(); return;
        case UiCmd::Monitor1: OnCmdMon1();   return;
        case UiCmd::Monitor2: OnCmdMon2();   return;
        case UiCmd::Exit:     OnCmdExit();   return;
        default:
            break;
        }
    }

    // 나머지는 AppController로 전달
    // - 로그/결과 기록은 AppController(SystemState lastCmd) + Logger로 일원화한다.
    m_controller.Request(cmd);
}

// [IAppServices] 현재 상태 스냅샷 조회. (단일 판단 지점: AppController)

StateSnapshot CMainFrame::GetSnapshot() const
{
    return m_controller.GetSnapshot();
}
// [IAppServices] 다국어 문자열 조회. Shell(MainFrm) 단일 지점에서 Key->표시 문자열 해석.


std::wstring CMainFrame::GetText(TextKey key) const
{
    // UI 문자열 해석은 Shell(MainFrm) 단일 지점에서만.
    // - TextKey(계약) 기반 경로가 표준이다.
    return UiTextResolver::Resolve(m_settingsMgr.Text(), key);
}

std::wstring CMainFrame::GetText(const std::wstring& key) const
{
    // UI 문자열 해석은 Shell(MainFrm) 단일 지점에서만.
    // - 실제 정책/정규화/누락 처리 구현은 UiTextResolver로 이관한다.
    return UiTextResolver::Resolve(m_settingsMgr.Text(), key);
}


const ServoAxesConfig* CMainFrame::GetServoAxesConfig() const
{
    return m_servoAxes.Get();
}

// ===== Commands from TopBar =====
// [TopBar Command] HOME 버튼 → Navigate(Home)
void CMainFrame::OnCmdHome() { Navigate(ScreenType::Home); }
void CMainFrame::OnCmdInit() { Request(ActionType::Init); }
void CMainFrame::OnCmdStart() { Request(ActionType::StartCycle); }
// [TopBar Command] STOP 버튼 → Request(StopCycle)
void CMainFrame::OnCmdStop() { Request(ActionType::StopCycle); }
void CMainFrame::OnCmdMotor() { Navigate(ScreenType::Servo); }
void CMainFrame::OnCmdRecipe() { Navigate(ScreenType::Recipe); }
// [TopBar Command] VISION 버튼 → Navigate(Camera)
void CMainFrame::OnCmdVision() { Navigate(ScreenType::Camera); }

void CMainFrame::OnCmdUser()
{
    LogUiClick(L"USER");
    { AppMessage m; m.msgId = 2005; m.severity = MsgSeverity::Info; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_INFO").c_str(); m.text = GetText(L"MSG_UI_NOT_IMPLEMENTED").c_str(); m.src = _T("UI"); ShowAppMessage(m); }
}
// [TopBar Command] LOG/HISTORY 버튼 핸들러(현재 미구현 안내)

void CMainFrame::OnCmdLog()
{
    LogUiClick(L"LOG");
    { AppMessage m; m.msgId = 2005; m.severity = MsgSeverity::Info; m.buttons = MsgButtons::Ok; m.title = GetText(L"TITLE_INFO").c_str(); m.text = GetText(L"MSG_UI_NOT_IMPLEMENTED").c_str(); m.src = _T("UI"); ShowAppMessage(m); }
}
// [TopBar Command] SETTINGS 버튼. Settings 팝업 토글(열기: Load→Reposition→Show / 닫기: Hide).

void CMainFrame::OnCmdSetting()
{
    LogUiClick(L"SETTING");

    m_popups.ToggleSettingsPopup(m_settingsMgr.Get());
}

void CMainFrame::OnCmdIoMonitor()
{
    LogUiClick(L"IO");
    m_popups.ToggleIoPopup();
}
// [TopBar Command] MON1 버튼. 지정 모니터(0)로 프레임 이동.

void CMainFrame::OnCmdMon1()
{
    LogUiClick(L"MON1");
    MoveToMonitor(0);
}
// [TopBar Command] MON2 버튼. 지정 모니터(1)로 프레임 이동.

void CMainFrame::OnCmdMon2()
{
    LogUiClick(L"MON2");
    MoveToMonitor(1);
}
// [TopBar Command] EXIT 버튼. 종료 확인 후 WM_CLOSE 전송.

void CMainFrame::OnCmdExit()
{
    LogUiClick(L"EXIT");
    if (m_popups.IsExitConfirmPending())
        return;

    AppMessage m;
    m.msgId = 3001;
    m.severity = MsgSeverity::Question;
    m.buttons = MsgButtons::YesNo;
    m.title = GetText(L"TITLE_CONFIRM").c_str();
    m.text = GetText(L"MSG_EXIT_CONFIRM").c_str();
    m.src = _T("Exit");
    m_popups.SetExitConfirmPending(true);
    ShowAppMessage(m);
}

// ===== Gate policy (Shell) =====
// [Shell Gate] 화면 전환 권한/상태 정책 검사(ADMIN/STOP 조건 등). 실패 시 denyReason 세팅.
bool CMainFrame::CheckGateForNavigate(ScreenType target, CString& denyReason) const
{
    const StateSnapshot ss = m_controller.GetSnapshot();

    const bool isAdmin = (ss.role == UserRole::Admin);
    const bool isStopped = (!ss.isRunning);

    // Policy:
    // - RECIPE / VISION: STOP + ADMIN
    // - MOTOR: ADMIN
    switch (target)
    {
    case ScreenType::Recipe:
    case ScreenType::Camera:
        if (!isAdmin || !isStopped)
        {
            if (!isAdmin)
                denyReason = _T("ADMIN_REQUIRED");
            else
                denyReason = _T("STOP_REQUIRED");
            return false;
        }
        return true;

    case ScreenType::Servo:
        if (!isAdmin)
        {
            denyReason = _T("ADMIN_REQUIRED");
            return false;
        }
        return true;

    default:
        denyReason.Empty();
        return true;
    }
}
// [Shell Gate] 제어 요청 권한/상태 정책 검사(현재는 통과). 확장 포인트.
bool CMainFrame::CheckGateForRequest(ActionType action, CString& denyReason) const
{
    (void)action;
    denyReason.Empty();
    return true;
}

// ===== Monitor move =====
// [Shell] 모니터 열거용 임시 컨텍스트(WorkArea 목록 수집).
struct MonitorEnumCtx
{
    std::vector<MONITORINFOEX> list;
};

// [Shell] EnumDisplayMonitors 콜백: 모니터 WorkArea(rcWork) 정보를 수집.
static BOOL CALLBACK EnumMonProc(HMONITOR hMon, HDC, LPRECT, LPARAM lp)
{
    MonitorEnumCtx* ctx = reinterpret_cast<MonitorEnumCtx*>(lp);
    MONITORINFOEX mi{};
    mi.cbSize = sizeof(mi);
    if (::GetMonitorInfo(hMon, &mi))
        ctx->list.push_back(mi);
    return TRUE;
}
// [Shell] 프레임을 지정 모니터 WorkArea로 이동. 이동 후 Settings 팝업 위치 재조정.

void CMainFrame::MoveToMonitor(int monitorIndex)
{
    MonitorEnumCtx ctx;
    ::EnumDisplayMonitors(nullptr, nullptr, EnumMonProc, (LPARAM)&ctx);
    if (ctx.list.empty()) return;

    const int maxIdx = (int)ctx.list.size() - 1;
    if (monitorIndex < 0) monitorIndex = 0;
    if (monitorIndex > maxIdx) monitorIndex = maxIdx;

    const RECT r = ctx.list[monitorIndex].rcWork;

    SetWindowPos(nullptr,
        r.left, r.top,
        r.right - r.left,
        r.bottom - r.top,
        SWP_NOZORDER | SWP_NOACTIVATE);
    m_popups.RepositionSettingsPopup();
}
// [Shell] Doc/View를 실제 UI로 쓰지 않기 위한 처리. 활성 View 숨김.

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
    BOOL ok = CFrameWnd::OnCreateClient(lpcs, pContext);
    if (ok)
    {
        ForceHideDocViewForShell(this);
    }
    return ok;
}
// [Shell Message] WM_APP_SHOW_KEYPAD 수신. 타겟(Edit) Anchor 기준으로 키패드 팝업을 작업영역 내 자동 배치 후 표시.

LRESULT CMainFrame::OnAppShowKeypad(WPARAM wParam, LPARAM lParam)
{
    return m_popups.OnShowKeypad(wParam, lParam);
}
// [Shell Message] WM_APP_KEYPAD_RESULT 수신. OK면 타겟에 값 반영, Cancel이면 무변경. (포커스 복귀는 필요 시에만)


LRESULT CMainFrame::OnAppKeypadResult(WPARAM wParam, LPARAM lParam)
{
    return m_popups.OnKeypadResult(wParam, lParam);
}
