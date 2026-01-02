#include "pch.h"
#include "ServoAxesStore.h"

#include <windows.h>

#include <filesystem>
#include <fstream>
#include <cctype>

using namespace std;

static unsigned long long FileTimeToU64(const FILETIME& ft)
{
    ULARGE_INTEGER ui;
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return ui.QuadPart;
}

static bool GetLastWriteTimeU64(const std::wstring& fullPath, unsigned long long& out)
{
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(fullPath.c_str(), GetFileExInfoStandard, &fad))
        return false;
    out = FileTimeToU64(fad.ftLastWriteTime);
    return true;
}

static std::wstring Utf8ToWString(const std::string& s)
{
    if (s.empty())
        return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w;
    w.resize((size_t)len);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), len);
    return w;
}

// Minimal JSON reader (strict enough for ServoAxes.json)
// Supported: object, array, string, integer number, true/false/null.
namespace
{
    struct J
    {
        const char* s = nullptr;
        size_t n = 0;
        size_t i = 0;

        explicit J(const std::string& utf8) : s(utf8.c_str()), n(utf8.size()), i(0) {}

        void ws()
        {
            while (i < n)
            {
                unsigned char c = (unsigned char)s[i];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { ++i; continue; }
                break;
            }
        }

        bool eat(char ch)
        {
            ws();
            if (i < n && s[i] == ch) { ++i; return true; }
            return false;
        }

        bool peek(char ch)
        {
            ws();
            return (i < n && s[i] == ch);
        }

        bool readString(std::string& out)
        {
            ws();
            if (i >= n || s[i] != '"')
                return false;
            ++i;
            out.clear();
            while (i < n)
            {
                char c = s[i++];
                if (c == '"')
                    return true;
                if (c == '\\')
                {
                    if (i >= n) return false;
                    char e = s[i++];
                    switch (e)
                    {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: return false; // unicode escape not supported
                    }
                    continue;
                }
                out.push_back(c);
            }
            return false;
        }

