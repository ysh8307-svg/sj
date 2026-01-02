#pragma once
/*
    ViewTypes.h

    [고정 원칙]
    - View 계층은 "UI 전담"이다.
    - 장비 제어/로직(Action, Controller, SystemState 등)은 절대 포함하지 않는다.
*/

enum class ViewState
{
    Normal = 0,
    Hover,
    Pressed,
    Disabled,
};
