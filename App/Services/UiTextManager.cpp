#include "pch.h"
#include "UiTextManager.h"

#include <windows.h>
#include "App/Infra/Logger.h"

// 경로/텍스트는 args 제한(최대 64자)을 반드시 지킨다.
static LogArg LogTextTail64(const std::wstring& s)
{
    if (s.empty()) return LogArg::FromText(L"");
    const size_t n = s.size();
    const wchar_t* p = s.c_str();
    if (n <= 64) return LogArg::FromText(p);
    return LogArg::FromText(p + (n - 64));
}


// 언어 INI는 리소스로 운영하며, 런타임 자동 생성/수정은 금지한다.

bool UiTextManager::LoadFromIni(const std::wstring& iniPath, const std::wstring& section)
{
    return LoadFromIniMulti(iniPath, std::vector<std::wstring>{ section });
}

bool UiTextManager::LoadFromIniMulti(const std::wstring& iniPath, const std::vector<std::wstring>& sections)
{
    m_map.clear();

    std::wstring buf;
    buf.resize(64 * 1024);

    // --- 로드 진단 로그 ---
    {
        LogArgs a;
        a.Add(LogTextTail64(iniPath));
        a.Add(LogArg::FromI64((std::int64_t)sections.size()));
        LOGK_INFO(LogKey::LOG_UI_TEXT_LOAD_BEGIN, a);
    }

    {
        DWORD err = 0;
        const DWORD attr = GetFileAttributesW(iniPath.c_str());
        const bool exists = (attr != INVALID_FILE_ATTRIBUTES);
        if (!exists)
            err = GetLastError();

        LogArgs a;
        a.Add(LogArg::FromBool(exists));
        a.Add(LogArg::FromI64((std::int64_t)err));
        LOGK_INFO(LogKey::LOG_UI_TEXT_LOAD_FILE_STATE, a);
    }

    bool loadedAny = false;
    for (const auto& section : sections)
    {
        // 섹션 읽기
        DWORD n = GetPrivateProfileSectionW(section.c_str(), buf.data(), (DWORD)buf.size(), iniPath.c_str());

        // 섹션별 진단
        {
            std::int64_t pairCount = 0;
            if (n > 0)
            {
                const wchar_t* p = buf.c_str();
                while (*p)
                {
                    const wchar_t* eq = wcschr(p, L'=');
                    if (eq)
                        ++pairCount;
                    p += wcslen(p) + 1;
                }
            }

            const bool trunc = (n >= (DWORD)buf.size() - 2);

            LogArgs a;
            a.Add(LogTextTail64(section));
            a.Add(LogArg::FromI64((std::int64_t)n));
            a.Add(LogArg::FromI64(pairCount));
            a.Add(LogArg::FromBool(trunc));
            LOGK_INFO(LogKey::LOG_UI_TEXT_LOAD_SECTION, a);
        }

        if (n == 0)
            continue;

        loadedAny = true;

        // Key=Value 파싱
        const wchar_t* p = buf.c_str();
        while (*p)
        {
            const wchar_t* eq = wcschr(p, L'=');
            if (eq)
            {
                std::wstring k(p, eq - p);
                std::wstring v(eq + 1);
                m_map[std::move(k)] = std::move(v); // 뒤 섹션이 앞 섹션을 덮어쓴다.
            }
            p += wcslen(p) + 1;
        }
    }

    // 로드 실패 시에는 Shell에서 키 표시/정책을 적용한다.
    m_fallbackEnabled = !loadedAny;

    {
        LogArgs a;
        a.Add(LogArg::FromBool(loadedAny));
        a.Add(LogArg::FromI64((std::int64_t)m_map.size()));
        LOGK_INFO(LogKey::LOG_UI_TEXT_LOAD_DONE, a);

        if (!loadedAny)
        {
            LogArgs a2;
            a2.Add(LogTextTail64(iniPath));
            LOGK_WARN(LogKey::LOG_UI_TEXT_LOAD_FAIL, a2);
        }
    }

    return loadedAny;
}

std::wstring UiTextManager::GetRaw(const std::wstring& key) const
{
    auto it = m_map.find(key);
    if (it != m_map.end())
        return it->second;

    if (m_fallbackEnabled)
    {
        const auto& base = BaseFallbackKo();
        auto it2 = base.find(key);
        if (it2 != base.end())
            return it2->second;
    }

    return L""; // 누락 정책은 Shell에서 처리
}

bool UiTextManager::Contains(const std::wstring& key) const
{
    return (m_map.find(key) != m_map.end());
}


void UiTextManager::SetFallbackEnabled(bool enable)
{
    m_fallbackEnabled = enable;
}

const std::unordered_map<std::wstring, std::wstring>& UiTextManager::BaseFallbackKo()
{
    // 최소 생존용 베이스 텍스트(한국어 기준)
    // - INI가 없거나 파손된 경우 UI가 완전히 죽는 것을 방지한다.
    // - 운영 언어는 반드시 INI가 원본이며, 이 테이블은 안전장치 용도만 허용한다.
    static const std::unordered_map<std::wstring, std::wstring> kBase = {
        { L"TXT_COMMON_OK", L"확인" },
        { L"TXT_COMMON_CANCEL", L"취소" },
        { L"TXT_COMMON_CLOSE", L"닫기" },
        { L"TXT_COMMON_TITLE_INFO", L"안내" },
        { L"TXT_COMMON_TITLE_WARNING", L"경고" },
        { L"TXT_COMMON_TITLE_ERROR", L"오류" },
        { L"TXT_COMMON_TITLE_CONFIRM", L"확인" },
        { L"TXT_COMMON_MSG_NOT_IMPLEMENTED", L"해당 기능은 아직 준비되지 않았습니다." },
    };
    return kBase;
}
