#pragma once
#include <afxwin.h>
#include "IAppServices.h"

class IScreen
{
public:
    virtual ~IScreen() = default;

    virtual BOOL CreateScreen(CWnd* pParent) = 0;
    virtual void OnEnter() = 0;
    virtual void OnLeave() = 0;
    virtual void OnResize(const CRect& rc) = 0;

    // View는 인터페이스만 주입받는다 (핵심 규칙)
    virtual void Bind(IAppServices* services) = 0;

    // UI 갱신 루프는 Shell에서 1개로 Push
    virtual void Update(const StateSnapshot& ss) = 0;

    virtual CWnd* AsWnd() = 0;
};
