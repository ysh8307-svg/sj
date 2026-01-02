#include "pch.h"
#include <string>
#include <Windows.h>
#include <Shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

#include "Logger.h"
#include "LogCatalog.h"

static CString NormalizeDir(CString s)
{
    s.Trim();
    while (s.GetLength() > 0)
    {
        const wchar_t c = s[s.GetLength() - 1];
        if (c == L'\\' || c == L'/') s = s.Left(s.GetLength() - 1);
        else break;
    }
    return s;
}

Logger& Logger::Instance()
{
    static Logger s;
    return s;
}

Logger::Logger()
{
    InitializeCriticalSection(&m_cs);
}

Logger::~Logger()
{
    DeleteCriticalSection(&m_cs);
}

void Logger::Init(const CString& appName, const CString& logDir)
{
    EnterCriticalSection(&m_cs);
    m_appName = appName;
    m_logDir = NormalizeDir(logDir);
    m_inited = true;
    LeaveCriticalSection(&m_cs);

    EnsureFolder();

    // 초기화 로그
    LogArgs a; a.Clear();
    a.Add(LogArg::FromText(ResolveLogDir()));
    Log(LogLevel::Info, LogKey::LOG_SYS_LOGGER_INIT, a, nullptr, __FILE__, __LINE__, __FUNCTION__);
}

void Logger::SetLogDir(const CString& logDir)
{
    EnterCriticalSection(&m_cs);
    m_logDir = NormalizeDir(logDir);
    LeaveCriticalSection(&m_cs);
    EnsureFolder();
}

CString Logger::ResolveLogDir() const
{
    if (!m_logDir.IsEmpty())
        return m_logDir;

    CString d = GetExeDir();
    if (!d.IsEmpty()) d += L"\\logs";
    return d;
}

