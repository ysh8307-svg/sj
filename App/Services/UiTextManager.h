#pragma once

#include <string>
#include <unordered_map>
#include <vector>

// UI 텍스트 리소스 관리자(격상)
// - 언어 파일(INI) 로드/리로드, Key->RawText 조회만 담당한다.
// - 포맷/치환, DEV/PROD 누락 정책은 Shell(MainFrm) 단일 지점에서 처리한다.
class UiTextManager
{
public:
    bool LoadFromIni(const std::wstring& iniPath, const std::wstring& section);
    bool LoadFromIniMulti(const std::wstring& iniPath, const std::vector<std::wstring>& sections);

    // RawText 조회(누락 시 빈 문자열 반환)
    std::wstring GetRaw(const std::wstring& key) const;

    // 키 존재 여부(누락 검증용)
    bool Contains(const std::wstring& key) const;

    // INI 로드가 실패했을 때 최소 UI 생존을 위한 베이스 텍스트 제공 여부
    void SetFallbackEnabled(bool enable);

private:
    std::unordered_map<std::wstring, std::wstring> m_map;
    bool m_fallbackEnabled = false;

    static const std::unordered_map<std::wstring, std::wstring>& BaseFallbackKo();
};
