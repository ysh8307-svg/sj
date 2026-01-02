#pragma once

#include <string>
#include <vector>

#include "App/Services/Setting/SettingsStore.h"
#include "App/Services/UiTextManager.h"

// =========================================================
// SettingsManager
// - 설정(app.ini) 로드/저장 및 언어 INI 로드를 Service 계층으로 이관한다.
// - Shell(MainFrm)은 UI 표시(팝업, 메시지)만 담당한다.
// =========================================================
class SettingsManager
{
public:
    SettingsManager() = default;

    // 시작 시 단일 초기화: app.ini 로드 + 언어 로드
    bool Initialize(const std::wstring& appIniPath);

    // app.ini reload/save
    bool Reload();
    bool Save(const AppSettings& s);

    // 언어(텍스트) 리로드
    bool ReloadUiText();

    const AppSettings& Get() const { return m_store.Get(); }
    const std::wstring& IniPath() const { return m_store.IniPath(); }

    // UI 텍스트(키->원문) 저장소
    const UiTextManager& Text() const { return m_uiText; }
    UiTextManager& Text() { return m_uiText; }

    // 로그 디렉토리(설정 값) 반환 (empty => default)
    std::wstring GetLogDir() const { return m_store.Get().logDir; }

private:
    std::wstring SelectLanguageIniPath() const;

private:
    SettingsStore m_store;
    UiTextManager m_uiText;
};
