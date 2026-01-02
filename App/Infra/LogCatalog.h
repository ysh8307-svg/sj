#pragma once

// =========================================================
// LogCatalog
// - 로그 문구는 소스 테이블(여기)에서만 관리한다.
// - 서비스/매니저/스크린은 문자열을 만들지 않는다.
// - 포맷/치환은 Logger 또는 Shell 단일 지점에서 수행한다.
// =========================================================

#include <afx.h>
#include "Interfaces/LogTypes.h"

struct LogTemplate
{
    LogDomain domain;
    const wchar_t* keyName;     // "LOG_SERVO_ON_OK" 처럼 고정
    const wchar_t* tmpl;        // "서보 ON 성공 (axis={0})" 같은 템플릿
};

class LogCatalog
{
public:
    static const LogTemplate& Get(LogKey key);

    // 템플릿 포맷
    // - {0}..{5} 치환
    // - args는 고정 6개
    static CString Format(LogKey key, const LogArgs& args);

    static CString KeyName(LogKey key);
};
