#include "pch.h"
#include "LogCatalog.h"

// =========================================================
// 로그 텍스트 단일 테이블
// - 로그 텍스트는 INI가 아니라 소스에서만 관리한다.
// - 키는 불변으로 운영한다.
// =========================================================

static const LogTemplate kTable[] =
{
    // SYS
    { LogDomain::SYS,   L"LOG_SYS_APP_START", L"앱 시작" },
    { LogDomain::SYS,   L"LOG_SYS_APP_CLOSE", L"앱 종료" },
    { LogDomain::SYS,   L"LOG_SYS_LOGGER_INIT", L"로그 초기화 (dir={0})" },
    { LogDomain::SYS,   L"LOG_SYS_SERVO_AXES_LOAD_FAIL", L"ServoAxes load failed ({0})" },

    // UI
    { LogDomain::UI,    L"LOG_UI_NAV_REQ", L"화면 전환 요청 (target={0})" },
    { LogDomain::UI,    L"LOG_UI_NAV_DENIED", L"화면 전환 거부 (target={0}, reason={1})" },
    { LogDomain::UI,    L"LOG_UI_REQ_ACTION", L"액션 요청 (action={0})" },
    { LogDomain::UI,    L"LOG_UI_REQ_DENIED", L"액션 거부 (action={0}, reason={1})" },
    { LogDomain::UI,    L"LOG_UI_CLICK", L"클릭 (name={0})" },

    // SERVO
    { LogDomain::SERVO, L"LOG_SERVO_INIT_OK", L"서보 초기화 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_INIT_FAIL", L"서보 초기화 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_CMD_REQ", L"서보 명령 요청 (cmd={0}, a0={1}, a1={2})" },
    { LogDomain::SERVO, L"LOG_SERVO_CMD_BLOCKED_INTERLOCK", L"서보 명령 차단 (interlock NG)" },
    { LogDomain::SERVO, L"LOG_SERVO_ON_IGNORED_ALREADY_ON", L"서보 ON 무시 (이미 ON)" },
    { LogDomain::SERVO, L"LOG_SERVO_ON_OK", L"서보 ON 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_ON_FAIL", L"서보 ON 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_OFF_OK", L"서보 OFF 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_OFF_FAIL", L"서보 OFF 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_STOP_OK", L"서보 STOP 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_STOP_FAIL", L"서보 STOP 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_EMG_OK", L"서보 EMG 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_EMG_FAIL", L"서보 EMG 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_HOME_OK", L"서보 HOME 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_HOME_FAIL", L"서보 HOME 실패" },
    { LogDomain::SERVO, L"LOG_SERVO_JOGP_OK", L"서보 JOG+ 성공 (axis={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_JOGP_FAIL", L"서보 JOG+ 실패 (axis={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_JOGM_OK", L"서보 JOG- 성공 (axis={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_JOGM_FAIL", L"서보 JOG- 실패 (axis={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_SET_JOGSPD_OK", L"서보 JOG 속도 설정 성공 (spd={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_SET_JOGSPD_FAIL", L"서보 JOG 속도 설정 실패 (spd={0})" },
    { LogDomain::SERVO, L"LOG_SERVO_MOVE_START_OK", L"서보 이동 시작 성공 (axis={0}, pos={1})" },
    { LogDomain::SERVO, L"LOG_SERVO_MOVE_START_FAIL", L"서보 이동 시작 실패 (axis={0}, pos={1})" },
    { LogDomain::SERVO, L"LOG_SERVO_MOVE_STOP_OK", L"서보 이동 정지 성공" },
    { LogDomain::SERVO, L"LOG_SERVO_MOVE_STOP_FAIL", L"서보 이동 정지 실패" },

    // COMMON
    { LogDomain::SYS,   L"LOG_COMMON_NOT_IMPLEMENTED", L"미구현" },
    { LogDomain::SYS,   L"LOG_COMMON_FAIL_NO_REASON", L"실패 사유 누락(규약 위반)" },

    // CFG (reason)
    { LogDomain::CFG,   L"LOG_CFG_SETTINGS_RELOAD_FAIL_REASON", L"설정 다시 읽기 실패" },
    { LogDomain::CFG,   L"LOG_CFG_SETTINGS_SAVE_FAIL_REASON", L"설정 저장 실패" },

    // UI TEXT
    { LogDomain::UI,    L"LOG_UI_TEXT_LOAD_BEGIN", L"UI 텍스트 로드 시작 (file={0}, sections={1})" },
    { LogDomain::UI,    L"LOG_UI_TEXT_LOAD_FILE_STATE", L"UI 텍스트 파일 상태 (exists={0}, err={1})" },
    { LogDomain::UI,    L"LOG_UI_TEXT_LOAD_SECTION", L"UI 텍스트 섹션 로드 (section={0}, bytes={1}, pairs={2}, trunc={3})" },
    { LogDomain::UI,    L"LOG_UI_TEXT_LOAD_DONE", L"UI 텍스트 로드 완료 (loaded={0}, keys={1})" },
    { LogDomain::UI,    L"LOG_UI_TEXT_LOAD_FAIL", L"UI 텍스트 로드 실패 (file={0})" },
    { LogDomain::UI,    L"LOG_UI_TEXT_MISSING_KEY", L"UI 텍스트 누락 키 감지 (key={0})" },
};

static const size_t kTableCount = sizeof(kTable) / sizeof(kTable[0]);

const LogTemplate& LogCatalog::Get(LogKey key)
{
    const auto idx = static_cast<size_t>(key);
    if (idx < kTableCount)
        return kTable[idx];

    static const LogTemplate kMissing{ LogDomain::SYS, L"LOG_MISSING", L"### MISSING LOG TEXT ###" };
    return kMissing;
}

CString LogCatalog::KeyName(LogKey key)
{
    return CString(Get(key).keyName);
}

static CString ArgToString(const LogArg& a)
{
    CString s;
    switch (a.type)
    {
    case LogArgType::I64:  s.Format(L"%lld", (long long)a.i64); break;
    case LogArgType::F64:  s.Format(L"%.6f", a.f64); break;
    case LogArgType::Bool: s = a.b ? L"1" : L"0"; break;
    case LogArgType::Text: s = CString(a.text.data()); break;
    default: break;
    }
    return s;
}

CString LogCatalog::Format(LogKey key, const LogArgs& args)
{
    const auto& t = Get(key);
    CString out(t.tmpl);

    // {0}..{5} 치환
    for (int i = 0; i < 6; ++i)
    {
        CString token;
        token.Format(L"{%d}", i);

        CString rep;
        if (i < (int)args.count)
            rep = ArgToString(args.v[i]);

        out.Replace(token, rep);
    }
    return out;
}