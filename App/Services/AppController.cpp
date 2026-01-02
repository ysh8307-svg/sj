#include "pch.h"
#include <Windows.h>
#include <atomic>
#include "AppController.h"
#include "App/Infra/Logger.h"
#include "App/Infra/LogCatalog.h"
#include "Interfaces/AppCommand.h"

// =========================================================
// 요청 트레이싱
// - UI 요청과 실행 결과를 reqId로 묶어 현장 디버깅을 단순화한다.
// =========================================================
static std::atomic<std::uint32_t> g_reqId{ 0 };

static std::uint32_t NextReqId(std::uint32_t preferred)
{
    if (preferred != 0)
        return preferred;
    return ++g_reqId;
}

static const wchar_t* ServoCmdNameText(ServoCmd c)
{
    switch (c)
    {
    case ServoCmd::On:         return L"On";
    case ServoCmd::Off:        return L"Off";
    case ServoCmd::Stop:       return L"Stop";
    case ServoCmd::Emg:        return L"Emg";
    case ServoCmd::Home:       return L"Home";
    case ServoCmd::JogPlus:    return L"JogPlus";
    case ServoCmd::JogMinus:   return L"JogMinus";
    case ServoCmd::SetJogSpeed:return L"SetJogSpeed";
    case ServoCmd::MoveStart:  return L"MoveStart";
    case ServoCmd::MoveStop:   return L"MoveStop";
    default:                   return L"Unknown";
    }
}

static const wchar_t* ActionNameText(ActionType a)
{
    switch (a)
    {
    case ActionType::Init:           return L"INIT";
    case ActionType::StartCycle:     return L"START";
    case ActionType::StopCycle:      return L"STOP";
    case ActionType::SettingsReload: return L"SETTINGS_RELOAD";
    case ActionType::SettingsSave:   return L"SETTINGS_SAVE";
    default:                         return L"UNKNOWN";
    }
}

bool AppController::HandleSettingsReload(std::uint32_t reqId, const wchar_t* screen)
{
    const char* kFunc = "AppController::HandleSettingsReload";

    LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = screen;
    LogArgs a; a.Clear(); a.Add(LogArg::FromText(L"SETTINGS_RELOAD"));
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a, &ctx, __FILE__, __LINE__, kFunc);

    const bool ok = m_settings.Reload();
    LogArgs r; r.Clear();

    if (ok)
    {
        // 설정 값에 따른 Logger 경로 반영(현장 디버깅 경로 안정화)
        const std::wstring w = m_settings.GetLogDir();
        const CString dir = w.empty() ? CString(_T("")) : CString(w.c_str());
        Logger::Instance().SetLogDir(dir);

        Logger::Instance().LogResult(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a,
            true, false, LogKey::LOG_COMMON_FAIL_NO_REASON, r, &ctx, __FILE__, __LINE__, kFunc);
        return true;
    }

    Logger::Instance().LogResult(LogLevel::Warn, LogKey::LOG_UI_REQ_ACTION, a,
        false, true, LogKey::LOG_CFG_SETTINGS_RELOAD_FAIL_REASON, r, &ctx, __FILE__, __LINE__, kFunc);
    return false;
}

bool AppController::HandleSettingsSave(const AppSettings& s, std::uint32_t reqId, const wchar_t* screen)
{
    const char* kFunc = "AppController::HandleSettingsSave";

    LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = screen;
    LogArgs a; a.Clear(); a.Add(LogArg::FromText(L"SETTINGS_SAVE"));
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a, &ctx, __FILE__, __LINE__, kFunc);

    const bool ok = m_settings.Save(s);
    LogArgs r; r.Clear();

    if (ok)
    {
        const std::wstring w = m_settings.GetLogDir();
        const CString dir = w.empty() ? CString(_T("")) : CString(w.c_str());
        Logger::Instance().SetLogDir(dir);

        Logger::Instance().LogResult(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a,
            true, false, LogKey::LOG_COMMON_FAIL_NO_REASON, r, &ctx, __FILE__, __LINE__, kFunc);
        return true;
    }

    Logger::Instance().LogResult(LogLevel::Warn, LogKey::LOG_UI_REQ_ACTION, a,
        false, true, LogKey::LOG_CFG_SETTINGS_SAVE_FAIL_REASON, r, &ctx, __FILE__, __LINE__, kFunc);
    return false;
}