        bool skipValue()
        {
            ws();
            if (i >= n) return false;
            if (s[i] == '{')
            {
                ++i;
                ws();
                if (eat('}')) return true;
                while (true)
                {
                    std::string k;
                    if (!readString(k)) return false;
                    if (!eat(':')) return false;
                    if (!skipValue()) return false;
                    if (eat('}')) return true;
                    if (!eat(',')) return false;
                }
            }
            if (s[i] == '[')
            {
                ++i;
                ws();
                if (eat(']')) return true;
                while (true)
                {
                    if (!skipValue()) return false;
                    if (eat(']')) return true;
                    if (!eat(',')) return false;
                }
            }
            if (s[i] == '"')
            {
                std::string tmp;
                return readString(tmp);
            }
            if (std::isdigit((unsigned char)s[i]) || s[i] == '-')
            {
                size_t start = i;
                ++i;
                while (i < n)
                {
                    char c = s[i];
                    if (std::isdigit((unsigned char)c) || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-')
                        ++i;
                    else
                        break;
                }
                return i > start;
            }
            if (strncmp(s + i, "true", 4) == 0) { i += 4; return true; }
            if (strncmp(s + i, "false", 5) == 0) { i += 5; return true; }
            if (strncmp(s + i, "null", 4) == 0) { i += 4; return true; }
            return false;
        }

        bool readInt(int& out)
        {
            ws();
            bool neg = false;
            if (i < n && s[i] == '-') { neg = true; ++i; }
            if (i >= n || !std::isdigit((unsigned char)s[i]))
                return false;
            long long v = 0;
            while (i < n && std::isdigit((unsigned char)s[i]))
            {
                v = v * 10 + (s[i] - '0');
                ++i;
            }
            out = (int)(neg ? -v : v);
            return true;
        }
    };
}

bool ServoAxesStore::ReadFileUtf8(const std::wstring& fullPath, std::string& outUtf8, std::wstring* errMsg)
{
    outUtf8.clear();

    std::ifstream ifs(std::filesystem::path(fullPath), std::ios::binary);
    if (!ifs)
    {
        if (errMsg)
        {
            std::wstring m = L"Cannot open: ";
            m += fullPath;
            *errMsg = m;
        }
        return false;
    }

    std::string data((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    if (data.size() >= 3 && (unsigned char)data[0] == 0xEF && (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF)
        data.erase(0, 3);

    outUtf8 = std::move(data);
    return true;
}

void ServoAxesStore::BuildIndex()
{
    m_cfg.axisIndexById.clear();
    for (size_t i = 0; i < m_cfg.axes.size(); ++i)
        m_cfg.axisIndexById[m_cfg.axes[i].axisId] = i;

    m_cfg.moduleIndexById.clear();
    for (size_t i = 0; i < m_cfg.modules.size(); ++i)
        m_cfg.moduleIndexById[m_cfg.modules[i].moduleId] = i;
}

bool ServoAxesStore::ParseJson(const std::string& utf8, std::wstring* errMsg)
{
    ServoAxesConfig cfg;

    J j(utf8);
    if (!j.eat('{'))
    {
        if (errMsg) *errMsg = L"Invalid JSON (root)";
        return false;
    }

    while (!j.peek('}'))
    {
        std::string k;
        if (!j.readString(k) || !j.eat(':'))
        {
            if (errMsg) *errMsg = L"Invalid JSON (key)";
            return false;
        }

        if (k == "layout")
        {
            if (!j.eat('{')) { if (errMsg) *errMsg = L"Invalid JSON (layout)"; return false; }
            while (!j.peek('}'))
            {
                std::string lk;
                if (!j.readString(lk) || !j.eat(':')) return false;

                if (lk == "leftRatio")
                {
                    if (!j.eat('[')) return false;
                    int a = 4, b = 1, c = 5;
                    if (!j.readInt(a)) return false;
                    j.eat(',');
                    if (!j.readInt(b)) return false;
                    j.eat(',');
                    if (!j.readInt(c)) return false;
                    if (!j.eat(']')) return false;
                    cfg.leftRatioA = a;
                    cfg.leftRatioB = b;
                    cfg.leftRatioC = c;
                }
                else if (lk == "moduleAxisListMaxVisible")
                {
                    int v = 7;
                    if (!j.readInt(v)) return false;
                    cfg.axisListPageSize = (v <= 0 ? 7 : v);
                }
                else
                {
                    if (!j.skipValue()) return false;
                }

                if (j.eat('}')) break;
                if (!j.eat(',')) return false;
            }
            j.eat('}');
        }
        else if (k == "modules")
        {
            if (!j.eat('[')) return false;
            while (!j.peek(']'))
            {
                if (!j.eat('{')) return false;
                ServoModuleInfo m;
                while (!j.peek('}'))
                {
                    std::string mk;
                    if (!j.readString(mk) || !j.eat(':')) return false;

                    if (mk == "id")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        m.moduleId = Utf8ToWString(v);
                    }
                    else if (mk == "name")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        m.name = Utf8ToWString(v);
                    }
                    else if (mk == "imageKey")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        m.imageKey = Utf8ToWString(v);
                    }
                    else if (mk == "axes")
                    {
                        if (!j.eat('[')) return false;
                        while (!j.peek(']'))
                        {
                            std::string aid; if (!j.readString(aid)) return false;
                            m.axisIds.push_back(Utf8ToWString(aid));
                            if (j.eat(']')) break;
                            if (!j.eat(',')) return false;
                        }
                        j.eat(']');
                    }
                    else
                    {
                        if (!j.skipValue()) return false;
                    }

                    if (j.eat('}')) break;
                    if (!j.eat(',')) return false;
                }
                j.eat('}');
                if (!m.moduleId.empty())
                    cfg.modules.push_back(std::move(m));

                if (j.eat(']')) break;
                if (!j.eat(',')) return false;
            }
            j.eat(']');
        }
        else if (k == "axes")
        {
            if (!j.eat('[')) return false;
            while (!j.peek(']'))
            {
                if (!j.eat('{')) return false;
                ServoAxisInfo a;
                while (!j.peek('}'))
                {
                    std::string ak;
                    if (!j.readString(ak) || !j.eat(':')) return false;

                    if (ak == "axisId")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        a.axisId = Utf8ToWString(v);
                    }
                    else if (ak == "axisNo")
                    {
                        int v = 0; if (!j.readInt(v)) return false;
                        a.axisNo = v;
                    }
                    else if (ak == "name")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        a.name = Utf8ToWString(v);
                    }
                    else if (ak == "unit")
                    {
                        std::string v; if (!j.readString(v)) return false;
                        a.unit = Utf8ToWString(v);
                    }
                    else
                    {
                        if (!j.skipValue()) return false;
                    }

                    if (j.eat('}')) break;
                    if (!j.eat(',')) return false;
                }
                j.eat('}');
                if (!a.axisId.empty())
                    cfg.axes.push_back(std::move(a));

                if (j.eat(']')) break;
                if (!j.eat(',')) return false;
            }
            j.eat(']');
        }
        else
        {
            if (!j.skipValue())
            {
                if (errMsg) *errMsg = L"Invalid JSON (value)";
                return false;
            }
        }

        if (j.eat('}')) break;
        if (!j.eat(','))
        {
            if (errMsg) *errMsg = L"Invalid JSON (comma)";
            return false;
        }
    }

    if (cfg.modules.empty() || cfg.axes.empty())
    {
        if (errMsg) *errMsg = L"ServoAxes.json missing modules/axes";
        return false;
    }

    m_cfg = std::move(cfg);
    BuildIndex();
    return true;
}

bool ServoAxesStore::Load(const std::wstring& fullPath, std::wstring* errMsg)
{
    try
    {
        std::string utf8;
        std::wstring e;
        if (!ReadFileUtf8(fullPath, utf8, &e))
        {
            m_valid = false;
            m_lastErr = e;
            if (errMsg) *errMsg = e;
            return false;
        }

        if (!ParseJson(utf8, &e))
        {
            m_valid = false;
            m_lastErr = e;
            if (errMsg) *errMsg = e;
            return false;
        }
    }
    catch (const std::exception& ex)
    {
        m_valid = false;
        m_lastErr = L"ServoAxes load exception";
        if (errMsg) *errMsg = m_lastErr;
        (void)ex;
        return false;
    }
    catch (...)
    {
        m_valid = false;
        m_lastErr = L"ServoAxes load unknown exception";
        if (errMsg) *errMsg = m_lastErr;
        return false;
    }

    unsigned long long t = 0;
    if (GetLastWriteTimeU64(fullPath, t))
        m_lastWriteTime = t;

    m_valid = true;
    m_lastErr.clear();
    return true;
}

bool ServoAxesStore::ReloadIfChanged(const std::wstring& fullPath)
{
    unsigned long long t = 0;
    if (!GetLastWriteTimeU64(fullPath, t))
        return false;

    if (m_valid && t == m_lastWriteTime)
        return false;

    std::wstring e;
    if (!Load(fullPath, &e))
        return false;

    return true;
}
