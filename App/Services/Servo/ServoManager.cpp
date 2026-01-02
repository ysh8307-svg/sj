#include "pch.h"
#include "ServoManager.h"


bool ServoManager::Initialize()
{
    bool needStartThread = false;

    {
        std::lock_guard<std::mutex> lock(m_mtx);

        if (m_inited)
            return true;

        if (!Hw_Open())
            return false;

        m_inited = true;
        needStartThread = true;
    }

    // 3-Loop 규약: UI Timer에서 Tick 호출 금지.
    // Service 내부 폴링 스레드를 기동한다. (락 외부에서 시작)
    if (needStartThread)
    {
        m_pollRun = true;
        m_pollThread = std::thread([this]()
        {
            while (m_pollRun)
            {
                this->Tick();
                std::this_thread::sleep_for(std::chrono::milliseconds(m_pollIntervalMs));
            }
        });
    }

    return true;
}

void ServoManager::Shutdown()
{
    // 폴링 스레드 종료(Join)
    m_pollRun = false;
    if (m_pollThread.joinable())
        m_pollThread.join();

    std::lock_guard<std::mutex> lock(m_mtx);
    if (!m_inited)
        return;

    Hw_Close();
    m_inited = false;
}

bool ServoManager::EnsureInitialized()
{
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        if (m_inited)
            return true;
    }
    // IMPORTANT: Initialize() takes the same mutex. Call it without holding m_mtx.
    return Initialize();
}

void ServoManager::Tick()
{
    std::lock_guard<std::mutex> lock(m_mtx);

    if (!m_inited)
        return;

    Status st{};
    if (Hw_ReadStatus(st))
    {
        m_status = st;
    }
    else
    {
        // 폴링 실패는 통신 문제일 수 있으므로 ready만 false 처리(과도한 상태 변경 금지)
        m_status.ready = false;
    }
}

bool ServoManager::RequestServoOn()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_ServoOn();
    if (!ok)
    {
        return false;
    }

    // 성공 시 내부 스텁 상태 반영(실기 연동 시엔 Hw_ReadStatus로 동기화 권장)
    m_status.ready = true;
    m_status.servoOn = true;

    return true;
}

bool ServoManager::RequestServoOff()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_ServoOff();
    if (!ok)
    {
        return false;
    }

    m_status.ready = true;
    m_status.servoOn = false;

    return true;
}

bool ServoManager::RequestAlarmReset()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_AlarmReset();
    if (!ok)
    {
        return false;
    }

    // 알람 리셋 성공 시
    m_status.ready = true;
    m_status.hasAlarm = false;
    m_status.alarmCode = 0;

    return true;
}

bool ServoManager::RequestStop()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_Stop();
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestEmgStop()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_EmgStop();
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestHome()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_Home();
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestJogPlus(std::int32_t speedMilli)
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_Jog(true, speedMilli);
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestJogMinus(std::int32_t speedMilli)
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_Jog(false, speedMilli);
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestSetJogSpeed(std::int32_t speedMilli)
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_SetJogSpeed(speedMilli);
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestMoveStart(std::int32_t posAMilli, std::int32_t posBMilli)
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_MoveStart(posAMilli, posBMilli);
    if (!ok)
    {
        return false;
    }
    return true;
}

bool ServoManager::RequestMoveStop()
{
    if (!EnsureInitialized())
        return false;

    std::lock_guard<std::mutex> lock(m_mtx);
    const bool ok = Hw_MoveStop();
    if (!ok)
    {
        return false;
    }
    return true;
}

ServoManager::Status ServoManager::GetStatus() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_status;
}

bool ServoManager::Hw_Open()
{
    // TODO: 실제 드라이버/통신 오픈 코드 연결
    // 베이스: 오픈 성공으로 가정
    m_status.ready = true;
    return true;
}

void ServoManager::Hw_Close()
{
    // TODO: 실제 드라이버/통신 종료 코드 연결
}

bool ServoManager::Hw_ServoOn()
{
    // TODO: 실제 서보 ON 시퀀스 연결(예: 드라이버 API)
    // 베이스: 알람 상태면 실패 처리(현장형 방어)
    if (m_status.hasAlarm)
        return false;

    return true;
}

bool ServoManager::Hw_ServoOff()
{
    // TODO: 실제 서보 OFF 시퀀스 연결
    return true;
}

bool ServoManager::Hw_AlarmReset()
{
    // TODO: 실제 알람 리셋 연결
    return true;
}

bool ServoManager::Hw_Stop()
{
    // TODO: 실제 STOP 연결
    return true;
}

bool ServoManager::Hw_EmgStop()
{
    // TODO: 실제 EMG STOP 연결
    return true;
}

bool ServoManager::Hw_Home()
{
    // TODO: 실제 HOME 연결
    return true;
}

bool ServoManager::Hw_Jog(bool /*plus*/, std::int32_t /*speedMilli*/)
{
    // TODO: 실제 JOG 연결
    return true;
}

bool ServoManager::Hw_SetJogSpeed(std::int32_t /*speedMilli*/)
{
    // TODO: 실제 속도 설정 연결
    return true;
}

bool ServoManager::Hw_MoveStart(std::int32_t /*posAMilli*/, std::int32_t /*posBMilli*/)
{
    // TODO: 실제 MOVE START 연결
    return true;
}

bool ServoManager::Hw_MoveStop()
{
    // TODO: 실제 MOVE STOP 연결
    return true;
}

bool ServoManager::Hw_ReadStatus(Status& out) const
{
    // TODO: 실제 상태 읽기 연결
    // 베이스: 내부 상태를 그대로 반환
    out = m_status;
    return true;
}
