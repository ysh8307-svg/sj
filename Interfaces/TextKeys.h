#pragma once
/*
    TextKeys.h

    [목적]
    - UI 표시 문자열(TextKey)은 INI에서 관리한다.
    - 코드에서는 문자열 리터럴 키 사용을 금지하고, 여기 정의된 키만 사용한다.
    - 키는 배포 후 불변(의미/이름 변경 금지)이며, 폐기는 Deprecated 처리만 허용한다.

    [강제 규약]
    - Screen/Popup/Service에서 UI 문자열 하드코딩 금지(키만 전달).
    - Shell(MainFrm) 단일 지점에서만 Key->문자열 해석(UiTextResolver) 수행.
*/
#include <cstdint>

enum class TextKey : std::uint16_t
{
    // TopBar 버튼
    BTN_MAIN = 0,
    BTN_HOME,
    BTN_INIT,
    BTN_START,
    BTN_STOP,
    BTN_MOTOR,
    BTN_VISION,
    BTN_RECIPE,
    BTN_USER,
    BTN_LOG,
    BTN_SETTINGS,
    BTN_IO_MONITOR,
    BTN_MON1,
    BTN_MON2,
    BTN_EXIT,

    // 공용 버튼/타이틀/메시지 (INI 기본 제공 기대)
    TXT_COMMON_OK,
    TXT_COMMON_CANCEL,
    TXT_COMMON_CLOSE,
    TXT_COMMON_TITLE_INFO,
    TXT_COMMON_TITLE_WARNING,
    TXT_COMMON_TITLE_ERROR,
    TXT_COMMON_TITLE_CONFIRM,
    TXT_COMMON_MSG_NOT_IMPLEMENTED,

    // 타이틀
    TITLE_IO_MONITOR,

    // Servo Screen (INI key: SERVO_*)
    TXT_SERVO_MSG_TITLE,

    TXT_SERVO_MODULE_1,
    TXT_SERVO_MODULE_2,
    TXT_SERVO_MODULE_3,
    TXT_SERVO_MODULE_4,
    TXT_SERVO_MODULE_5,
    TXT_SERVO_NAV_PREV,
    TXT_SERVO_NAV_NEXT,

    TXT_SERVO_COL_NO,
    TXT_SERVO_COL_NAME,
    TXT_SERVO_COL_SERVO,
    TXT_SERVO_COL_ALARM,

    TXT_SERVO_BTN_LOAD,
    TXT_SERVO_BTN_SAVE,

    TXT_SERVO_SIG_SERVO_ON,
    TXT_SERVO_SIG_ALARM,
    TXT_SERVO_SIG_READY,
    TXT_SERVO_SIG_INPOS,

    TXT_SERVO_SIG_HOME,
    TXT_SERVO_SIG_EMG,
    TXT_SERVO_SIG_INTERLOCK,
    TXT_SERVO_SIG_LIMIT,

    TXT_SERVO_VAL_ON,
    TXT_SERVO_VAL_OFF,
    TXT_SERVO_VAL_OK,
    TXT_SERVO_VAL_NG,
    TXT_SERVO_VAL_ALARM,
    TXT_SERVO_VAL_NA,
    TXT_SERVO_VAL_0_000_MM,
    TXT_SERVO_VAL_0_0_MMS,
    TXT_SERVO_VAL_0_0_PCT,

    TXT_SERVO_F_POS,
    TXT_SERVO_F_VEL,
    TXT_SERVO_F_TORQUE,
    TXT_SERVO_F_LOAD,
    TXT_SERVO_F_CMD_POS,
    TXT_SERVO_F_CMD_VEL,
    TXT_SERVO_F_ERROR,
    TXT_SERVO_F_STATUS,

    TXT_SERVO_BTN_SERVO_ON,
    TXT_SERVO_BTN_SERVO_OFF,
    TXT_SERVO_BTN_STOP,
    TXT_SERVO_BTN_EMG_STOP,
    TXT_SERVO_BTN_HOME,

    TXT_SERVO_LBL_JOG_SPEED,
    TXT_SERVO_BTN_JOG_PLUS,
    TXT_SERVO_BTN_JOG_MINUS,

