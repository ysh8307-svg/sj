#pragma once
/*
    UiTextResolver.h

    [목적]
    - MainFrm의 GetText(Key->문자열) 해석 로직을 분리한다.
    - 향후 UiContext(Theme+Language 통합)로 전환하기 위한 이관 포인트를 확정한다.

    [강제 규약]
    - UI 문자열 해석 정책은 Shell 단일 지점에서만 수행한다.
*/
#include <string>
#include "Interfaces/TextKeys.h"

class UiTextManager;

class UiTextResolver
{
public:
    static std::wstring Resolve(const UiTextManager& catalog, const std::wstring& key);
    static std::wstring Resolve(const UiTextManager& catalog, TextKey key);
};
