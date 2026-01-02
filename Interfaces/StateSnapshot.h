#pragma once
#include <cstdint>
#include <array>
#include <cstddef>

#include "Interfaces/LogTypes.h"

enum class ScreenType : std::uint8_t
{
    Home = 0,
    InitSeq,
    Servo,
    Recipe,
    Camera,
    // Log screen is planned (not implemented in current milestone)
    // Log,
};

enum class UserRole : std::uint8_t
{
    User = 0,
    Admin,
};

// =========================================================
// TopBar UI state
// - View(TopBarWnd)는 아래 상태를 "계산"하지 않고 "표시"만 한다.
// - 정책(Enable/Checked 결정)은 Service(AppController)에서 결정.
// =========================================================
enum class TopBarBtn : std::uint8_t
{
    Home = 0,
    Init,
    Start,
    Stop,
    Motor,
    Recipe,
    Vision,
    User,
    Log,
    Setting,
    Io,
    Mon1,
    Mon2,
    Exit,
    Count
};

struct UiBtnState
{
    bool enabled = true;
    bool checked = false;
};

struct UiTopBarState
{
    std::array<UiBtnState, static_cast<size_t>(TopBarBtn::Count)> btn{};
};

struct StateSnapshot
{
    ScreenType activeScreen = ScreenType::Home;

    UserRole role = UserRole::Admin; // currently fixed to Admin (future: login popup)

    bool isRunning = false;
    bool hasAlarm = false;
    bool interlockOk = true;
    bool servoOn = false; // placeholder (future: real HW state)
    bool servoReady = false;      // ServoManager::Status.ready
    int  servoAlarmCode = 0;      // ServoManager::Status.alarmCode (0=none)
    bool cameraLive = false;

    // ---------------------------------------------------------
    // Last command/result (field debugging) - 강제 규약
    // - 문자열 저장 금지. key+args만 저장한다.
    // - 표시 문자열 생성은 Shell/Logger 단일 지점에서 수행한다.
    // ---------------------------------------------------------
    LastCommandRecord lastCmd{};

    int  homeStatusBlinkIndex = -1;  // 0~4 (INIT~ALARM), -1 = none
    bool homeStatusBlinkOn = false;
    // UI(TopBar) 표시 전용 상태
    UiTopBarState topBar{};
};

// HomeScreen STATUS blink (1번 영역)

