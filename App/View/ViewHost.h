#pragma once
/*
    ViewHost.h

    [목적]
    - View가 특정 Screen(CWnd 파생) 구현에 직접 의존하지 않도록 Host 인터페이스로 분리.
    - View는 Invalidate 요청 + ViewEvent 전달만 한다.
*/

#include <afxwin.h> // CRect
#include "ViewEvent.h"

class IViewHost
{
public:
    virtual ~IViewHost() = default;

    /*
        InvalidateViewRect(rc)
        - View가 자신의 영역만 다시 그려달라고 요청할 때 사용.
    */
    virtual void InvalidateViewRect(const CRect& rc) = 0;

    /*
        OnViewEvent(ev)
        - View 내부에서 발생한 UI 이벤트를 Host(Screen)로 전달.
        - Host는 이를 Action으로 매핑하거나, 다른 View에 포커스를 넘기거나, 화면 전환을 수행한다.
    */
    virtual void OnViewEvent(const ViewEvent& ev) = 0;
};
