#pragma once
/*
    BaseView.h

    [역할]
    - 모든 커스텀 View의 공통 부모
    - Rect/Visible/Enabled/ViewState 보유
    - HitTest / 마우스 이벤트 기본 처리 틀 제공
    - Host(IViewHost)로 Invalidate / ViewEvent 전달 통로 제공
    - 로직/제어(AppController/SystemState) 접근 금지

    [사용 원칙]
    - Screen은 View 생성/배치/이벤트 라우팅만 한다.
    - View는 Draw/HitTest/상태(UI 전담)만 한다.
*/

#include <afxwin.h>     // CRect, CPoint, CDC
#include "ViewTypes.h"  // ViewState
#include "ViewTheme.h"  // ViewTheme
#include "ViewHost.h"   // IViewHost

class BaseView
{
public:
    BaseView();
    virtual ~BaseView();

    // ------------------------------------------------------------
    // 바인딩(Host/Theme)
    // ------------------------------------------------------------
    /*
        Screen(Host)이 View를 생성한 후 반드시 호출한다.
        - View는 Host를 통해 Invalidate / Event 전달만 수행한다.
        - Theme는 외부에서 주입된 공용 테마를 참조만 한다(소유권 없음).
    */
    void Bind(IViewHost* host, const ViewTheme* theme);

    // ------------------------------------------------------------
    // 기본 속성
    // ------------------------------------------------------------
    void SetRect(const CRect& rc);
    const CRect& GetRect() const { return m_rc; }

    void SetVisible(bool v);
    bool IsVisible() const { return m_visible; }

    void SetEnabled(bool e);
    bool IsEnabled() const { return m_enabled; }

    ViewState GetState() const { return m_state; }
    void SetState(ViewState s);

    // ------------------------------------------------------------
    // 그리기/히트테스트
    // ------------------------------------------------------------
    /*
        Draw:
        - View는 반드시 자기 Rect 영역에 대해 렌더링한다.
        - 배경/테두리/텍스트 등은 View 내부에서 처리한다.
    */
    virtual void Draw(CDC* dc) = 0;

    /*
        HitTest:
        - 기본은 Rect 기반.
        - 특수한 shape가 필요하면 override.
    */
    virtual bool HitTest(CPoint pt) const;

    // ------------------------------------------------------------
    // 마우스 이벤트(기본 틀)
    // ------------------------------------------------------------
    /*
        반환값: 이 View가 이벤트를 소비했으면 true.
        Screen은 top-to-bottom(앞/위 View 우선)로 전달하고,
        소비되면 더 이상 아래로 전달하지 않는다.
    */
    virtual bool OnMouseMove(CPoint pt);
    virtual bool OnLButtonDown(CPoint pt);
    virtual bool OnLButtonUp(CPoint pt);

    // ------------------------------------------------------------
    // 키 입력(입력 View만 override)
    // ------------------------------------------------------------
    /*
        Screen(Host)이 WM_CHAR/WM_KEYDOWN을 수신 후,
        "포커스된 View"에게만 전달하기 위한 인터페이스.
        BaseView 기본 구현은 입력 소비하지 않음(false).
    */
    virtual bool OnChar(UINT ch);
    virtual bool OnKeyDown(UINT vk);

protected:
    // ------------------------------------------------------------
    // 유틸: 화면 갱신 요청
    // ------------------------------------------------------------
    void Invalidate();

    // ------------------------------------------------------------
    // 유틸: Host로 ViewEvent 전달
    // ------------------------------------------------------------
    /*
        View는 여기서 "UI 사실"만 보낸다.
        제어/로직 변환은 Host(Screen)가 한다.
    */
    void SendEvent(const ViewEvent& ev);

protected:
    CRect           m_rc;
    bool            m_visible = true;
    bool            m_enabled = true;
    ViewState       m_state = ViewState::Normal;

    IViewHost* m_host = nullptr;          // 소유권 없음
    const ViewTheme* m_theme = nullptr;        // 소유권 없음
};