#pragma once

// =========================================================
// Logger (JSONL)
// - 저장 포맷: JSON Lines(.jsonl)
// - 시간: UTC ISO-8601(ms) + 'Z'
// - 로그는 Key + Args 로만 기록
// - args: 최대 6개, 문자열 최대 64자
// =========================================================

#include <afx.h>
#include <atomic>
#include "Interfaces/LogTypes.h"

struct LogContext
{
    // 필요 시만 채운다.
    std::uint32_t reqId = 0;
    std::int32_t axis = -1;
    const wchar_t* screen = nullptr;
};

class Logger
{
public:
    static Logger& Instance();

    // app.ini의 PATH.LogDir 반영
    // - logDir이 비어 있으면 <exe>\logs
    void Init(const CString& appName, const CString& logDir);

    // 로그 디렉터리만 안전하게 변경한다.
    void SetLogDir(const CString& logDir);

    // 일반 로그
    std::uint64_t Log(LogLevel level, LogKey key, const LogArgs& args,
        const LogContext* ctx, const char* file, int line, const char* func);

    // Command/Result 로그(OK/FAIL + reasonKey/Args)
    std::uint64_t LogResult(LogLevel level, LogKey key, const LogArgs& args,
        bool ok, bool hasReason, LogKey reasonKey, const LogArgs& reasonArgs,
        const LogContext* ctx, const char* file, int line, const char* func);

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    CString ResolveLogDir() const;
    CString GetExeDir() const;
    void EnsureFolder();
    CString BuildFilePathUtcYmd() const;
    CString NowUtcIso8601Ms() const;
    CString EscapeJson(const CString& s) const;
    CString ToWideAcp(const char* s) const;

    void AppendLine(const CString& line);

private:
    bool m_inited = false;
    CString m_appName;
    CString m_logDir; // normalized, no trailing slash
    CRITICAL_SECTION m_cs{};
    std::atomic<std::uint64_t> m_seq{ 0 };
};

// ---------------------------------------------------------
// 매크로(소스 위치 자동 캡처)
// ---------------------------------------------------------

#define LOGK_INFO(key, args)  Logger::Instance().Log(LogLevel::Info,  (key), (args), nullptr, __FILE__, __LINE__, __FUNCTION__)
#define LOGK_WARN(key, args)  Logger::Instance().Log(LogLevel::Warn,  (key), (args), nullptr, __FILE__, __LINE__, __FUNCTION__)
#define LOGK_ERROR(key, args) Logger::Instance().Log(LogLevel::Error, (key), (args), nullptr, __FILE__, __LINE__, __FUNCTION__)