void AppController::Request(ActionType action)
{
    Request(action, 0, nullptr);
}

void AppController::Request(ActionType action, std::uint32_t reqId, const wchar_t* screen)
{
    // NOTE: 기존 ActionType 경로는 TopBar(System) 용으로 유지한다.
    //       버튼 폭증 방지를 위해 장치/페이지 기능은 AppCommand 경로로 이관한다.

    LogArgs a; a.Clear();
    a.Add(LogArg::FromText(ActionNameText(action)));
    LogContext ctx; ctx.reqId = reqId; ctx.axis = -1; ctx.screen = screen;
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_UI_REQ_ACTION, a,
        (reqId != 0 || screen != nullptr) ? &ctx : nullptr,
        __FILE__, __LINE__, __FUNCTION__);

    switch (action)
    {
    case ActionType::Init:
        // 현재는 로그만(기존 베이스 동작 유지)
        // TODO: Init 시퀀스가 구현되면 SequenceManager로 위임
        return;

    case ActionType::StartCycle:
    case ActionType::StopCycle:
        // Start/Stop은 기존 베이스에서 log only 처리(TopBar 정책)
        return;

    case ActionType::SettingsReload:
    case ActionType::SettingsSave:
        // Settings 처리는 Shell(MainFrm)에서 팝업/INI 저장을 수행(기존 정책 유지)
        return;

    default:
        return;
    }
}

void AppController::Request(const AppCommand& cmd)
{
    // 요청-결과 묶기(현장 디버깅 강제)
    const std::uint32_t reqId = NextReqId(cmd.reqId);

    // 최소 로그(요청)
    // - cmdName + a0 + a1
    LogContext ctx;
    ctx.reqId = reqId;
    ctx.axis = (cmd.category == CommandCategory::Servo) ? cmd.arg0 : -1;
    ctx.screen = (cmd.category == CommandCategory::Servo) ? L"Servo" : nullptr;

    LogArgs a; a.Clear();
    if (cmd.category == CommandCategory::Servo)
        a.Add(LogArg::FromText(ServoCmdNameText((ServoCmd)cmd.cmd)));
    else
        a.Add(LogArg::FromI64((int)cmd.cmd));
    a.Add(LogArg::FromI64(cmd.arg0));
    a.Add(LogArg::FromI64(cmd.arg1));
    Logger::Instance().Log(LogLevel::Info, LogKey::LOG_SERVO_CMD_REQ, a, &ctx, __FILE__, __LINE__, __FUNCTION__);

    switch (cmd.category)
    {
    case CommandCategory::Servo:
        HandleServoCommand(cmd, reqId);
        return;

    default:
    {
        LogArgs aa; aa.Clear();
        Logger::Instance().Log(LogLevel::Warn, LogKey::LOG_COMMON_NOT_IMPLEMENTED, aa, nullptr, __FILE__, __LINE__, __FUNCTION__);
    }
    return;
    }
}

void AppController::HandleServoCommand(const AppCommand& cmd)
{
    HandleServoCommand(cmd, 0);
}

