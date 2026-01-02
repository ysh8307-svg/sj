#include "pch.h"
#include "BaseView.h"

/*
    BaseView.cpp

    [구현 포인트]
    - BaseView는 "동작 정책"을 과도하게 강제하지 않는다.
      (각 View의 성격이 다르므로, 기본은 최대한 중립)
    - 공통적으로 필요한 "Invalidate / HitTest / 상태 기본 처리"만 제공한다.
*/

BaseView::BaseView()
{
}

BaseView::~BaseView()
{
}

void BaseView::Bind(IViewHost* host, const ViewTheme* theme)
{
    // View는 Host/Theme를 소유하지 않는다(참조만).
    m_host = host;
    m_theme = theme;
}

void BaseView::SetRect(const CRect& rc)
{
    m_rc = rc;
    Invalidate();
}

void BaseView::SetVisible(bool v)
{
    if (m_visible == v)
        return;

    m_visible = v;
    Invalidate();
}

void BaseView::SetEnabled(bool e)
{
    if (m_enabled == e)
        return;

    m_enabled = e;

    // Enabled가 꺼지면 상태도 Disabled로 정리
    if (!m_enabled)
        m_state = ViewState::Disabled;
    else
        m_state = ViewState::Normal;

    Invalidate();
}

void BaseView::SetState(ViewState s)
{
    if (m_state == s)
        return;

    // Disabled일 때 다른 상태로 바꾸지 않게 방어(현장 UI 안전)
    if (!m_enabled)
    {
        m_state = ViewState::Disabled;
        return;
    }

    m_state = s;
    Invalidate();
}

bool BaseView::HitTest(CPoint pt) const
{
    if (!m_visible)
        return false;
    return m_rc.PtInRect(pt) ? true : false;
}

bool BaseView::OnMouseMove(CPoint /*pt*/)
{
    // 기본 View는 소비하지 않는다(파생에서 필요 시 처리)
    return false;
}

bool BaseView::OnLButtonDown(CPoint /*pt*/)
{
    // 기본 View는 소비하지 않는다(파생에서 필요 시 처리)
    return false;
}

bool BaseView::OnLButtonUp(CPoint /*pt*/)
{
    // 기본 View는 소비하지 않는다(파생에서 필요 시 처리)
    return false;
}

bool BaseView::OnChar(UINT /*ch*/)
{
    // 기본 View는 키 입력을 소비하지 않는다.
    return false;
}

bool BaseView::OnKeyDown(UINT /*vk*/)
{
    // 기본 View는 키 입력을 소비하지 않는다.
    return false;
}

void BaseView::Invalidate()
{
    if (!m_host)
        return;

    // View는 "자기 영역"만 갱신 요청한다.
    m_host->InvalidateViewRect(m_rc);
}

void BaseView::SendEvent(const ViewEvent& ev)
{
    if (!m_host)
        return;

    m_host->OnViewEvent(ev);
}
