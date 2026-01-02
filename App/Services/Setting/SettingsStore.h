#pragma once

#include <string>

// Software-only settings loaded from config\app.ini
struct AppSettings
{
    // [LANGUAGE]
    std::wstring languageCode = L""; // applied on next startup

    // [STARTUP]
    bool autoStart = false;
    bool restoreLastState = true;
    bool singleInstance = true;

    // [BACKUP]
    bool autoBackupOnChange = true;
    std::wstring backupSchedule = L"DAILY"; // NONE | ON_START | DAILY | EVERY_N_DAYS
    int backupIntervalDays = 7;             // valid when schedule == EVERY_N_DAYS
    int backupRetentionCount = 10;

    // [UI]
    int uiScale = 100; // 100 / 125 / 150
    bool startFullscreen = false;
    bool alwaysOnTop = false;
    bool showStatusBar = true;

    // [ERROR]
    bool collectLogOnError = true;
    bool autoRestartFatal = false;

    // [PATH]
    std::wstring configDir;
    std::wstring settingDir;
    std::wstring recipeDir;
    std::wstring logDir;
    std::wstring dbDir;
    std::wstring visionDir;

    // [SERVO]
    // - JSON file name (relative to configDir)
    std::wstring servoAxesJson = L"ServoAxes.json";

    // [IO]
    // - JSON file name only (relative to configDir)
    std::wstring ioDiJson = L"io_di.json";
    std::wstring ioDoJson = L"io_do.json";
    std::wstring ioAiJson = L"io_ai.json";
    std::wstring ioAoJson = L"io_ao.json";
};

class SettingsStore
{
public:
    bool LoadOrCreate(const std::wstring& appIniPath);
    bool Reload();
    bool Save(const AppSettings& s);

    const AppSettings& Get() const { return m_cur; }
    const std::wstring& IniPath() const { return m_iniPath; }

private:
    bool LoadInternal();
    bool EnsurePaths(AppSettings& s, bool writeBackIfChanged);
    static bool EnsureDir(const std::wstring& path);

    static int  ReadInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int def);
    static bool ReadBool01(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, bool def);
    static std::wstring ReadStr(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, const std::wstring& def);

    static void WriteInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int v);
    static void WriteStr(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, const std::wstring& v);

private:
    std::wstring m_iniPath;
    AppSettings m_cur;
};
