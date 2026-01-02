#include "pch.h"
#include "UiTextResolver.h"

#include "App/Services/UiTextManager.h"

// Shell(MainFrm) 단일 책임 로직을 분리한 구현.
// - 키 정규화(구버전 호환)
// - 누락 키 정책(현재는 DEV/PROD 분기 전 단계: @@KEY@@ 표시)
std::wstring UiTextResolver::Resolve(const UiTextManager& catalog, const std::wstring& key)
{
    auto TryGet = [&](const std::wstring& k) -> std::wstring
    {
        return catalog.GetRaw(k);
    };

    // 1) 원본 키
    {
        const std::wstring raw = TryGet(key);
        if (!raw.empty())
            return raw;
    }

    // 2) 접두어 호환
    if (key.rfind(L"TXT_", 0) == 0)
    {
        const std::wstring stripped = key.substr(4);
        const std::wstring raw = TryGet(stripped);
        if (!raw.empty())
            return raw;
    }
    else
    {
        const std::wstring prefixed = L"TXT_" + key;
        const std::wstring raw = TryGet(prefixed);
        if (!raw.empty())
            return raw;
    }

    // 3) 도메인 접두어 호환(구버전 키 매핑)
    struct Map
    {
        const wchar_t* srcPrefix;
        const wchar_t* dstPrefix;
    };

    static const Map maps[] = {
        { L"TOP_",      L"TXT_TOP_" },
        { L"SERVO_",    L"TXT_SERVO_" },
        { L"SETTINGS_", L"TXT_SETTINGS_" },
        { L"IO_",       L"TXT_IO_" },
    };

    for (const auto& m : maps)
    {
        const std::wstring sp(m.srcPrefix);
        if (key.rfind(sp, 0) == 0)
        {
            const std::wstring t = std::wstring(m.dstPrefix) + key.substr(sp.size());
            const std::wstring raw = TryGet(t);
            if (!raw.empty())
                return raw;
        }
    }

    // 4) 누락 키 정책(임시): @@KEY@@
    std::wstring miss = L"@@";
    miss += key;
    miss += L"@@";
    return miss;
}

std::wstring UiTextResolver::Resolve(const UiTextManager& catalog, TextKey key)
{
    return Resolve(catalog, std::wstring(TextKeyName(key)));
}
