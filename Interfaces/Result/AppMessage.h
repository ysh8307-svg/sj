#pragma once

#include <afxstr.h>

// =========================================================
// AppMessage (앱 공통 메시지 모델)
// - Screen/Manager는 모달 UI를 직접 생성/호출하지 않는다.
// - Shell(MainFrm) 단일 경로(PopupHost→AppMessageBoxWnd)에서만 표시한다.
// - TextKey 해석(키→문자열)과 누락 정책은 Shell(MainFrm)에만 존재한다.
//   따라서 AppMessage에는 "표시할 문자열"만 담아 전달한다.
// =========================================================

enum class MsgSeverity : int
{
    Info = 0,
    Warning = 1,
    Error = 2,
    Question = 3,
};

enum class MsgButtons : int
{
    Ok = 0,
    YesNo = 1,
};

enum class MsgResult : int
{
    None = 0,
    Ok = 1,
    Yes = 2,
    No = 3,
    Closed = 4,
};

struct AppMessage
{
    int msgId = 0;              // 추적/진단용 ID
    MsgSeverity severity{};
    MsgButtons buttons{};
    CString title;              // Shell에서 해석된 문자열
    CString text;               // Shell에서 해석된 문자열
    CString src;                // 호출자 태그(선택)
};