void AppController::HandleServoCommand(const AppCommand& cmd, std::uint32_t reqId)
{
    const char* kFunc = "AppController::HandleServoCommand";

    LogContext ctx;
    ctx.reqId = reqId;
    ctx.axis = cmd.arg0;
    ctx.screen = L"Servo";

    // 공통 정책: 인터락 우선
    if (!m_interlock.IsOk())
    {
        LogArgs aa; aa.Clear();
        const auto seq = Logger::Instance().LogResult(LogLevel::Warn, LogKey::LOG_SERVO_CMD_BLOCKED_INTERLOCK, aa,
            false, false, LogKey::LOG_COMMON_NOT_IMPLEMENTED, aa, &ctx, __FILE__, __LINE__, kFunc);

        LastCommandRecord r;
        r.ok = false;
        r.key = LogKey::LOG_SERVO_CMD_BLOCKED_INTERLOCK;
        r.args = aa;
        r.reqId = reqId;
        r.hasReason = true;
        r.reasonKey = LogKey::LOG_SERVO_CMD_BLOCKED_INTERLOCK;
        r.reasonArgs = aa;
        r.seq = seq;

        m_state.SetAlarm(true);
        m_state.SetLastCommand(r);
        return;
    }

    auto SetOk = [&](LogKey k, const LogArgs& args)
    {
        LastCommandRecord r;
        r.ok = true;
        r.key = k;
        r.args = args;
        r.reqId = reqId;
        r.hasReason = false;
        r.seq = Logger::Instance().LogResult(LogLevel::Info, k, args, true, false, LogKey::LOG_COMMON_NOT_IMPLEMENTED, args,
            &ctx, __FILE__, __LINE__, kFunc);
        m_state.SetLastCommand(r);
    };

    auto SetFail = [&](LogKey k, const LogArgs& args, LogKey reasonKey)
    {
        LogArgs empty; empty.Clear();
        LastCommandRecord r;
        r.ok = false;
        r.key = k;
        r.args = args;
        r.reqId = reqId;
        r.hasReason = true;
        r.reasonKey = reasonKey;
        r.reasonArgs = empty;
        r.seq = Logger::Instance().LogResult(LogLevel::Error, k, args, false, true, reasonKey, empty,
            &ctx, __FILE__, __LINE__, kFunc);

        m_state.SetLastCommand(r);
        m_state.SetAlarm(true);
    };

    switch ((ServoCmd)cmd.cmd)
    {
    case ServoCmd::On:
        if (m_state.Snapshot().servoOn)
        {
            LogArgs aa; aa.Clear();
            Logger::Instance().Log(LogLevel::Info, LogKey::LOG_SERVO_ON_IGNORED_ALREADY_ON, aa, &ctx, __FILE__, __LINE__, kFunc);
            SetOk(LogKey::LOG_SERVO_ON_OK, aa);
            return;
        }

        if (!m_servo.RequestServoOn())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_ON_FAIL, aa, LogKey::LOG_SERVO_ON_FAIL);
            return;
        }

        m_state.SetServoOn(true);
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_ON_OK, aa);
        }
        return;

    case ServoCmd::Off:
        if (!m_servo.RequestServoOff())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_OFF_FAIL, aa, LogKey::LOG_SERVO_OFF_FAIL);
            return;
        }
        m_state.SetServoOn(false);
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_OFF_OK, aa);
        }
        return;

    case ServoCmd::Stop:
        if (!m_servo.RequestStop())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_STOP_FAIL, aa, LogKey::LOG_SERVO_STOP_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_STOP_OK, aa);
        }
        return;

    case ServoCmd::Emg:
        if (!m_servo.RequestEmgStop())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_EMG_FAIL, aa, LogKey::LOG_SERVO_EMG_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_EMG_OK, aa);
        }
        return;

    case ServoCmd::Home:
        if (!m_servo.RequestHome())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_HOME_FAIL, aa, LogKey::LOG_SERVO_HOME_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_HOME_OK, aa);
        }
        return;

    case ServoCmd::JogPlus:
        if (!m_servo.RequestJogPlus(cmd.arg0))
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetFail(LogKey::LOG_SERVO_JOGP_FAIL, aa, LogKey::LOG_SERVO_JOGP_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetOk(LogKey::LOG_SERVO_JOGP_OK, aa);
        }
        return;

    case ServoCmd::JogMinus:
        if (!m_servo.RequestJogMinus(cmd.arg0))
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetFail(LogKey::LOG_SERVO_JOGM_FAIL, aa, LogKey::LOG_SERVO_JOGM_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetOk(LogKey::LOG_SERVO_JOGM_OK, aa);
        }
        return;

    case ServoCmd::SetJogSpeed:
        if (!m_servo.RequestSetJogSpeed(cmd.arg0))
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetFail(LogKey::LOG_SERVO_SET_JOGSPD_FAIL, aa, LogKey::LOG_SERVO_SET_JOGSPD_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            SetOk(LogKey::LOG_SERVO_SET_JOGSPD_OK, aa);
        }
        return;

    case ServoCmd::MoveStart:
        if (!m_servo.RequestMoveStart(cmd.arg0, cmd.arg1))
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            aa.Add(LogArg::FromI64(cmd.arg1));
            SetFail(LogKey::LOG_SERVO_MOVE_START_FAIL, aa, LogKey::LOG_SERVO_MOVE_START_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            aa.Add(LogArg::FromI64(cmd.arg0));
            aa.Add(LogArg::FromI64(cmd.arg1));
            SetOk(LogKey::LOG_SERVO_MOVE_START_OK, aa);
        }
        return;

    case ServoCmd::MoveStop:
        if (!m_servo.RequestMoveStop())
        {
            LogArgs aa; aa.Clear();
            SetFail(LogKey::LOG_SERVO_MOVE_STOP_FAIL, aa, LogKey::LOG_SERVO_MOVE_STOP_FAIL);
            return;
        }
        {
            LogArgs aa; aa.Clear();
            SetOk(LogKey::LOG_SERVO_MOVE_STOP_OK, aa);
        }
        return;

    default:
    {
        LogArgs aa; aa.Clear();
        SetFail(LogKey::LOG_COMMON_NOT_IMPLEMENTED, aa, LogKey::LOG_COMMON_NOT_IMPLEMENTED);
    }
    return;
    }
}

