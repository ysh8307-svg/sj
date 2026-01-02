#pragma once

// =========================================================
// 산업용 로그 표준 타입 (고정)
// - 로그는 Key + Args 로만 흐른다.
// - 문자열 생성/포맷은 Shell 또는 Logger 단일 지점에서만 수행한다.
// - Args는 고정 크기(최대 6개), 문자열은 최대 64자.
// =========================================================

#include <cstdint>
#include <array>

enum class LogLevel : std::uint8_t
{
    Info = 0,
    Warn,
    Error,
};

enum class LogDomain : std::uint8_t
{
    SYS = 0,
    UI,
    SERVO,
    IO,
    SEQ,
    CFG,
};

// 로그 키는 불변으로 운영한다.
enum class LogKey : std::uint16_t
{
    // SYS
    LOG_SYS_APP_START = 0,
    LOG_SYS_APP_CLOSE,
    LOG_SYS_LOGGER_INIT,
    LOG_SYS_SERVO_AXES_LOAD_FAIL,

    // UI
    LOG_UI_NAV_REQ,
    LOG_UI_NAV_DENIED,
    LOG_UI_REQ_ACTION,
    LOG_UI_REQ_DENIED,
    LOG_UI_CLICK,

    // SERVO
    LOG_SERVO_INIT_OK,
    LOG_SERVO_INIT_FAIL,
    LOG_SERVO_CMD_REQ,
    LOG_SERVO_CMD_BLOCKED_INTERLOCK,
    LOG_SERVO_ON_IGNORED_ALREADY_ON,
    LOG_SERVO_ON_OK,
    LOG_SERVO_ON_FAIL,
    LOG_SERVO_OFF_OK,
    LOG_SERVO_OFF_FAIL,
    LOG_SERVO_STOP_OK,
    LOG_SERVO_STOP_FAIL,
    LOG_SERVO_EMG_OK,
    LOG_SERVO_EMG_FAIL,
    LOG_SERVO_HOME_OK,
    LOG_SERVO_HOME_FAIL,
    LOG_SERVO_JOGP_OK,
    LOG_SERVO_JOGP_FAIL,
    LOG_SERVO_JOGM_OK,
    LOG_SERVO_JOGM_FAIL,
    LOG_SERVO_SET_JOGSPD_OK,
    LOG_SERVO_SET_JOGSPD_FAIL,
    LOG_SERVO_MOVE_START_OK,
    LOG_SERVO_MOVE_START_FAIL,
    LOG_SERVO_MOVE_STOP_OK,
    LOG_SERVO_MOVE_STOP_FAIL,

    // Common
    LOG_COMMON_NOT_IMPLEMENTED,
    LOG_COMMON_FAIL_NO_REASON,

    // CFG (reason)
    LOG_CFG_SETTINGS_RELOAD_FAIL_REASON,
    LOG_CFG_SETTINGS_SAVE_FAIL_REASON,

    // UI TEXT
    LOG_UI_TEXT_LOAD_BEGIN,
    LOG_UI_TEXT_LOAD_FILE_STATE,
    LOG_UI_TEXT_LOAD_SECTION,
    LOG_UI_TEXT_LOAD_DONE,
    LOG_UI_TEXT_LOAD_FAIL,

    // UI 텍스트 누락 키 감지(검증)
    LOG_UI_TEXT_MISSING_KEY,
};

// ---------------------------------------------------------
// LogArg / LogArgs
// - 문자열은 최대 64자
// - 최대 6개
// ---------------------------------------------------------

enum class LogArgType : std::uint8_t
{
    Empty = 0,
    I64,
    F64,
    Bool,
    Text,
};

struct LogArg
{
    LogArgType type = LogArgType::Empty;
    std::int64_t i64 = 0;
    double f64 = 0.0;
    bool b = false;
    std::array<wchar_t, 65> text{}; // 64 + null

    static LogArg FromI64(std::int64_t v)
    {
        LogArg a;
        a.type = LogArgType::I64;
        a.i64 = v;
        return a;
    }
    static LogArg FromF64(double v)
    {
        LogArg a;
        a.type = LogArgType::F64;
        a.f64 = v;
        return a;
    }
    static LogArg FromBool(bool v)
    {
        LogArg a;
        a.type = LogArgType::Bool;
        a.b = v;
        return a;
    }
    static LogArg FromText(const wchar_t* s)
    {
        LogArg a;
        a.type = LogArgType::Text;
        a.text.fill(0);
        if (s)
        {
            // 최대 64자
            size_t n = 0;
            while (n < 64 && s[n] != 0)
            {
                a.text[n] = s[n];
                ++n;
            }
            a.text[n] = 0;
        }
        return a;
    }
};

struct LogArgs
{
    std::array<LogArg, 6> v{};
    std::uint8_t count = 0;

    void Clear()
    {
        count = 0;
        for (auto& a : v) a = LogArg();
    }

    void Add(const LogArg& a)
    {
        if (count >= v.size()) return;
        v[count++] = a;
    }
};

// ---------------------------------------------------------
// Last command record (현장 디버깅 강제)
// - 문자열 금지. key+args만 저장.
// ---------------------------------------------------------

struct LastCommandRecord
{
    bool ok = true;
    LogKey key = LogKey::LOG_SYS_APP_START;
    LogArgs args{};

    // 요청-결과 트레이싱(현장 디버깅 강제)
    // - 동일 요청(reqId)의 Request/Result 로그를 묶기 위해 사용한다.
    std::uint32_t reqId = 0;

    bool hasReason = false;
    LogKey reasonKey = LogKey::LOG_COMMON_NOT_IMPLEMENTED;
    LogArgs reasonArgs{};

    // 로그 기록과 연동
    std::uint64_t seq = 0;
};
