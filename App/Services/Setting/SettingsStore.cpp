#include "pch.h"
#include "SettingsStore.h"

#include <windows.h>
#include <filesystem>
#include "App/Infra/AppPaths.h"

using namespace std;

static std::wstring NormalizeDir(std::wstring s)
{
    // Trim spaces
    while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'\r' || s.back() == L'\n'))
        s.pop_back();
    while (!s.empty() && (s.front() == L' ' || s.front() == L'\t' || s.front() == L'\r' || s.front() == L'\n'))
        s.erase(s.begin());

    // Remove trailing slash
    while (!s.empty() && (s.back() == L'\\' || s.back() == L'/'))
        s.pop_back();
    return s;
}

bool SettingsStore::LoadOrCreate(const std::wstring& appIniPath)
{
    m_iniPath = appIniPath;

    // Ensure ini directory exists
    const auto iniDir = std::filesystem::path(m_iniPath).parent_path();
    std::error_code ec;
    std::filesystem::create_directories(iniDir, ec);

    // If file missing, create an empty one so GetPrivateProfile* works predictably
    if (!std::filesystem::exists(m_iniPath))
    {
        HANDLE h = ::CreateFileW(m_iniPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
            ::CloseHandle(h);
    }

    if (!LoadInternal())
        return false;

    // Ensure paths exist; write back to ini if we materialized any path.
    AppSettings tmp = m_cur;
    EnsurePaths(tmp, true);
    m_cur = tmp;
    return true;
}

bool SettingsStore::Reload()
{
    if (m_iniPath.empty())
        return false;
    if (!LoadInternal())
        return false;

    AppSettings tmp = m_cur;
    EnsurePaths(tmp, true);
    m_cur = tmp;
    return true;
}

bool SettingsStore::Save(const AppSettings& s)
{
    if (m_iniPath.empty())
        return false;

    AppSettings tmp = s;
    // Ensure directory values are normalized and exist; always write back.
    EnsurePaths(tmp, true);

    // [LANGUAGE]
    WriteStr(m_iniPath, L"LANGUAGE", L"CODE", tmp.languageCode);

    // [STARTUP]
    WriteInt(m_iniPath, L"STARTUP", L"AUTO_START", tmp.autoStart ? 1 : 0);
    WriteInt(m_iniPath, L"STARTUP", L"RESTORE_LAST_STATE", tmp.restoreLastState ? 1 : 0);
    WriteInt(m_iniPath, L"STARTUP", L"SINGLE_INSTANCE", tmp.singleInstance ? 1 : 0);

    // [BACKUP]
    WriteInt(m_iniPath, L"BACKUP", L"AUTO_BACKUP_ON_CHANGE", tmp.autoBackupOnChange ? 1 : 0);
    WriteStr(m_iniPath, L"BACKUP", L"SCHEDULE", tmp.backupSchedule);
    WriteInt(m_iniPath, L"BACKUP", L"INTERVAL_DAYS", tmp.backupIntervalDays);
    WriteInt(m_iniPath, L"BACKUP", L"RETENTION_COUNT", tmp.backupRetentionCount);

    // [UI]
    WriteInt(m_iniPath, L"UI", L"SCALE", tmp.uiScale);
    WriteInt(m_iniPath, L"UI", L"START_FULLSCREEN", tmp.startFullscreen ? 1 : 0);
    WriteInt(m_iniPath, L"UI", L"ALWAYS_ON_TOP", tmp.alwaysOnTop ? 1 : 0);
    WriteInt(m_iniPath, L"UI", L"SHOW_STATUSBAR", tmp.showStatusBar ? 1 : 0);

    // [ERROR]
    WriteInt(m_iniPath, L"ERROR", L"COLLECT_LOG_ON_ERROR", tmp.collectLogOnError ? 1 : 0);
    WriteInt(m_iniPath, L"ERROR", L"AUTO_RESTART_FATAL", tmp.autoRestartFatal ? 1 : 0);

    // [PATH]
    WriteStr(m_iniPath, L"PATH", L"CONFIG_DIR", tmp.configDir);
    WriteStr(m_iniPath, L"PATH", L"SETTING_DIR", tmp.settingDir);
    WriteStr(m_iniPath, L"PATH", L"RECIPE_DIR", tmp.recipeDir);
    WriteStr(m_iniPath, L"PATH", L"LOG_DIR", tmp.logDir);
    WriteStr(m_iniPath, L"PATH", L"DB_DIR", tmp.dbDir);
    WriteStr(m_iniPath, L"PATH", L"VISION_DIR", tmp.visionDir);

    // [SERVO]
    WriteStr(m_iniPath, L"SERVO", L"AXES_JSON", tmp.servoAxesJson);

    // [IO]
    WriteStr(m_iniPath, L"IO", L"DI_JSON", tmp.ioDiJson);
    WriteStr(m_iniPath, L"IO", L"DO_JSON", tmp.ioDoJson);
    WriteStr(m_iniPath, L"IO", L"AI_JSON", tmp.ioAiJson);
    WriteStr(m_iniPath, L"IO", L"AO_JSON", tmp.ioAoJson);

    m_cur = tmp;
    return true;
}

bool SettingsStore::LoadInternal()
{
    const std::wstring ini = m_iniPath;
    AppSettings s;

    // [LANGUAGE]
    s.languageCode = ReadStr(ini, L"LANGUAGE", L"CODE", L"");

    // [STARTUP]
    s.autoStart = ReadBool01(ini, L"STARTUP", L"AUTO_START", false);
    s.restoreLastState = ReadBool01(ini, L"STARTUP", L"RESTORE_LAST_STATE", true);
    s.singleInstance = ReadBool01(ini, L"STARTUP", L"SINGLE_INSTANCE", true);

    // [BACKUP]
    s.autoBackupOnChange = ReadBool01(ini, L"BACKUP", L"AUTO_BACKUP_ON_CHANGE", true);
    s.backupSchedule = ReadStr(ini, L"BACKUP", L"SCHEDULE", L"DAILY");
    s.backupIntervalDays = ReadInt(ini, L"BACKUP", L"INTERVAL_DAYS", 7);
    s.backupRetentionCount = ReadInt(ini, L"BACKUP", L"RETENTION_COUNT", 10);

    // [UI]
    s.uiScale = ReadInt(ini, L"UI", L"SCALE", 100);
    if (s.uiScale != 100 && s.uiScale != 125 && s.uiScale != 150)
        s.uiScale = 100;
    s.startFullscreen = ReadBool01(ini, L"UI", L"START_FULLSCREEN", false);
    s.alwaysOnTop = ReadBool01(ini, L"UI", L"ALWAYS_ON_TOP", false);
    s.showStatusBar = ReadBool01(ini, L"UI", L"SHOW_STATUSBAR", true);

    // [ERROR]
    s.collectLogOnError = ReadBool01(ini, L"ERROR", L"COLLECT_LOG_ON_ERROR", true);
    s.autoRestartFatal = ReadBool01(ini, L"ERROR", L"AUTO_RESTART_FATAL", false);

    // [PATH] - no defaults (empty allowed; will be materialized by EnsurePaths)
    s.configDir = ReadStr(ini, L"PATH", L"CONFIG_DIR", L"");
    s.settingDir = ReadStr(ini, L"PATH", L"SETTING_DIR", L"");
    s.recipeDir = ReadStr(ini, L"PATH", L"RECIPE_DIR", L"");
    s.logDir = ReadStr(ini, L"PATH", L"LOG_DIR", L"");
    s.dbDir = ReadStr(ini, L"PATH", L"DB_DIR", L"");
    s.visionDir = ReadStr(ini, L"PATH", L"VISION_DIR", L"");

    // [SERVO]
    // - file name relative to configDir
    s.servoAxesJson = ReadStr(ini, L"SERVO", L"AXES_JSON", L"ServoAxes.json");

    // [IO]
    // - file name only (relative to configDir)
    s.ioDiJson = ReadStr(ini, L"IO", L"DI_JSON", L"io_di.json");
    s.ioDoJson = ReadStr(ini, L"IO", L"DO_JSON", L"io_do.json");
    s.ioAiJson = ReadStr(ini, L"IO", L"AI_JSON", L"io_ai.json");
    s.ioAoJson = ReadStr(ini, L"IO", L"AO_JSON", L"io_ao.json");

    // normalize
    s.configDir = NormalizeDir(s.configDir);
    s.settingDir = NormalizeDir(s.settingDir);
    s.recipeDir = NormalizeDir(s.recipeDir);
    s.logDir = NormalizeDir(s.logDir);
    s.dbDir = NormalizeDir(s.dbDir);
    s.visionDir = NormalizeDir(s.visionDir);

    // keep as-is (file name); trim spaces only
    s.servoAxesJson = NormalizeDir(s.servoAxesJson);

    // keep as-is (file name); trim spaces only
    s.ioDiJson = NormalizeDir(s.ioDiJson);
    s.ioDoJson = NormalizeDir(s.ioDoJson);
    s.ioAiJson = NormalizeDir(s.ioAiJson);
    s.ioAoJson = NormalizeDir(s.ioAoJson);

    m_cur = s;
    return true;
}

bool SettingsStore::EnsurePaths(AppSettings& s, bool writeBackIfChanged)
{
    const std::wstring root = AppPaths::ResolveRootFromIniPath(m_iniPath);
    bool changed = false;

    auto assignIfEmpty = [&](std::wstring& v, const wchar_t* sub)
    {
        if (!v.empty())
            return;
        v = root + L"\\" + sub;
        changed = true;
    };

    // Policy: no explicit default value in ini. If empty -> materialize & create.
    // 현장 표준 폴더명: config (사용자 운영 경로와 일치)
    assignIfEmpty(s.configDir, L"config");
    assignIfEmpty(s.settingDir, L"Setting");
    assignIfEmpty(s.recipeDir, L"Recipe");
    assignIfEmpty(s.logDir, L"Log");
    assignIfEmpty(s.dbDir, L"DB");
    assignIfEmpty(s.visionDir, L"VisionData");

    // Create directories
    EnsureDir(s.configDir);
    EnsureDir(s.settingDir);
    EnsureDir(s.recipeDir);
    EnsureDir(s.logDir);
    EnsureDir(s.dbDir);
    EnsureDir(s.visionDir);

    if (writeBackIfChanged && changed)
    {
        WriteStr(m_iniPath, L"PATH", L"CONFIG_DIR", s.configDir);
        WriteStr(m_iniPath, L"PATH", L"SETTING_DIR", s.settingDir);
        WriteStr(m_iniPath, L"PATH", L"RECIPE_DIR", s.recipeDir);
        WriteStr(m_iniPath, L"PATH", L"LOG_DIR", s.logDir);
        WriteStr(m_iniPath, L"PATH", L"DB_DIR", s.dbDir);
        WriteStr(m_iniPath, L"PATH", L"VISION_DIR", s.visionDir);
    }
    return true;
}

bool SettingsStore::EnsureDir(const std::wstring& path)
{
    if (path.empty())
        return false;
    std::error_code ec;
    return std::filesystem::create_directories(std::filesystem::path(path), ec) || std::filesystem::exists(path);
}

int SettingsStore::ReadInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int def)
{
    return (int)GetPrivateProfileIntW(sec, key, def, ini.c_str());
}

bool SettingsStore::ReadBool01(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, bool def)
{
    int v = (int)GetPrivateProfileIntW(sec, key, def ? 1 : 0, ini.c_str());
    return v != 0;
}

std::wstring SettingsStore::ReadStr(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, const std::wstring& def)
{
    wchar_t buf[2048] = { 0 };
    GetPrivateProfileStringW(sec, key, def.c_str(), buf, (DWORD)_countof(buf), ini.c_str());
    return std::wstring(buf);
}

void SettingsStore::WriteInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int v)
{
    wchar_t tmp[64] = { 0 };
    _snwprintf_s(tmp, _TRUNCATE, L"%d", v);
    WritePrivateProfileStringW(sec, key, tmp, ini.c_str());
}

void SettingsStore::WriteStr(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, const std::wstring& v)
{
    WritePrivateProfileStringW(sec, key, v.c_str(), ini.c_str());
}