StateSnapshot AppController::GetSnapshot() const
{
    StateSnapshot ss = m_state.Snapshot();
    ss.interlockOk = m_interlock.IsOk();

    // HW feedback (base): reflect ServoManager polled state if available.
    // NOTE: UI must render snapshot only.
    const auto st = m_servo.GetStatus();
    ss.servoOn = st.servoOn;
    ss.servoReady = st.ready;
    ss.servoAlarmCode = st.alarmCode;
    ss.hasAlarm = ss.hasAlarm || st.hasAlarm;

    // =========================================================
    // UI policy (TopBar)
    // - View는 "대입"만 수행한다.
    // - 정책은 Controller(Service)에서 단일 결정한다.
    // =========================================================
    // 기본값: 전부 enabled, checked=false
    for (auto& b : ss.topBar.btn)
    {
        b.enabled = true;
        b.checked = false;
    }

    // HOME/CAMERA는 activeScreen에 따라 checked
    ss.topBar.btn[(size_t)TopBarBtn::Home].checked = (ss.activeScreen == ScreenType::Home);
    ss.topBar.btn[(size_t)TopBarBtn::Vision].checked = (ss.activeScreen == ScreenType::Camera);

    // Start/Stop enable 정책 (기존 TopBarWnd의 정책을 여기로 이동)
    ss.topBar.btn[(size_t)TopBarBtn::Start].enabled = (!ss.isRunning) && ss.interlockOk && !ss.hasAlarm;
    ss.topBar.btn[(size_t)TopBarBtn::Stop].enabled = (ss.isRunning);



    return ss;
}

void AppController::SetActiveScreen(ScreenType t)
{
    m_state.SetActiveScreen(t);
    m_state.SetCameraLive(t == ScreenType::Camera);
}


