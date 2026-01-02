#pragma once
/*
    SignalCardView.h (신규)

    [목적]
    - IO/상태 신호를 카드 형태로 표시한다.
    - 카드 왼쪽에 상태 스트라이프(색상 바)를 표시한다.
      예) Servo ON 신호 ON이면 녹색(okColor)

    [산업적 유지보수 원칙]
    - View는 표시만 담당한다(로직/판단 없음).
    - 상태/값 갱신은 Screen에서 SetState/SetValueText로 주입한다.
    - Theme를 사용하여 기존 톤과 통일한다.

    [표시]
    - 상단 1줄: 좌측 Title, 우측 ValueText(ON/OFF 등)
    - Stripe 폭은 고정(기본 6px). 필요 시 SetStripeWidth로 조정.
*/

#include "BaseView.h"

class SignalCardView : public BaseView
{
public:
    enum class State
    {
        Off = 0,
        On,
        Alarm,
    };

public:
    SignalCardView();

    void SetTitle(const CString& title) { m_title = title; Invalidate(); }
    const CString& GetTitle() const { return m_title; }

    void SetValueText(const CString& text) { m_valueText = text; Invalidate(); }
    const CString& GetValueText() const { return m_valueText; }

    void SetState(State st) { m_state = st; Invalidate(); }
    State GetState() const { return m_state; }

    void SetStripeWidth(int w) { m_stripeW = (w < 0 ? 0 : w); Invalidate(); }
    int GetStripeWidth() const { return m_stripeW; }

public:
    void Draw(CDC* dc) override;

private:
    CString m_title;
    CString m_valueText;
    State   m_state = State::Off;
    int     m_stripeW = 6;
};
