#pragma once
#include <cstdint>
#include <string>

// =========================================================
// AppCommand
// - 버튼/입력 이벤트를 "확장 가능한 단일 메시지"로 통일한다.
// - Screen은 ViewId -> AppCommand 변환만 수행한다(정책/판단/제어 금지).
// - AppController는 단일 진입점(Request)에서 정책/상태전이를 수행하고,
//   기능 구현은 각 Manager(Servo/Recipe/Camera...)로 위임한다.
// =========================================================

enum class CommandCategory : std::uint8_t
{
    System = 0,
    Servo,
    Recipe,
    Camera,
    Ui,
};

// UI command set (Shell handled)
enum class UiCmd : std::uint16_t
{
    None = 0,
    User = 1,
    Log = 2,
    Setting = 3,
    IoMonitor = 4,
    Monitor1 = 5,
    Monitor2 = 6,
    Exit = 7,

    // SettingsPopup의 Browse 버튼은 DoModal 금지 규약으로 인해 실제 폴더 선택을 제공하지 않는다.
    // - 기존에는 cmd=1을 임시 예약값으로 사용해 User(=1)과 충돌했으므로 반드시 별도 값으로 분리한다.
    SettingsBrowseNotSupported = 1001,
};

// Servo command set (extend as buttons increase)
enum class ServoCmd : std::uint16_t
{
    None = 0,
    On = 1,
    Off = 2,
    Stop = 3,
    Emg = 4,
    Home = 5,

    JogPlus = 10,
    JogMinus = 11,
    SetJogSpeed = 12,

    MoveStart = 20,
    MoveStop = 21,

    // add more as needed...
};

struct AppCommand
{
    CommandCategory category = CommandCategory::System;

    // sub command (meaning depends on category)
    std::uint16_t cmd = 0;

    // numeric params (axis, speed, position, index etc.)
    std::int32_t arg0 = 0;
    std::int32_t arg1 = 0;

    // optional text param (recipe name, path, etc.)
    std::wstring text{};

    // trace (optional, for logging)
    std::uint32_t reqId = 0;
};