CString Logger::GetExeDir() const
{
    wchar_t buf[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    PathRemoveFileSpecW(buf);
    return CString(buf);
}

void Logger::EnsureFolder()
{
    const CString dir = ResolveLogDir();
    if (dir.IsEmpty()) return;

    // 다단계 생성(간단한 방식)
    CreateDirectoryW(dir, nullptr);
}

static CString UtcYmd()
{
    SYSTEMTIME st{};
    GetSystemTime(&st);
    CString ymd;
    ymd.Format(L"%04d%02d%02d", st.wYear, st.wMonth, st.wDay);
    return ymd;
}

CString Logger::BuildFilePathUtcYmd() const
{
    CString path = ResolveLogDir();
    if (!path.IsEmpty()) path += L"\\";
    path += m_appName;
    path += L"_";
    path += UtcYmd();
    path += L".jsonl";
    return path;
}

CString Logger::NowUtcIso8601Ms() const
{
    SYSTEMTIME st{};
    GetSystemTime(&st);
    CString s;
    s.Format(L"%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
        st.wYear, st.wMonth, st.wDay,
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return s;
}

CString Logger::EscapeJson(const CString& s) const
{
    CString out;
    out.Preallocate(s.GetLength() + 16);
    for (int i = 0; i < s.GetLength(); ++i)
    {
        const wchar_t c = s[i];
        switch (c)
        {
        case L'\\': out += L"\\\\"; break;
        case L'\"': out += L"\\\""; break;
        case L'\r': out += L"\\r"; break;
        case L'\n': out += L"\\n"; break;
        case L'\t': out += L"\\t"; break;
        default:
            if (c < 0x20)
            {
                CString tmp;
                tmp.Format(L"\\u%04x", (unsigned)c);
                out += tmp;
            }
            else out += c;
            break;
        }
    }
    return out;
}

CString Logger::ToWideAcp(const char* s) const
{
    if (!s) return CString();
    int n = MultiByteToWideChar(CP_ACP, 0, s, -1, nullptr, 0);
    if (n <= 0) return CString();
    CString out;
    MultiByteToWideChar(CP_ACP, 0, s, -1, out.GetBuffer(n), n);
    out.ReleaseBuffer();
    return out;
}

// ---------------------------------------------------------
// JSON escape helper (static)
// - Logger::EscapeJson 과 동일 로직
// - static 함수(ArgJson)에서 사용하기 위해 분리
// ---------------------------------------------------------
static CString EscapeJsonStatic(const CString& s)
{
    CString out;
    out.Preallocate(s.GetLength() + 16);
    for (int i = 0; i < s.GetLength(); ++i)
    {
        const wchar_t c = s[i];
        switch (c)
        {
        case L'\\': out += L"\\\\"; break;
        case L'\"': out += L"\\\""; break;
        case L'\r': out += L"\\r"; break;
        case L'\n': out += L"\\n"; break;
        case L'\t': out += L"\\t"; break;
        default:
            if (c < 0x20)
            {
                CString tmp;
                tmp.Format(L"\\u%04x", (unsigned)c);
                out += tmp;
            }
            else out += c;
            break;
        }
    }
    return out;
}

static CString LevelName(LogLevel lv)
{
    switch (lv)
    {
    case LogLevel::Info: return L"INFO";
    case LogLevel::Warn: return L"WARN";
    case LogLevel::Error: return L"ERROR";
    default: return L"INFO";
    }
}

static CString DomainName(LogDomain d)
{
    switch (d)
    {
    case LogDomain::SYS: return L"SYS";
    case LogDomain::UI: return L"UI";
    case LogDomain::SERVO: return L"SERVO";
    case LogDomain::IO: return L"IO";
    case LogDomain::SEQ: return L"SEQ";
    case LogDomain::CFG: return L"CFG";
    default: return L"SYS";
    }
}

static CString ArgJson(const LogArg& a)
{
    CString s;
    switch (a.type)
    {
    case LogArgType::I64: s.Format(L"%lld", (long long)a.i64); break;
    case LogArgType::F64: s.Format(L"%.6f", a.f64); break;
    case LogArgType::Bool: s = a.b ? L"true" : L"false"; break;
    case LogArgType::Text:
        s = L"\"";
        s += EscapeJsonStatic(CString(a.text.data()));
        s += L"\"";
        break;
    default:
        s = L"null";
        break;
    }
    return s;
}

static CString ArgsJson(const LogArgs& args)
{
    CString s = L"[";
    for (int i = 0; i < (int)args.count; ++i)
    {
        if (i) s += L",";
        s += ArgJson(args.v[i]);
    }
    s += L"]";
    return s;
}

void Logger::AppendLine(const CString& line)
{
    const CString path = BuildFilePathUtcYmd();

    // UTF-8로 저장
    int n = WideCharToMultiByte(CP_UTF8, 0, line.GetString(), -1, nullptr, 0, nullptr, nullptr);
    if (n <= 0) return;

    std::string buf;
    buf.resize((size_t)n - 1);
    WideCharToMultiByte(CP_UTF8, 0, line.GetString(), -1, (LPSTR)buf.data(), n, nullptr, nullptr);
    buf += "\r\n";

    HANDLE h = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;

    DWORD written = 0;
    WriteFile(h, buf.data(), (DWORD)buf.size(), &written, nullptr);
    CloseHandle(h);
}

std::uint64_t Logger::Log(LogLevel level, LogKey key, const LogArgs& args,
    const LogContext* ctx, const char* file, int line, const char* func)
{
    const auto seq = ++m_seq;
    const auto& t = LogCatalog::Get(key);

    CString json;
    json.Format(L"{\"ts\":\"%s\",\"seq\":%llu,\"level\":\"%s\",\"domain\":\"%s\",\"key\":\"%s\",\"args\":%s",
        (LPCTSTR)NowUtcIso8601Ms(),
        (unsigned long long)seq,
        (LPCTSTR)LevelName(level),
        (LPCTSTR)DomainName(t.domain),
        (LPCTSTR)CString(t.keyName),
        (LPCTSTR)ArgsJson(args));

    // ctx
    if (ctx && (ctx->reqId != 0 || ctx->axis >= 0 || ctx->screen))
    {
        json += L",\"ctx\":{";
        bool first = true;
        if (ctx->reqId)
        {
            CString tmp; tmp.Format(L"\"reqId\":%u", ctx->reqId);
            json += tmp; first = false;
        }
        if (ctx->axis >= 0)
        {
            if (!first) json += L",";
            CString tmp; tmp.Format(L"\"axis\":%d", ctx->axis);
            json += tmp; first = false;
        }
        if (ctx->screen)
        {
            if (!first) json += L",";
            json += L"\"screen\":\"";
            json += EscapeJson(CString(ctx->screen));
            json += L"\"";
        }
        json += L"}";
    }

    // src
    {
        CString wf = EscapeJson(ToWideAcp(file));
        CString wfn = EscapeJson(ToWideAcp(func));
        CString tmp;
        tmp.Format(L",\"src\":{\"file\":\"%s\",\"line\":%d,\"func\":\"%s\"}", (LPCTSTR)wf, line, (LPCTSTR)wfn);
        json += tmp;
    }

    json += L"}";

    AppendLine(json);
    OutputDebugStringW((json + L"\r\n"));
    return seq;
}

std::uint64_t Logger::LogResult(LogLevel level, LogKey key, const LogArgs& args,
    bool ok, bool hasReason, LogKey reasonKey, const LogArgs& reasonArgs,
    const LogContext* ctx, const char* file, int line, const char* func)
{
    const auto seq = ++m_seq;
    const auto& t = LogCatalog::Get(key);

    // FAIL 인데 reason 이 비어 있으면 규약 위반이므로 기본 reasonKey 를 강제로 채운다.
    LogArgs emptyReasonArgs; emptyReasonArgs.Clear();
    bool finalHasReason = hasReason;
    LogKey finalReasonKey = reasonKey;
    const LogArgs* finalReasonArgs = &reasonArgs;
    if (!ok && !hasReason)
    {
        finalHasReason = true;
        finalReasonKey = LogKey::LOG_COMMON_FAIL_NO_REASON;
        finalReasonArgs = &emptyReasonArgs;
    }

    CString json;
    json.Format(L"{\"ts\":\"%s\",\"seq\":%llu,\"level\":\"%s\",\"domain\":\"%s\",\"key\":\"%s\",\"args\":%s,\"result\":\"%s\"",
        (LPCTSTR)NowUtcIso8601Ms(),
        (unsigned long long)seq,
        (LPCTSTR)LevelName(level),
        (LPCTSTR)DomainName(t.domain),
        (LPCTSTR)CString(t.keyName),
        (LPCTSTR)ArgsJson(args),
        ok ? L"OK" : L"FAIL");

    if (!ok && finalHasReason)
    {
        const auto& rt = LogCatalog::Get(finalReasonKey);
        json += L",\"reasonKey\":\"";
        json += CString(rt.keyName);
        json += L"\",\"reasonArgs\":";
        json += ArgsJson(*finalReasonArgs);
    }

    // ctx/src 동일
    if (ctx && (ctx->reqId != 0 || ctx->axis >= 0 || ctx->screen))
    {
        json += L",\"ctx\":{";
        bool first = true;
        if (ctx->reqId)
        {
            CString tmp; tmp.Format(L"\"reqId\":%u", ctx->reqId);
            json += tmp; first = false;
        }
        if (ctx->axis >= 0)
        {
            if (!first) json += L",";
            CString tmp; tmp.Format(L"\"axis\":%d", ctx->axis);
            json += tmp; first = false;
        }
        if (ctx->screen)
        {
            if (!first) json += L",";
            json += L"\"screen\":\"";
            json += EscapeJson(CString(ctx->screen));
            json += L"\"";
        }
        json += L"}";
    }
    {
        CString wf = EscapeJson(ToWideAcp(file));
        CString wfn = EscapeJson(ToWideAcp(func));
        CString tmp;
        tmp.Format(L",\"src\":{\"file\":\"%s\",\"line\":%d,\"func\":\"%s\"}", (LPCTSTR)wf, line, (LPCTSTR)wfn);
        json += tmp;
    }

    json += L"}";
    AppendLine(json);
    OutputDebugStringW((json + L"\r\n"));
    return seq;
}
