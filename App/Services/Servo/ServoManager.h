#pragma once

#include <mutex>
#include <cstdint>
#include <thread>
#include <atomic>
#include <chrono>

// ServoManager
// - Service 계층의 "구현 담당" (하드웨어/드라이버 호출 위치)
// - 정책/인터락/상태전이는 AppController에서 수행한다.
// - Screen/MainFrm 직접 의존 금지.
class ServoManager
{
public:
    struct Status
    {
        bool ready = false;      // 통신/장치 준비 상태
        bool servoOn = false;    // 서보 ON 상태
        bool hasAlarm = false;   // 알람 존재
        int  alarmCode = 0;      // 알람 코드(없으면 0)
    };

public:
    ServoManager() = default;

    // 초기화(드라이버 오픈/핸들 생성이 필요한 경우 여기서 수행)
    bool Initialize();
    void Shutdown();

    // 주기 호출(폴링이 필요한 경우 내부에서 상태 갱신)
    void Tick();

    // 제어 요청(실제 하드웨어 제어는 여기서 수행)
    bool RequestServoOn();
    bool RequestServoOff();
    bool RequestAlarmReset();

    // Motion commands (base/stub)
    bool RequestStop();
    bool RequestEmgStop();
    bool RequestHome();

    // Jog/Move (base/stub)
    bool RequestJogPlus(std::int32_t speedMilli);
    bool RequestJogMinus(std::int32_t speedMilli);
    bool RequestSetJogSpeed(std::int32_t speedMilli);
    bool RequestMoveStart(std::int32_t posAMilli, std::int32_t posBMilli);
    bool RequestMoveStop();

    // 상태 조회(AppController가 Snapshot 생성 시 활용)
    Status GetStatus() const;

private:
    bool EnsureInitialized();

    // 내부 구현(현재는 베이스/스텁: 하드웨어 연동 시 여기에 연결)
    bool Hw_Open();
    void Hw_Close();
    bool Hw_ServoOn();
    bool Hw_ServoOff();
    bool Hw_AlarmReset();
    bool Hw_Stop();
    bool Hw_EmgStop();
    bool Hw_Home();
    bool Hw_Jog(bool plus, std::int32_t speedMilli);
    bool Hw_SetJogSpeed(std::int32_t speedMilli);
    bool Hw_MoveStart(std::int32_t posAMilli, std::int32_t posBMilli);
    bool Hw_MoveStop();
    bool Hw_ReadStatus(Status& out) const;

private:
    mutable std::mutex m_mtx{};
    bool m_inited = false;

    // 베이스 스텁 상태값
    Status m_status{};

    // 3-Loop 규약: UI Timer에서 Tick을 호출하지 않고, Service 내부 폴링 스레드로 분리한다.
    std::thread       m_pollThread{};
    std::atomic<bool> m_pollRun{ false };
    std::uint32_t     m_pollIntervalMs = 200;
};
