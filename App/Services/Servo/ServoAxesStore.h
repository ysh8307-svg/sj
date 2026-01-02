#pragma once

#include <string>
#include <vector>
#include <unordered_map>

// Servo axes/module configuration (loaded from configDir\ServoAxes.json)
// - Screen에서는 표시/선택에만 사용한다.

struct ServoAxisInfo
{
    std::wstring axisId; // stable key in config
    int axisNo = 0;      // 1-based (optional)
    std::wstring name;   // display name
    std::wstring unit;   // mm/deg...
};

struct ServoModuleInfo
{
    std::wstring moduleId;
    std::wstring name;
    std::wstring imageKey; // module picture key (resource mapping later)
    std::vector<std::wstring> axisIds; // axisId list
};

struct ServoAxesConfig
{
    // LEFT ratio (4:1:5)
    int leftRatioA = 4;
    int leftRatioB = 1;
    int leftRatioC = 5;

    int axisListPageSize = 7;

    std::vector<ServoModuleInfo> modules;
    std::vector<ServoAxisInfo> axes;

    // quick lookup
    std::unordered_map<std::wstring, size_t> axisIndexById;
    std::unordered_map<std::wstring, size_t> moduleIndexById;
};

class ServoAxesStore
{
public:
    bool Load(const std::wstring& fullPath, std::wstring* errMsg = nullptr);
    bool ReloadIfChanged(const std::wstring& fullPath);

    const ServoAxesConfig* Get() const { return m_valid ? &m_cfg : nullptr; }
    const std::wstring& LastError() const { return m_lastErr; }

private:
    bool ReadFileUtf8(const std::wstring& fullPath, std::string& outUtf8, std::wstring* errMsg);
    bool ParseJson(const std::string& utf8, std::wstring* errMsg);
    void BuildIndex();

private:
    bool m_valid = false;
    ServoAxesConfig m_cfg;

    unsigned long long m_lastWriteTime = 0; // FILETIME as u64
    std::wstring m_lastErr;
};
