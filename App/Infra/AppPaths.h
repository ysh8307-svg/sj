#pragma once
/*
    AppPaths.h

    [목적]
    - 경로/루트 정책을 한 곳에 모아 하드코딩을 제거한다.
    - SettingsStore / MainFrm 등에서 공통 사용한다.

    [강제 규약]
    - 코드에 절대경로("C:\\...")를 직접 작성 금지.
    - 기본 경로 정책은 "app.ini 위치" 또는 "실행파일 위치" 기준으로만 결정한다.
*/
#include <string>

namespace AppPaths
{
    // 실행 파일 폴더 경로 반환(마지막 '\' 없음)
    std::wstring GetExeDir();

    // <exe>\config\app.ini (기본 app.ini 위치)
    std::wstring DefaultAppIniPath();

    // app.ini 위치 기반 루트 결정
    // - ...\config\app.ini 인 경우: 루트는 ... (config 상위)
    // - 그 외: ini 폴더(부모 폴더)를 루트로 사용
    std::wstring ResolveRootFromIniPath(const std::wstring& iniPath);

    // 디렉터리에서 첫 번째 *.ini를 찾는다. 없으면 empty.
    std::wstring FindFirstIniFile(const std::wstring& dir);

    // 언어 ini 선택(하드코딩 fallback 금지)
    // - preferredCode가 있으면 <dir>\<preferredCode>.ini 우선
    // - 없거나 실패하면 dir 내 첫 *.ini
    std::wstring SelectLanguageIni(const std::wstring& langDir, const std::wstring& preferredCode);
}
