#pragma once
/*
    ViewEvent.h

    [목적]
    - View → Host(Screen)로 전달되는 "UI 이벤트" 표준.
    - View는 '무엇을 실행할지'를 모른다. UI 사실만 올린다.
*/

#include <afxwin.h>  // CPoint
#include <afxstr.h>  // CString

enum class ViewEventType
{
    None = 0,

    // 공통
    Click,              // 버튼 클릭

    // 포커스/입력
    FocusGained,
    FocusLost,

    // EditView
    ValueChanging,      // 편집 중 값 변화(선택)
    ValueCommitted,     // 확정(Enter/포커스아웃)
    EditCanceled,       // 취소(ESC)
};

struct ViewEvent
{
    ViewEventType type = ViewEventType::None;

    // Screen이 관리하는 View 식별자(버튼/에디트 등을 구분)
    int viewId = 0;

    // 마우스 좌표(필요 시)
    CPoint point = CPoint(0, 0);

    // 숫자 값 전달(필요 시)
    double value = 0.0;

    // 문자열 전달(필요 시)
    CString text;
};
