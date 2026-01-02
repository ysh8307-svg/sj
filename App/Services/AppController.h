#pragma once
#include <cstdint>
#include "Interfaces/IAppServices.h"
#include "SystemState.h"
#include "InterlockManager.h"
#include "SequenceManager.h"
#include "app/Services/Servo/ServoManager.h"
#include "App/Services/Setting/SettingsManager.h"

class AppController
{
public:
    AppController(SystemState& st, InterlockManager& il, SequenceManager& seq, ServoManager& servo, SettingsManager& settings)
        : m_state(st), m_interlock(il), m_seq(seq), m_servo(servo), m_settings(settings) {
    }

    void Request(ActionType action);
    void Request(ActionType action, std::uint32_t reqId, const wchar_t* screen);
    void Request(const AppCommand& cmd);
    StateSnapshot GetSnapshot() const;

    // Settings는 파일 I/O 및 후처리(언어/로그경로)가 수반되므로 Controller 단일 진입점에서 처리한다.
    bool HandleSettingsReload(std::uint32_t reqId, const wchar_t* screen);
    bool HandleSettingsSave(const AppSettings& s, std::uint32_t reqId, const wchar_t* screen);

    void SetActiveScreen(ScreenType t);

private:
    SystemState& m_state;
    InterlockManager& m_interlock;
    SequenceManager& m_seq;
    ServoManager& m_servo;
    SettingsManager& m_settings;

    void HandleServoCommand(const AppCommand& cmd);
    void HandleServoCommand(const AppCommand& cmd, std::uint32_t reqId);
};