    TXT_SERVO_LBL_AXIS_POS,
    TXT_SERVO_LBL_A_POS,
    TXT_SERVO_LBL_B_POS,
    TXT_SERVO_BTN_MOVE_START,
    TXT_SERVO_BTN_MOVE_STOP,
};

inline const wchar_t* TextKeyName(TextKey k)
{
    switch (k)
    {
    case TextKey::BTN_MAIN: return L"BTN_MAIN";
    case TextKey::BTN_HOME: return L"BTN_HOME";
    case TextKey::BTN_INIT: return L"BTN_INIT";
    case TextKey::BTN_START: return L"BTN_START";
    case TextKey::BTN_STOP: return L"BTN_STOP";
    case TextKey::BTN_MOTOR: return L"BTN_MOTOR";
    case TextKey::BTN_VISION: return L"BTN_VISION";
    case TextKey::BTN_RECIPE: return L"BTN_RECIPE";
    case TextKey::BTN_USER: return L"BTN_USER";
    case TextKey::BTN_LOG: return L"BTN_LOG";
    case TextKey::BTN_SETTINGS: return L"BTN_SETTINGS";
    case TextKey::BTN_IO_MONITOR: return L"BTN_IO_MONITOR";
    case TextKey::BTN_MON1: return L"BTN_MON1";
    case TextKey::BTN_MON2: return L"BTN_MON2";
    case TextKey::BTN_EXIT: return L"BTN_EXIT";

    case TextKey::TXT_COMMON_OK: return L"TXT_COMMON_OK";
    case TextKey::TXT_COMMON_CANCEL: return L"TXT_COMMON_CANCEL";
    case TextKey::TXT_COMMON_CLOSE: return L"TXT_COMMON_CLOSE";
    case TextKey::TXT_COMMON_TITLE_INFO: return L"TXT_COMMON_TITLE_INFO";
    case TextKey::TXT_COMMON_TITLE_WARNING: return L"TXT_COMMON_TITLE_WARNING";
    case TextKey::TXT_COMMON_TITLE_ERROR: return L"TXT_COMMON_TITLE_ERROR";
    case TextKey::TXT_COMMON_TITLE_CONFIRM: return L"TXT_COMMON_TITLE_CONFIRM";
    case TextKey::TXT_COMMON_MSG_NOT_IMPLEMENTED: return L"TXT_COMMON_MSG_NOT_IMPLEMENTED";
    case TextKey::TITLE_IO_MONITOR: return L"TITLE_IO_MONITOR";

        // Servo Screen
    case TextKey::TXT_SERVO_MSG_TITLE: return L"SERVO_MSG_TITLE";

    case TextKey::TXT_SERVO_MODULE_1: return L"SERVO_MODULE_1";
    case TextKey::TXT_SERVO_MODULE_2: return L"SERVO_MODULE_2";
    case TextKey::TXT_SERVO_MODULE_3: return L"SERVO_MODULE_3";
    case TextKey::TXT_SERVO_MODULE_4: return L"SERVO_MODULE_4";
    case TextKey::TXT_SERVO_MODULE_5: return L"SERVO_MODULE_5";
    case TextKey::TXT_SERVO_NAV_PREV: return L"SERVO_NAV_PREV";
    case TextKey::TXT_SERVO_NAV_NEXT: return L"SERVO_NAV_NEXT";

    case TextKey::TXT_SERVO_COL_NO: return L"SERVO_COL_NO";
    case TextKey::TXT_SERVO_COL_NAME: return L"SERVO_COL_NAME";
    case TextKey::TXT_SERVO_COL_SERVO: return L"SERVO_COL_SERVO";
    case TextKey::TXT_SERVO_COL_ALARM: return L"SERVO_COL_ALARM";

    case TextKey::TXT_SERVO_BTN_LOAD: return L"SERVO_BTN_LOAD";
    case TextKey::TXT_SERVO_BTN_SAVE: return L"SERVO_BTN_SAVE";

    case TextKey::TXT_SERVO_SIG_SERVO_ON: return L"SERVO_SIG_SERVO_ON";
    case TextKey::TXT_SERVO_SIG_ALARM: return L"SERVO_SIG_ALARM";
    case TextKey::TXT_SERVO_SIG_READY: return L"SERVO_SIG_READY";
    case TextKey::TXT_SERVO_SIG_INPOS: return L"SERVO_SIG_INPOS";

    case TextKey::TXT_SERVO_SIG_HOME: return L"SERVO_SIG_HOME";
    case TextKey::TXT_SERVO_SIG_EMG: return L"SERVO_SIG_EMG";
    case TextKey::TXT_SERVO_SIG_INTERLOCK: return L"SERVO_SIG_INTERLOCK";
    case TextKey::TXT_SERVO_SIG_LIMIT: return L"SERVO_SIG_LIMIT";

    case TextKey::TXT_SERVO_VAL_ON: return L"SERVO_VAL_ON";
    case TextKey::TXT_SERVO_VAL_OFF: return L"SERVO_VAL_OFF";
    case TextKey::TXT_SERVO_VAL_OK: return L"SERVO_VAL_OK";
    case TextKey::TXT_SERVO_VAL_NG: return L"SERVO_VAL_NG";
    case TextKey::TXT_SERVO_VAL_ALARM: return L"SERVO_VAL_ALARM";
    case TextKey::TXT_SERVO_VAL_NA: return L"SERVO_VAL_NA";
    case TextKey::TXT_SERVO_VAL_0_000_MM: return L"SERVO_VAL_0_000_MM";
    case TextKey::TXT_SERVO_VAL_0_0_MMS: return L"SERVO_VAL_0_0_MMS";
    case TextKey::TXT_SERVO_VAL_0_0_PCT: return L"SERVO_VAL_0_0_PCT";

    case TextKey::TXT_SERVO_F_POS: return L"SERVO_F_POS";
    case TextKey::TXT_SERVO_F_VEL: return L"SERVO_F_VEL";
    case TextKey::TXT_SERVO_F_TORQUE: return L"SERVO_F_TORQUE";
    case TextKey::TXT_SERVO_F_LOAD: return L"SERVO_F_LOAD";
    case TextKey::TXT_SERVO_F_CMD_POS: return L"SERVO_F_CMD_POS";
    case TextKey::TXT_SERVO_F_CMD_VEL: return L"SERVO_F_CMD_VEL";
    case TextKey::TXT_SERVO_F_ERROR: return L"SERVO_F_ERROR";
    case TextKey::TXT_SERVO_F_STATUS: return L"SERVO_F_STATUS";

    case TextKey::TXT_SERVO_BTN_SERVO_ON: return L"SERVO_BTN_SERVO_ON";
    case TextKey::TXT_SERVO_BTN_SERVO_OFF: return L"SERVO_BTN_SERVO_OFF";
    case TextKey::TXT_SERVO_BTN_STOP: return L"SERVO_BTN_STOP";
    case TextKey::TXT_SERVO_BTN_EMG_STOP: return L"SERVO_BTN_EMG_STOP";
    case TextKey::TXT_SERVO_BTN_HOME: return L"SERVO_BTN_HOME";

    case TextKey::TXT_SERVO_LBL_JOG_SPEED: return L"SERVO_LBL_JOG_SPEED";
    case TextKey::TXT_SERVO_BTN_JOG_PLUS: return L"SERVO_BTN_JOG_PLUS";
    case TextKey::TXT_SERVO_BTN_JOG_MINUS: return L"SERVO_BTN_JOG_MINUS";

    case TextKey::TXT_SERVO_LBL_AXIS_POS: return L"SERVO_LBL_AXIS_POS";
    case TextKey::TXT_SERVO_LBL_A_POS: return L"SERVO_LBL_A_POS";
    case TextKey::TXT_SERVO_LBL_B_POS: return L"SERVO_LBL_B_POS";
    case TextKey::TXT_SERVO_BTN_MOVE_START: return L"SERVO_BTN_MOVE_START";
    case TextKey::TXT_SERVO_BTN_MOVE_STOP: return L"SERVO_BTN_MOVE_STOP";
    default: return L"";
    }
}

