#include "pch.h"
#include "App/Services/Setting/SettingsManager.h"

#include "App/Infra/AppPaths.h"

// =========================================================
// SettingsManager
// =========================================================

bool SettingsManager::Initialize(const std::wstring& appIniPath)
{
    if (!m_store.LoadOrCreate(appIniPath))
        return false;

    return ReloadUiText();
}

bool SettingsManager::Reload()
{
    const bool ok = m_store.Reload();
    if (!ok)
        return false;

    // 설정 리로드 후 언어도 즉시 리로드한다(표시 누락 방지)
    ReloadUiText();
    return true;
}

bool SettingsManager::Save(const AppSettings& s)
{
    const bool ok = m_store.Save(s);
    if (!ok)
        return false;

    // 저장 후 언어도 즉시 리로드한다(설정 화면에서 언어 변경 반영)
    ReloadUiText();
    return true;
}

std::wstring SettingsManager::SelectLanguageIniPath() const
{
    const auto& st = m_store.Get();

    const std::wstring settingDir = st.settingDir; // SettingsStore 정책으로 항상 materialize
    const std::wstring langDir = settingDir.empty() ? L"" : (settingDir + L"\\language");

    // preferred code가 실패하면 첫 *.ini를 선택한다.
    return AppPaths::SelectLanguageIni(langDir, st.languageCode);
}

bool SettingsManager::ReloadUiText()
{
    const std::wstring langFile = SelectLanguageIniPath();
    if (langFile.empty())
        return false;

    const std::vector<std::wstring> sections = {
        L"COMMON", L"TITLE", L"BUTTON", L"STATUS", L"MESSAGE", L"TAB", L"TABLE",
        L"SETTINGS", L"SERVO",
        L"TOP", L"HOME", L"RECIPE", L"IO",
    };

    return m_uiText.LoadFromIniMulti(langFile, sections);
}
