#include "pch.h"
#include "AppPaths.h"

#include <windows.h>
#include <filesystem>

namespace AppPaths
{
    static std::wstring NormalizeNoSlash(std::wstring s)
    {
        while (!s.empty() && (s.back() == L'\\' || s.back() == L'/'))
            s.pop_back();
        return s;
    }

    std::wstring GetExeDir()
    {
        wchar_t buf[MAX_PATH] = { 0 };
        const DWORD n = ::GetModuleFileNameW(nullptr, buf, (DWORD)_countof(buf));
        if (n == 0 || n >= (DWORD)_countof(buf))
            return L"";

        std::filesystem::path p(buf);
        return NormalizeNoSlash(p.parent_path().wstring());
    }

    std::wstring DefaultAppIniPath()
    {
        // 1) 현장 표준 경로 우선: C:\sj_tech\config\app.ini
        //    - 사용자가 지정한 운영 경로가 존재하면 디버그/릴리즈 출력 폴더보다 항상 우선한다.
        {
            std::error_code ec;
            const std::filesystem::path p = L"C:\\sj_tech\\config\\app.ini";
            if (std::filesystem::exists(p, ec))
                return p.wstring();
        }

        // 2) 실행 파일 기준: <exe>\config\app.ini
        const std::wstring exeDir = GetExeDir();
        if (exeDir.empty())
            return L"";
        std::filesystem::path p(exeDir);
        p /= L"config";
        p /= L"app.ini";
        return p.wstring();
    }

    std::wstring ResolveRootFromIniPath(const std::wstring& iniPath)
    {
        if (iniPath.empty())
            return NormalizeNoSlash(GetExeDir());

        std::filesystem::path p(iniPath);
        const std::filesystem::path parent = p.parent_path();       // ...\config
        const std::wstring leaf = parent.filename().wstring();

        // ...\config\app.ini 형태면 root는 config 상위
        if (!_wcsicmp(leaf.c_str(), L"config"))
        {
            return NormalizeNoSlash(parent.parent_path().wstring());
        }

        // 그 외에는 ini가 들어있는 폴더를 루트로 취급
        return NormalizeNoSlash(parent.wstring());
    }

    std::wstring FindFirstIniFile(const std::wstring& dir)
    {
        if (dir.empty())
            return L"";

        std::error_code ec;
        const std::filesystem::path d(dir);
        if (!std::filesystem::exists(d, ec))
            return L"";

        for (const auto& e : std::filesystem::directory_iterator(d, ec))
        {
            if (ec) break;
            if (!e.is_regular_file(ec)) continue;

            const auto path = e.path();
            const auto ext = path.extension().wstring();
            if (!_wcsicmp(ext.c_str(), L".ini"))
                return path.wstring();
        }
        return L"";
    }

    std::wstring SelectLanguageIni(const std::wstring& langDir, const std::wstring& preferredCode)
    {
        // 1) preferredCode 우선
        if (!preferredCode.empty())
        {
            std::filesystem::path p(langDir);
            p /= (preferredCode + L".ini");
            std::error_code ec;
            if (std::filesystem::exists(p, ec))
                return p.wstring();
        }

        // 2) 첫 ini
        return FindFirstIniFile(langDir);
    }
}