// 키 검증용 순회 리스트(정의된 키 전부)
inline constexpr TextKey kAllTextKeys[] =
{
    TextKey::BTN_MAIN,
    TextKey::BTN_HOME,
    TextKey::BTN_INIT,
    TextKey::BTN_START,
    TextKey::BTN_STOP,
    TextKey::BTN_MOTOR,
    TextKey::BTN_VISION,
    TextKey::BTN_RECIPE,
    TextKey::BTN_USER,
    TextKey::BTN_LOG,
    TextKey::BTN_SETTINGS,
    TextKey::BTN_IO_MONITOR,
    TextKey::BTN_MON1,
    TextKey::BTN_MON2,
    TextKey::BTN_EXIT,

    TextKey::TXT_COMMON_OK,
    TextKey::TXT_COMMON_CANCEL,
    TextKey::TXT_COMMON_CLOSE,
    TextKey::TXT_COMMON_TITLE_INFO,
    TextKey::TXT_COMMON_TITLE_WARNING,
    TextKey::TXT_COMMON_TITLE_ERROR,
    TextKey::TXT_COMMON_TITLE_CONFIRM,
    TextKey::TXT_COMMON_MSG_NOT_IMPLEMENTED,

    TextKey::TITLE_IO_MONITOR,

    // Servo Screen
    TextKey::TXT_SERVO_MSG_TITLE,

    TextKey::TXT_SERVO_MODULE_1,
    TextKey::TXT_SERVO_MODULE_2,
    TextKey::TXT_SERVO_MODULE_3,
    TextKey::TXT_SERVO_MODULE_4,
    TextKey::TXT_SERVO_MODULE_5,
    TextKey::TXT_SERVO_NAV_PREV,
    TextKey::TXT_SERVO_NAV_NEXT,

    TextKey::TXT_SERVO_COL_NO,
    TextKey::TXT_SERVO_COL_NAME,
    TextKey::TXT_SERVO_COL_SERVO,
    TextKey::TXT_SERVO_COL_ALARM,

    TextKey::TXT_SERVO_BTN_LOAD,
    TextKey::TXT_SERVO_BTN_SAVE,

    TextKey::TXT_SERVO_SIG_SERVO_ON,
    TextKey::TXT_SERVO_SIG_ALARM,
    TextKey::TXT_SERVO_SIG_READY,
    TextKey::TXT_SERVO_SIG_INPOS,

    TextKey::TXT_SERVO_SIG_HOME,
    TextKey::TXT_SERVO_SIG_EMG,
    TextKey::TXT_SERVO_SIG_INTERLOCK,
    TextKey::TXT_SERVO_SIG_LIMIT,

    TextKey::TXT_SERVO_VAL_ON,
    TextKey::TXT_SERVO_VAL_OFF,
    TextKey::TXT_SERVO_VAL_OK,
    TextKey::TXT_SERVO_VAL_NG,
    TextKey::TXT_SERVO_VAL_ALARM,
    TextKey::TXT_SERVO_VAL_NA,
    TextKey::TXT_SERVO_VAL_0_000_MM,
    TextKey::TXT_SERVO_VAL_0_0_MMS,
    TextKey::TXT_SERVO_VAL_0_0_PCT,

    TextKey::TXT_SERVO_F_POS,
    TextKey::TXT_SERVO_F_VEL,
    TextKey::TXT_SERVO_F_TORQUE,
    TextKey::TXT_SERVO_F_LOAD,
    TextKey::TXT_SERVO_F_CMD_POS,
    TextKey::TXT_SERVO_F_CMD_VEL,
    TextKey::TXT_SERVO_F_ERROR,
    TextKey::TXT_SERVO_F_STATUS,

    TextKey::TXT_SERVO_BTN_SERVO_ON,
    TextKey::TXT_SERVO_BTN_SERVO_OFF,
    TextKey::TXT_SERVO_BTN_STOP,
    TextKey::TXT_SERVO_BTN_EMG_STOP,
    TextKey::TXT_SERVO_BTN_HOME,

    TextKey::TXT_SERVO_LBL_JOG_SPEED,
    TextKey::TXT_SERVO_BTN_JOG_PLUS,
    TextKey::TXT_SERVO_BTN_JOG_MINUS,

    TextKey::TXT_SERVO_LBL_AXIS_POS,
    TextKey::TXT_SERVO_LBL_A_POS,
    TextKey::TXT_SERVO_LBL_B_POS,
    TextKey::TXT_SERVO_BTN_MOVE_START,
    TextKey::TXT_SERVO_BTN_MOVE_STOP,
};
