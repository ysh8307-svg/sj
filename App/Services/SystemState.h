#pragma once
#include "Interfaces/StateSnapshot.h"

class SystemState
{
public:
    const StateSnapshot& Snapshot() const { return m_ss; }

    void SetActiveScreen(ScreenType t) { m_ss.activeScreen = t; }
    void SetRole(UserRole r) { m_ss.role = r; }
    void SetRunning(bool v) { m_ss.isRunning = v; }
    void SetAlarm(bool v) { m_ss.hasAlarm = v; }
    void SetServoOn(bool v) { m_ss.servoOn = v; }
    void SetCameraLive(bool v) { m_ss.cameraLive = v; }

    // Field debugging (required)
    void SetLastCommand(const LastCommandRecord& r)
    {
        m_ss.lastCmd = r;
    }

    // IO (updated by IoManager)
    void SetIoImage(const std::array<std::uint8_t, 100>& di,
        const std::array<std::uint8_t, 100>& do_,
        const std::array<int, 16>& ai,
        const std::array<int, 16>& ao)
    {
        //m_ss.di = di;
        //m_ss.do_ = do_;
       // m_ss.ai = ai;
        //m_ss.ao = ao;
    }

    void SetIoHealth(bool connected, int updateAgeMs, int errorCode)
    {
        // m_ss.ioConnected = connected;
         //m_ss.ioUpdateAgeMs = updateAgeMs;
         //m_ss.ioErrorCode = errorCode;
    }

private:
    StateSnapshot m_ss{};
};
