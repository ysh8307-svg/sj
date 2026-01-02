#pragma once
/*
    App/Screens/Servo/ServoScreen.h

    [산업적 코딩 원칙]
    - Screen은 컨테이너(생성/배치/라우팅)만 담당한다.
    - Draw/HitTest/상태는 View가 담당한다.
    - 제어/로직(AppController/SystemState)은 Screen에서 IAppServices::Request로만 전달한다.

    [구현 범위]
    - ServoLayout(LEFT 3:2:4:1) 기준으로 LEFT 영역 View를 배치한다.
    - 신규 Draw 로직 추가 금지: 기존 View(ButtonView/CardView/ListView) 조합만 사용.

    LEFT(3:2:4:1)
      1) TEXT + IMAGE(빈 영역)
      2) MODULE 1~5 (상단) / <, > (하단)
      3) 축 리스트
      4) LOAD(좌) / SAVE(우)
*/

#include <vector>
#include <memory>

#include "App/Screens/Common/BaseScreen.h"

#include "App/View/ViewHost.h"
#include "App/View/ViewTheme.h"
#include "App/View/BaseView.h"
#include "App/View/CardView.h"
#include "App/View/ButtonView.h"
#include "App/View/LabelView.h"
#include "App/View/EditView.h"
#include "App/View/ListView.h"
#include "App/View/SignalCardView.h"
#include "App/View/Form2ColView.h"
#include "ServoLayout.h"
#include "Interfaces/TextKeys.h"

class CServoScreen final : public CBaseScreenWnd, public IViewHost
{
public:
    CServoScreen();
    virtual ~CServoScreen();

    // ScreenManager가 호출하는 표준 생성 경로
    BOOL CreateScreen(CWnd* pParent) override;

    // IScreen
    // - BaseScreenWnd의 Update는 Invalidate만 하므로,
    //   ServoScreen에서는 Snapshot을 View에 주입하여 실시간 표시를 일관되게 만든다.
    void Update(const StateSnapshot& ss) override;

    // 과거 호출 호환용(내부적으로 CreateScreen으로 위임)
    BOOL Create(CWnd* pParent);

protected:
    DECLARE_MESSAGE_MAP()

    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);

    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

private:
    void CreateViews_Once();
    void LayoutViews();
    void DrawViews(CDC* dc);
    void DrawLayoutFrames(CDC* dc);
    BaseView* HitTestTop(CPoint pt);

    // UI 문자열은 Screen에서 생성하지 않고, Shell(MainFrm)의 GetText 경로로만 조회한다.
    // - 누락 키 정책/포맷/치환은 Shell 단일 책임
    CString Txt(TextKey key) const;

    void SetFocusView(BaseView* v);

private:
    // IViewHost
    void InvalidateViewRect(const CRect& rc) override;
    void OnViewEvent(const ViewEvent& ev) override;

private:
    ServoLayout m_layout;
    ViewTheme   m_theme;

    std::vector<std::unique_ptr<BaseView>> m_views;

    // LEFT(3:2:4:1)
    CardView* m_vText = nullptr;      // TEXT 자리
    CardView* m_vImage = nullptr;     // IMAGE(빈 영역) 자리

    ButtonView* m_vModuleBtn[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
    ButtonView* m_vPrev = nullptr;      // <
    ButtonView* m_vNext = nullptr;      // >

    ListView* m_vAxisList = nullptr;  // 축 리스트

    ButtonView* m_vLoad = nullptr;
    ButtonView* m_vSave = nullptr;

    // CENTER(1:1:1:1)
    // C1, C2: IO Signal cards (2x2)
    SignalCardView* m_vC1Sig[4] = { nullptr, nullptr, nullptr, nullptr };
    SignalCardView* m_vC2Sig[4] = { nullptr, nullptr, nullptr, nullptr };

    // C3, C4: 2열 폼(값+단위 문자열)
    Form2ColView* m_vC3Form = nullptr;
    Form2ColView* m_vC4Form = nullptr;

    // RIGHT(3:3:4)
    // R1: Servo control buttons (2x2)
    ButtonView* m_vServoOn = nullptr;
    ButtonView* m_vServoOff = nullptr;
    ButtonView* m_vStop = nullptr;
    ButtonView* m_vEmgStop = nullptr;
    ButtonView* m_vHome = nullptr;

    // R2: Jog controls
    LabelView* m_vJogSpeedLabel = nullptr;
    EditView* m_vJogSpeedEdit = nullptr;
    ButtonView* m_vJogPlus = nullptr;
    ButtonView* m_vJogMinus = nullptr;

    // R3: Position move controls
    LabelView* m_vAxisPosText = nullptr;
    LabelView* m_vAPosLabel = nullptr;
    EditView* m_vAPosEdit = nullptr;
    LabelView* m_vBPosLabel = nullptr;
    EditView* m_vBPosEdit = nullptr;
    ButtonView* m_vMoveStart = nullptr;
    ButtonView* m_vMoveStop = nullptr;


    // 입력 상태
    BaseView* m_captureView = nullptr;
    // Hover 대상은 Screen에서 추적한다.
    // - View는 OnMouseMove를 받아야 Hover/Normal 전환을 수행한다.
    // - Screen이 HitTestTop이 되는 View에만 전달하면, 빈 공간/다른 View로 이동 시
    //   이전 Hover가 해제되지 않아 상태가 꼬일 수 있다.
    BaseView* m_hoverView = nullptr;
    BaseView* m_focusView = nullptr;
    bool m_inited = false;
};
