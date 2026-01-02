#pragma once
#include "StateSnapshot.h"
#include "AppCommand.h"
#include "TextKeys.h"
#include <cstdint>
#include <string>

enum class ActionType : std::uint8_t
{
    Init = 0,
    StartCycle,
    StopCycle,
    SettingsReload,
    SettingsSave,
};

class IAppServices
{
public:
    virtual ~IAppServices() = default;

    // 화면 전환은 이 통로만
    virtual void Navigate(ScreenType target) = 0;

    // View는 장치/시퀀스를 직접 호출 금지 → Request만
    virtual void Request(ActionType action) = 0;
    virtual void Request(const AppCommand& cmd) = 0; // 확장형 단일 커맨드

    // View는 판단 금지 → Snapshot만 받아서 표시
    virtual StateSnapshot GetSnapshot() const = 0;

    // UI 텍스트는 언어 파일에서만
    // - 강제 규약: Screen/Popup에서는 문자열 키(std::wstring) 사용 금지.
    // - Shell(MainFrm)에서만 TextKey -> 표시 문자열 해석을 수행한다.
    virtual std::wstring GetText(TextKey key) const = 0;

    // (레거시) 기존 코드 호환용. 신규 Screen/Popup에서는 사용 금지.
    virtual std::wstring GetText(const std::wstring& key) const = 0;


    // Servo axes/module configuration (JSON)
    // - Screen은 표시/선택만 수행한다.
    // - 로딩/변경 감지는 Shell(Service)에서 수행한다.
    virtual const struct ServoAxesConfig* GetServoAxesConfig() const = 0;
};
