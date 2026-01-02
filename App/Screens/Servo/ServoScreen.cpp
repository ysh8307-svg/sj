#include "pch.h"
#include "ServoScreen.h"
#include "App/Infra/Logger.h"
#include "Interfaces/AppCommand.h"
#include <cmath>
#include <vector>

namespace
{
    // ---------------------------------------------------------------------
    // View ID
    // - Screen에서 ViewEvent 매핑 시에도 동일 ID를 사용한다.
    // - 숫자 하드코딩을 분산시키지 않기 위해 여기서만 정의한다.
    // ---------------------------------------------------------------------
    enum : int
    {
        VID_MODULE_1 = 110,
        VID_MODULE_2 = 111,
        VID_MODULE_3 = 112,
        VID_MODULE_4 = 113,
        VID_MODULE_5 = 114,
        VID_MODULE_PREV = 120,
        VID_MODULE_NEXT = 121,
        VID_LOAD = 130,
        VID_SAVE = 131,
        ////////////////////////////////
        VID_C1_SIG_0 = 200,
        VID_C1_SIG_1 = 201,
        VID_C1_SIG_2 = 202,
        VID_C1_SIG_3 = 203,
        VID_C2_SIG_0 = 210,
        VID_C2_SIG_1 = 211,
        VID_C2_SIG_2 = 212,
        VID_C2_SIG_3 = 213,

        // RIGHT controls
        VID_SERVO_ON = 300,
        VID_SERVO_OFF = 301,
        VID_SERVO_STOP = 302,
        VID_SERVO_EMG = 303,
        VID_SERVO_HOME = 304,

        VID_JOG_SPEED = 320,
        VID_JOG_PLUS = 321,
        VID_JOG_MINUS = 322,

        VID_POS_A = 340,
        VID_POS_B = 341,
        VID_MOVE_START = 342,
        VID_MOVE_STOP = 343,
    };

    // ---------------------------------------------------------------------
    // UI Metrics
    // - 좌측 UI 배치의 기준값을 한 곳에 모아서 유지보수성을 높인다.
    // - DPI 대응이 필요하면 여기만 조정한다.
    // ---------------------------------------------------------------------
    // Servo 화면의 간격/치수는 Theme(ViewTheme)에서만 가져온다. (하드코딩 금지)

    static std::int32_t ToMilli(double v)
    {
        // UI 입력(double)을 Command 파라미터(int32)로 전달하기 위한 고정 스케일.
        // 실장비/단위 정책은 AppController/Manager에서 단일화하는 것을 원칙으로 한다.
        return (std::int32_t)llround(v * 1000.0);
    }

    template <typename T, typename... Args>
    T* AddView(std::vector<std::unique_ptr<BaseView>>& views, IViewHost* host, ViewTheme* theme, Args&&... args)
    {
        auto v = std::make_unique<T>(std::forward<Args>(args)...);
        v->Bind(host, theme);
        T* out = v.get();
        views.push_back(std::move(v));
        return out;
    }
}

BEGIN_MESSAGE_MAP(CServoScreen, CBaseScreenWnd)
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_CHAR()
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()

CServoScreen::CServoScreen()
{
    // Theme 색/폰트는 외부에서 ViewTheme에 반영된 값을 사용한다.
}

CString CServoScreen::Txt(TextKey key) const
{
    // Screen/Popup에서 문자열을 만들지 않는다.
    // - 해석/포맷/누락 정책은 Shell(MainFrm) 단일 책임
    if (!m_services)
        return CString(TextKeyName(key));

    const std::wstring w = m_services->GetText(key);
    return CString(w.c_str());
}

CServoScreen::~CServoScreen()
{
    // unique_ptr로 자동 해제
}

BOOL CServoScreen::CreateScreen(CWnd* pParent)
{
    // 중요: BaseScreenWnd 정책(WS_VISIBLE 없이 숨김 생성) 준수
    if (!CBaseScreenWnd::CreateScreen(pParent))
        return FALSE;

    // View는 최초 1회만 생성 후, Layout만 갱신한다.
    CreateViews_Once();
    LayoutViews();
    return TRUE;
}

void CServoScreen::Update(const StateSnapshot& ss)
{
    // BaseScreenWnd가 유지하는 스냅샷을 갱신하고,
    // ServoScreen에서 관리하는 View에 상태를 주입한 뒤 렌더링을 요청한다.
    m_last = ss;

    // View가 아직 생성되지 않았으면 Base 동작과 동일하게 무시한다.
    if (!m_inited)
    {
        Invalidate(FALSE);
        return;
    }

    // C1 신호(2x2): SERVO ON / ALARM / READY / INPOS
    if (m_vC1Sig[0])
    {
        m_vC1Sig[0]->SetState(ss.servoOn ? SignalCardView::State::On : SignalCardView::State::Off);
        m_vC1Sig[0]->SetValueText(ss.servoOn ? Txt(TextKey::TXT_SERVO_VAL_ON) : Txt(TextKey::TXT_SERVO_VAL_OFF));
    }
    if (m_vC1Sig[1])
    {
        m_vC1Sig[1]->SetState(ss.hasAlarm ? SignalCardView::State::Alarm : SignalCardView::State::Off);
        m_vC1Sig[1]->SetValueText(ss.hasAlarm ? Txt(TextKey::TXT_SERVO_VAL_ALARM) : Txt(TextKey::TXT_SERVO_VAL_OFF));
    }
    if (m_vC1Sig[2])
    {
        m_vC1Sig[2]->SetState(ss.servoReady ? SignalCardView::State::On : SignalCardView::State::Off);
        m_vC1Sig[2]->SetValueText(ss.servoReady ? Txt(TextKey::TXT_SERVO_VAL_ON) : Txt(TextKey::TXT_SERVO_VAL_OFF));
    }
    // INPOS 필드는 현재 StateSnapshot에 없으므로 기본 OFF로 유지

    // C2 신호(2x2): HOME / EMG / INTERLOCK / LIMIT
    if (m_vC2Sig[2])
    {
        const bool ok = ss.interlockOk;
        m_vC2Sig[2]->SetState(ok ? SignalCardView::State::On : SignalCardView::State::Alarm);
        m_vC2Sig[2]->SetValueText(ok ? Txt(TextKey::TXT_SERVO_VAL_OK) : Txt(TextKey::TXT_SERVO_VAL_NG));
    }

    Invalidate(FALSE);
}

BOOL CServoScreen::Create(CWnd* pParent)
{
    // 과거 호출 호환용(표준 생성 경로로 위임)
    return CreateScreen(pParent);
}

void CServoScreen::CreateViews_Once()
{
    if (m_inited) return;

    // LEFT(3:2:4:1) - View 조합만 사용(신규 Draw 금지)
    {
        // 1) TEXT / IMAGE(빈 영역)
        m_vText = AddView<CardView>(m_views, this, &m_theme);
        m_vText->SetTitle(Txt(TextKey::TXT_SERVO_MSG_TITLE));

        m_vImage = AddView<CardView>(m_views, this, &m_theme);
        m_vImage->SetTitle(L""); // 빈 영역(나중에 교체)

        // 2) MODULE 1~5 + <, >
        {
            const int ids[5] = { VID_MODULE_1, VID_MODULE_2, VID_MODULE_3, VID_MODULE_4, VID_MODULE_5 };
            for (int i = 0; i < 5; ++i)
            {
                // 포맷/치환은 Shell 단일 책임. Screen에서는 키를 고정으로 사용한다.
                static const TextKey kModuleKeys[5] =
                {
                    TextKey::TXT_SERVO_MODULE_1,
                    TextKey::TXT_SERVO_MODULE_2,
                    TextKey::TXT_SERVO_MODULE_3,
                    TextKey::TXT_SERVO_MODULE_4,
                    TextKey::TXT_SERVO_MODULE_5,
                };
                m_vModuleBtn[i] = AddView<ButtonView>(m_views, this, &m_theme, ids[i], Txt(kModuleKeys[i]));
            }
            m_vPrev = AddView<ButtonView>(m_views, this, &m_theme, VID_MODULE_PREV, Txt(TextKey::TXT_SERVO_NAV_PREV));
            m_vNext = AddView<ButtonView>(m_views, this, &m_theme, VID_MODULE_NEXT, Txt(TextKey::TXT_SERVO_NAV_NEXT));
        }
        // 3) AXIS LIST
        m_vAxisList = AddView<ListView>(m_views, this, &m_theme);
        {
            std::vector<ListView::Column> cols;
            cols.push_back({ Txt(TextKey::TXT_SERVO_COL_NO),    150, DT_CENTER });
            cols.push_back({ Txt(TextKey::TXT_SERVO_COL_NAME),  140, DT_LEFT });
            cols.push_back({ Txt(TextKey::TXT_SERVO_COL_SERVO), 80,  DT_CENTER });
            cols.push_back({ Txt(TextKey::TXT_SERVO_COL_ALARM), 80,  DT_CENTER });

            m_vAxisList->SetColumns(cols);
        }
        // 4) LOAD / SAVE
        m_vLoad = AddView<ButtonView>(m_views, this, &m_theme, VID_LOAD, Txt(TextKey::TXT_SERVO_BTN_LOAD));
        m_vSave = AddView<ButtonView>(m_views, this, &m_theme, VID_SAVE, Txt(TextKey::TXT_SERVO_BTN_SAVE));
    }
    // ---------------------------------------------------------
    // CENTER(1:1:1:1)
    // C1, C2: IO Signal cards (2x2)
    // C3, C4: 2열 폼(값+단위 문자열)
    // ---------------------------------------------------------
    {
        // C1 signals (2x2)
        {
            const TextKey titleKeys[4] = { TextKey::TXT_SERVO_SIG_SERVO_ON, TextKey::TXT_SERVO_SIG_ALARM, TextKey::TXT_SERVO_SIG_READY, TextKey::TXT_SERVO_SIG_INPOS };

            for (int i = 0; i < 4; ++i)
            {
                m_vC1Sig[i] = AddView<SignalCardView>(m_views, this, &m_theme);
                m_vC1Sig[i]->SetTitle(Txt(titleKeys[i]));
                m_vC1Sig[i]->SetState(SignalCardView::State::Off);   // 초기값(실시간 값은 나중에 Update에서 주입)
                m_vC1Sig[i]->SetValueText(Txt(TextKey::TXT_SERVO_VAL_OFF));
            }
        }

        // C2 signals (2x2)
        {
            const TextKey titleKeys[4] = { TextKey::TXT_SERVO_SIG_HOME, TextKey::TXT_SERVO_SIG_EMG, TextKey::TXT_SERVO_SIG_INTERLOCK, TextKey::TXT_SERVO_SIG_LIMIT };

            for (int i = 0; i < 4; ++i)
            {
                m_vC2Sig[i] = AddView<SignalCardView>(m_views, this, &m_theme);
                m_vC2Sig[i]->SetTitle(Txt(titleKeys[i]));
                m_vC2Sig[i]->SetState(SignalCardView::State::Off);
                m_vC2Sig[i]->SetValueText(Txt(TextKey::TXT_SERVO_VAL_OFF));
            }
        }

        // C3 form (표시/설정 값은 일단 기본 문자열로 자리만)
        m_vC3Form = AddView<Form2ColView>(m_views, this, &m_theme);
        m_vC3Form->SetRows({
            { Txt(TextKey::TXT_SERVO_F_POS),    Txt(TextKey::TXT_SERVO_VAL_0_000_MM) },
            { Txt(TextKey::TXT_SERVO_F_VEL),    Txt(TextKey::TXT_SERVO_VAL_0_0_MMS) },
            { Txt(TextKey::TXT_SERVO_F_TORQUE), Txt(TextKey::TXT_SERVO_VAL_0_0_PCT) },
            { Txt(TextKey::TXT_SERVO_F_LOAD),   Txt(TextKey::TXT_SERVO_VAL_0_0_PCT) },
            });

        // C4 form (추가 표시 항목)
        m_vC4Form = AddView<Form2ColView>(m_views, this, &m_theme);
        m_vC4Form->SetRows({
            { Txt(TextKey::TXT_SERVO_F_CMD_POS), Txt(TextKey::TXT_SERVO_VAL_0_000_MM) },
            { Txt(TextKey::TXT_SERVO_F_CMD_VEL), Txt(TextKey::TXT_SERVO_VAL_0_0_MMS) },
            { Txt(TextKey::TXT_SERVO_F_ERROR),   Txt(TextKey::TXT_SERVO_VAL_0_000_MM) },
            { Txt(TextKey::TXT_SERVO_F_STATUS),  Txt(TextKey::TXT_SERVO_VAL_NA) },
            });
    }

    // ---------------------------------------------------------
    // RIGHT(3:3:4) - 제어 영역(표시/입력만)
    // - 실제 제어 로직은 Host(Shell/AppController)에서 ViewEvent를 받아 처리한다.
    // ---------------------------------------------------------
    {
        // R1: Servo control buttons
        m_vServoOn = AddView<ButtonView>(m_views, this, &m_theme, VID_SERVO_ON, Txt(TextKey::TXT_SERVO_BTN_SERVO_ON));
        m_vServoOff = AddView<ButtonView>(m_views, this, &m_theme, VID_SERVO_OFF, Txt(TextKey::TXT_SERVO_BTN_SERVO_OFF));
        m_vStop = AddView<ButtonView>(m_views, this, &m_theme, VID_SERVO_STOP, Txt(TextKey::TXT_SERVO_BTN_STOP));
        m_vEmgStop = AddView<ButtonView>(m_views, this, &m_theme, VID_SERVO_EMG, Txt(TextKey::TXT_SERVO_BTN_EMG_STOP));
        m_vHome = AddView<ButtonView>(m_views, this, &m_theme, VID_SERVO_HOME, Txt(TextKey::TXT_SERVO_BTN_HOME));

        // R2: Jog
        m_vJogSpeedLabel = AddView<LabelView>(m_views, this, &m_theme, Txt(TextKey::TXT_SERVO_LBL_JOG_SPEED));
        m_vJogSpeedLabel->SetAlign(DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        m_vJogSpeedEdit = AddView<EditView>(m_views, this, &m_theme, VID_JOG_SPEED);
        m_vJogSpeedEdit->SetAllowFloat(true);
        m_vJogSpeedEdit->SetRange(0.0, 10000.0); // 현장 튜닝 범위(기본)
        m_vJogSpeedEdit->SetUnit(L"");

        m_vJogPlus = AddView<ButtonView>(m_views, this, &m_theme, VID_JOG_PLUS, Txt(TextKey::TXT_SERVO_BTN_JOG_PLUS));
        m_vJogMinus = AddView<ButtonView>(m_views, this, &m_theme, VID_JOG_MINUS, Txt(TextKey::TXT_SERVO_BTN_JOG_MINUS));

        // R3: Position move
        m_vAxisPosText = AddView<LabelView>(m_views, this, &m_theme, Txt(TextKey::TXT_SERVO_LBL_AXIS_POS));
        m_vAxisPosText->SetAlign(DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        m_vAPosLabel = AddView<LabelView>(m_views, this, &m_theme, Txt(TextKey::TXT_SERVO_LBL_A_POS));
        m_vAPosLabel->SetAlign(DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        m_vAPosEdit = AddView<EditView>(m_views, this, &m_theme, VID_POS_A);
        m_vAPosEdit->SetAllowFloat(true);
        m_vAPosEdit->SetRange(-1.0e9, 1.0e9);
        m_vAPosEdit->SetUnit(L"");

        m_vBPosLabel = AddView<LabelView>(m_views, this, &m_theme, Txt(TextKey::TXT_SERVO_LBL_B_POS));
        m_vBPosLabel->SetAlign(DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        m_vBPosEdit = AddView<EditView>(m_views, this, &m_theme, VID_POS_B);
        m_vBPosEdit->SetAllowFloat(true);
        m_vBPosEdit->SetRange(-1.0e9, 1.0e9);
        m_vBPosEdit->SetUnit(L"");

        m_vMoveStart = AddView<ButtonView>(m_views, this, &m_theme, VID_MOVE_START, Txt(TextKey::TXT_SERVO_BTN_MOVE_START));
        m_vMoveStop = AddView<ButtonView>(m_views, this, &m_theme, VID_MOVE_STOP, Txt(TextKey::TXT_SERVO_BTN_MOVE_STOP));
    }


    m_inited = true;
}

void CServoScreen::LayoutViews()
{
    CRect rc;
    GetClientRect(&rc);

    const int pad = m_theme.servoPad;
    const int gap = m_theme.servoGap;
    const int centerCardGap = m_theme.servoCenterCardGap;
    const int textRowH = m_theme.servoTextRowH;
    const int moduleBtnH = m_theme.servoModuleBtnH;
    const int navBtnH = m_theme.servoNavBtnH;
    const int navBtnW = m_theme.servoNavBtnW;
    const int loadSaveBtnW = m_theme.servoLoadSaveBtnW;

    // 비율 레이아웃 계산(신규 설계 고정)
    ServoLayoutCalc::Compute(rc, m_layout, ServoLayoutCalc::Params(m_theme.servoOuterMargin, m_theme.servoColGap, m_theme.servoRowGap));

    // LEFT 1번(3): TEXT + IMAGE(빈 영역)
    {
        // rcEft를 "TEXT 1줄 + gap + IMAGE"로 분할
        CRect rcTop = m_layout.rcEft;
        rcTop.DeflateRect(pad, pad);

        CRect rcText = rcTop;
        rcText.bottom = min(rcText.top + textRowH, rcTop.bottom);

        CRect rcImage = rcTop;
        rcImage.top = min(rcText.bottom + gap, rcTop.bottom);

        if (m_vText)  m_vText->SetRect(rcText);
        if (m_vImage) m_vImage->SetRect(rcImage);
    }

    // LEFT 2번(2): MODULE 1~5(상단) / <, >(하단)
    {
        CRect rcMod = m_layout.rcModule;
        rcMod.DeflateRect(pad, pad);

        // 유지보수 포인트:
        // - <, > 네비게이션 줄은 rcModule "바닥"에 고정한다.
        // - MODULE 1~5 버튼 줄은 rcModule "천장"에 고정한다.
        // 이렇게 하면 rcModule 높이가 커져도(해상도/창 크기 변화) 중간 빈 공간이 생기지 않는다.

        // (1) Nav row: bottom-anchored
        CRect rcNavRow = rcMod;
        rcNavRow.top = max(rcNavRow.bottom - navBtnH, rcMod.top);

        // (2) Module button row: bottom-anchored (네비게이션 줄 바로 위로 붙임)
        //     - rcModule 높이가 커져도 버튼이 위에 떠 있지 않고 아래로 내려온다.
        //     - navRow.top - gap 을 기준으로 module row의 bottom을 고정한다.
        CRect rcBtnRow = rcMod;
        const int maxBtnBottom = max(rcMod.top, rcNavRow.top - gap);
        rcBtnRow.bottom = maxBtnBottom;
        rcBtnRow.top = rcBtnRow.bottom - moduleBtnH;

        // 높이가 부족하면(작은 창) top을 클램프하고, bottom도 다시 보정한다.
        if (rcBtnRow.top < rcMod.top)
        {
            rcBtnRow.top = rcMod.top;
            rcBtnRow.bottom = min(rcBtnRow.top + moduleBtnH, maxBtnBottom);
        }

        // Module buttons(5개) 가로 균등
        const int gapH = gap;
        const int totalGap = gapH * 4;
        const int usableW = max(0, rcBtnRow.Width() - totalGap);
        const int wEach = (usableW / 5);
        int x = rcBtnRow.left;
        int used = 0;
        for (int i = 0; i < 5; ++i)
        {
            int w = (i == 4) ? (usableW - used) : wEach;
            used += (i == 4) ? 0 : w;
            CRect r(x, rcBtnRow.top, x + w, rcBtnRow.bottom);
            if (m_vModuleBtn[i]) m_vModuleBtn[i]->SetRect(r);
            x += w;
            if (i != 4) x += gapH;
        }

        // <, > 는 아래 줄 좌/우 끝
        CRect rcPrev = rcNavRow;
        rcPrev.right = min(rcPrev.left + navBtnW, rcNavRow.right);
        CRect rcNext = rcNavRow;
        rcNext.left = max(rcNext.right - navBtnW, rcNavRow.left);

        if (m_vPrev) m_vPrev->SetRect(rcPrev);
        if (m_vNext) m_vNext->SetRect(rcNext);
    }

    // LEFT 3번(4): 축 리스트
    if (m_vAxisList)
    {
        CRect rcAxis = m_layout.rcAxis;
        rcAxis.DeflateRect(pad, pad);
        m_vAxisList->SetRect(rcAxis);
    }

    // LEFT 4번(1): LOAD(좌) / SAVE(우)
    {
        CRect rcLS = m_layout.rcLoadSave;
        rcLS.DeflateRect(pad, pad);

        CRect rcLoad = rcLS;
        rcLoad.right = min(rcLoad.left + loadSaveBtnW, rcLS.right);
        CRect rcSave = rcLS;
        rcSave.left = max(rcSave.right - loadSaveBtnW, rcLS.left);

        if (m_vLoad) m_vLoad->SetRect(rcLoad);
        if (m_vSave) m_vSave->SetRect(rcSave);
    }
    // ---------------------------------------------------------
    // CENTER(1:1:1:1) 배치 (ServoLayout 고정 비율 사용)
    // ---------------------------------------------------------
    {
        const int pad = m_theme.servoPad;
        const int gap = m_theme.servoGap;
        const int centerCardGap = m_theme.servoCenterCardGap;
        const int textRowH = m_theme.servoTextRowH;
        const int moduleBtnH = m_theme.servoModuleBtnH;
        const int navBtnH = m_theme.servoNavBtnH;
        const int navBtnW = m_theme.servoNavBtnW;
        const int loadSaveBtnW = m_theme.servoLoadSaveBtnW;

        CRect rcC1 = m_layout.rcCenterSlots[0];
        CRect rcC2 = m_layout.rcCenterSlots[1];
        CRect rcC3 = m_layout.rcCenterSlots[2];
        CRect rcC4 = m_layout.rcCenterSlots[3];

        // C1/C2 cards: 2x2
        auto layout2x2 = [&](SignalCardView* v[4], const CRect& rcArea)
        {
            CRect rc = rcArea;
            rc.DeflateRect(pad, pad);

            int gap = centerCardGap;
            int w = rc.Width();
            int h = rc.Height();

            int cellW = (w - gap) / 2;
            int cellH = (h - gap) / 2;

            CRect r0(rc.left, rc.top, rc.left + cellW, rc.top + cellH);
            CRect r1(r0); r1.OffsetRect(cellW + gap, 0);
            CRect r2(r0); r2.OffsetRect(0, cellH + gap);
            CRect r3(r2); r3.OffsetRect(cellW + gap, 0);

            if (v[0]) v[0]->SetRect(r0);
            if (v[1]) v[1]->SetRect(r1);
            if (v[2]) v[2]->SetRect(r2);
            if (v[3]) v[3]->SetRect(r3);
        };

        layout2x2(m_vC1Sig, rcC1);
        layout2x2(m_vC2Sig, rcC2);

        // C3/C4 forms
        if (m_vC3Form) { CRect r = rcC3; r.DeflateRect(pad, pad); m_vC3Form->SetRect(r); }
        if (m_vC4Form) { CRect r = rcC4; r.DeflateRect(pad, pad); m_vC4Form->SetRect(r); }
    }

    // ---------------------------------------------------------
    // RIGHT(3:3:4) 배치
    // - 버튼은 셀 기준 80% 크기로 배치(과도한 꽉참 방지)
    // ---------------------------------------------------------
    {
        const int pad = m_theme.servoPad;
        const int gap = m_theme.servoGap;
        const int centerCardGap = m_theme.servoCenterCardGap;
        const int textRowH = m_theme.servoTextRowH;
        const int moduleBtnH = m_theme.servoModuleBtnH;
        const int navBtnH = m_theme.servoNavBtnH;
        const int navBtnW = m_theme.servoNavBtnW;
        const int loadSaveBtnW = m_theme.servoLoadSaveBtnW;

        const int insetPct = m_theme.servoCellInsetPct;
        auto Rect80 = [insetPct](const CRect& rc) -> CRect
        {
            return ServoLayoutCalc::InsetRectByPct(rc, insetPct);
        };

        // -----------------------
        // R1: Servo buttons
        // 2x2 + HOME(하단 1개)
        // -----------------------
        CRect rcR1 = m_layout.rcRightSlots[0];
        rcR1.DeflateRect(pad, pad);


        // 3 rows: top, mid, bottom(home)
        int rowH = (rcR1.Height() - gap * 2) / 3;
        CRect r1Top(rcR1.left, rcR1.top, rcR1.right, rcR1.top + rowH);
        CRect r1Mid(rcR1.left, r1Top.bottom + gap, rcR1.right, r1Top.bottom + gap + rowH);
        CRect r1Bot(rcR1.left, r1Mid.bottom + gap, rcR1.right, rcR1.bottom);

        // top row: Servo ON / Servo OFF
        int cellW = (r1Top.Width() - gap) / 2;
        CRect rOn(r1Top.left, r1Top.top, r1Top.left + cellW, r1Top.bottom);
        CRect rOff(rOn); rOff.OffsetRect(cellW + gap, 0);

        if (m_vServoOn)  m_vServoOn->SetRect(Rect80(rOn));
        if (m_vServoOff) m_vServoOff->SetRect(Rect80(rOff));

        // mid row: Stop / EMG Stop
        CRect rStop(r1Mid.left, r1Mid.top, r1Mid.left + cellW, r1Mid.bottom);
        CRect rEmg(rStop); rEmg.OffsetRect(cellW + gap, 0);

        if (m_vStop)    m_vStop->SetRect(Rect80(rStop));
        if (m_vEmgStop) m_vEmgStop->SetRect(Rect80(rEmg));

        // bottom row: HOME centered
        if (m_vHome) m_vHome->SetRect(Rect80(r1Bot));

        // -----------------------
        // R2: Jog
        // label + edit + (jog+ / jog-)
        // -----------------------
        CRect rcR2 = m_layout.rcRightSlots[1];
        rcR2.DeflateRect(pad, pad);

        CRect rLabel = rcR2;
        rLabel.bottom = min(rLabel.top + textRowH, rcR2.bottom);

        CRect rEdit = rcR2;
        rEdit.top = min(rLabel.bottom + gap, rcR2.bottom);
        rEdit.bottom = min(rEdit.top + moduleBtnH, rcR2.bottom);

        CRect rBtnRow = rcR2;
        rBtnRow.top = min(rEdit.bottom + gap, rcR2.bottom);

        // buttons split 2
        int bw = (rBtnRow.Width() - gap) / 2;
        CRect rPlus(rBtnRow.left, rBtnRow.top, rBtnRow.left + bw, rBtnRow.bottom);
        CRect rMinus(rPlus); rMinus.OffsetRect(bw + gap, 0);

        if (m_vJogSpeedLabel) m_vJogSpeedLabel->SetRect(rLabel);
        if (m_vJogSpeedEdit)  m_vJogSpeedEdit->SetRect(Rect80(rEdit));
        if (m_vJogPlus)       m_vJogPlus->SetRect(Rect80(rPlus));
        if (m_vJogMinus)      m_vJogMinus->SetRect(Rect80(rMinus));

        // -----------------------
        // R3: Position move
        // axis text + A/B edit + start/stop
        // -----------------------
        CRect rcR3 = m_layout.rcRightSlots[2];
        rcR3.DeflateRect(pad, pad);

        CRect rAxisText = rcR3;
        rAxisText.bottom = min(rAxisText.top + textRowH, rcR3.bottom);

        // remaining area
        CRect rRemain = rcR3;
        rRemain.top = min(rAxisText.bottom + gap, rcR3.bottom);

        // split: A row, B row, button row
        int remH = rRemain.Height();
        int rowH2 = (remH - gap * 2) / 3;

        CRect rA(rRemain.left, rRemain.top, rRemain.right, rRemain.top + rowH2);
        CRect rB(rRemain.left, rA.bottom + gap, rRemain.right, rA.bottom + gap + rowH2);
        CRect rBtns(rRemain.left, rB.bottom + gap, rRemain.right, rRemain.bottom);

        auto layoutLabelEdit = [&](LabelView* lbl, EditView* edt, const CRect& rcRow)
        {
            const int labelW = m_theme.servoRightLabelW;
            CRect rL = rcRow;
            rL.right = min(rL.left + labelW, rcRow.right);

            CRect rE = rcRow;
            rE.left = min(rL.right + gap, rcRow.right);

            if (lbl) lbl->SetRect(rL);
            if (edt) edt->SetRect(Rect80(rE));
        };

        if (m_vAxisPosText) m_vAxisPosText->SetRect(rAxisText);
        layoutLabelEdit(m_vAPosLabel, m_vAPosEdit, rA);
        layoutLabelEdit(m_vBPosLabel, m_vBPosEdit, rB);

        // start/stop buttons
        int bw2 = (rBtns.Width() - gap) / 2;
        CRect rStart(rBtns.left, rBtns.top, rBtns.left + bw2, rBtns.bottom);
        CRect rStop2(rStart); rStop2.OffsetRect(bw2 + gap, 0);

        if (m_vMoveStart) m_vMoveStart->SetRect(Rect80(rStart));
        if (m_vMoveStop)  m_vMoveStop->SetRect(Rect80(rStop2));
    }


}

void CServoScreen::OnSize(UINT nType, int cx, int cy)
{
    CBaseScreenWnd::OnSize(nType, cx, cy);

    // 산업 UI 기준: Size 변화 시 View 생성/배치를 동기화한다.
    // - CreateViews_Once는 1회만 수행(가드)
    // - LayoutViews는 창 크기 변경마다 재계산
    CreateViews_Once();
    LayoutViews();

    Invalidate(FALSE);
}

BOOL CServoScreen::OnEraseBkgnd(CDC* /*pDC*/)
{
    // 더블버퍼 기반 OnPaint에서 일괄 처리(깜빡임 방지)
    return TRUE;
}

void CServoScreen::OnPaint()
{
    CPaintDC dc(this);

    // Paint 진입 시점에도 생성/배치를 보강한다.
    // (화면 전환/초기 1회 Paint에서 OnSize가 먼저 오지 않는 경우 대비)
    CreateViews_Once();
    LayoutViews();

    CRect rc;
    GetClientRect(&rc);

    // 더블버퍼(산업 UI 기본)
    CDC memDC;
    memDC.CreateCompatibleDC(&dc);

    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());

    CBitmap* oldBmp = memDC.SelectObject(&bmp);

    // 배경은 ViewTheme 기준(화면 톤 일관성)
    memDC.FillSolidRect(&rc, m_theme.screenBg);

    // View Draw
    DrawViews(&memDC);

    // 레이아웃 경계선은 View 위에 그린다.
    // - 창이 작아지면 View가 경계선을 덮을 수 있으므로 Top 레이어에서 고정 표시.
    DrawLayoutFrames(&memDC);

    // Blit
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);

    memDC.SelectObject(oldBmp);
}

void CServoScreen::DrawViews(CDC* dc)
{
    if (!dc) return;

    // View는 뒤에서 앞으로 그리는 대신,
    // 지금은 단순하게 등록 순서대로 그린다.
    // (겹침이 생기면 "뒤→앞" 정책으로 바꾸면 된다)
    for (auto& v : m_views)
    {
        if (v && v->IsVisible())
            v->Draw(dc);
    }
}

void CServoScreen::DrawLayoutFrames(CDC* dc)
{
    if (!dc) return;

    // 경계선 표시 정책:
    // - 레이아웃 경계선은 Screen이 책임진다. (View 구성 변경/추가와 무관하게 항상 표시)
    // - 작은 창에서도 "사라지지" 않도록 마지막에(Top) 그린다.
    // - 기존 테마의 border 색상 사용(화면 톤 통일)

    CPen pen(PS_SOLID, 2, m_theme.border);
    CPen* oldPen = dc->SelectObject(&pen);
    HGDIOBJ oldBrush = dc->SelectObject(GetStockObject(NULL_BRUSH));

    auto drawFrame = [&](CRect r)
    {
        if (r.Width() <= 0 || r.Height() <= 0) return;
        // 픽셀 스냅(가장자리 1px 안쪽)
        r.DeflateRect(m_theme.borderWThin, m_theme.borderWThin);
        if (r.Width() <= 0 || r.Height() <= 0) return;
        dc->Rectangle(&r);
    };

    // 3컬럼(LEFT/CENTER/RIGHT) 경계
    drawFrame(m_layout.rcLeft);
    drawFrame(m_layout.rcCenter);
    drawFrame(m_layout.rcRight);

    // LEFT 내부 슬롯
    drawFrame(m_layout.rcEft);
    drawFrame(m_layout.rcModule);
    drawFrame(m_layout.rcAxis);
    drawFrame(m_layout.rcLoadSave);

    // CENTER 슬롯(1:1:1:1)
    for (int i = 0; i < 4; ++i)
        drawFrame(m_layout.rcCenterSlots[i]);

    // RIGHT 슬롯(3:3:4)
    for (int i = 0; i < 3; ++i)
        drawFrame(m_layout.rcRightSlots[i]);

    dc->SelectObject(oldBrush);
    dc->SelectObject(oldPen);
}

BaseView* CServoScreen::HitTestTop(CPoint pt)
{
    // top-most 우선: 뒤에서 앞으로 검사(등록 순서가 Z-order이면)
    for (int i = (int)m_views.size() - 1; i >= 0; --i)
    {
        BaseView* v = m_views[i].get();
        if (v && v->IsVisible() && v->HitTest(pt))
            return v;
    }
    return nullptr;
}

void CServoScreen::OnMouseMove(UINT /*nFlags*/, CPoint point)
{
    // 캡처 중이면 캡처 대상에만 전달
    if (m_captureView)
    {
        m_captureView->OnMouseMove(point);
        return;
    }

    // Hover 대상 추적:
    // - hit된 View에만 전달하면, 빈 공간/다른 View로 이동 시 이전 Hover가 해제되지 않는다.
    // - 이전 Hover에도 동일 point를 전달해 HitTest(false) 경로로 Normal 복귀를 유도한다.
    BaseView* hit = HitTestTop(point);

    if (m_hoverView && m_hoverView != hit)
        m_hoverView->OnMouseMove(point);

    if (hit)
        hit->OnMouseMove(point);

    m_hoverView = hit;
}

void CServoScreen::OnLButtonDown(UINT /*nFlags*/, CPoint point)
{
    BaseView* v = HitTestTop(point);
    if (!v) return;

    // 클릭이 들어오면 focus 후보가 될 수 있다(EditView 등)
    SetFocusView(v);

    if (v->OnLButtonDown(point))
    {
        m_captureView = v;   // 필요 시 캡처(버튼/드래그 공통)
        SetCapture();
    }
}

void CServoScreen::OnLButtonUp(UINT /*nFlags*/, CPoint point)
{
    if (!m_captureView)
        return;

    m_captureView->OnLButtonUp(point);
    m_captureView = nullptr;

    if (GetCapture() == this)
        ReleaseCapture();
}

void CServoScreen::OnChar(UINT nChar, UINT /*nRepCnt*/, UINT /*nFlags*/)
{
    if (m_focusView)
        m_focusView->OnChar((UINT)nChar);
}

void CServoScreen::OnKeyDown(UINT nChar, UINT /*nRepCnt*/, UINT /*nFlags*/)
{
    if (m_focusView)
        m_focusView->OnKeyDown((UINT)nChar);
}

void CServoScreen::SetFocusView(BaseView* v)
{
    // 유지보수 포인트:
    // - EditView만 포커스 개념을 사용한다.
    // - Screen은 포커스 상태만 동기화하고, 실제 값/제어 로직은 Host에서 처리한다.

    if (m_focusView == v)
        return;

    if (auto* oldEdit = dynamic_cast<EditView*>(m_focusView))
        oldEdit->SetFocus(false);

    m_focusView = v;

    if (auto* newEdit = dynamic_cast<EditView*>(m_focusView))
        newEdit->SetFocus(true);
}


void CServoScreen::InvalidateViewRect(const CRect& rc)
{
    // View가 자기 영역만 갱신 요청
    InvalidateRect(&rc, FALSE);
}

void CServoScreen::OnViewEvent(const ViewEvent& ev)
{
    // Screen 책임:
    // - ViewId/ViewEvent -> AppCommand 변환만 수행
    // - 정책/상태전이/중복방지/인터락 판단은 AppController에서 강제
    if (!m_services) return;

    auto SendServoCmd = [&](ServoCmd sc, std::int32_t a0 = 0, std::int32_t a1 = 0)
    {
        AppCommand cmd{};
        cmd.category = CommandCategory::Servo;
        cmd.cmd = (std::uint16_t)sc;
        cmd.arg0 = a0;
        cmd.arg1 = a1;
        m_services->Request(cmd);
    };

    if (ev.type == ViewEventType::Click)
    {
        switch (ev.viewId)
        {
        case VID_SERVO_ON:   SendServoCmd(ServoCmd::On);   return;
        case VID_SERVO_OFF:  SendServoCmd(ServoCmd::Off);  return;
        case VID_SERVO_STOP: SendServoCmd(ServoCmd::Stop); return;
        case VID_SERVO_EMG:  SendServoCmd(ServoCmd::Emg);  return;
        case VID_SERVO_HOME: SendServoCmd(ServoCmd::Home); return;

        case VID_JOG_PLUS:
        {
            const double spd = (m_vJogSpeedEdit ? m_vJogSpeedEdit->GetValue() : 0.0);
            SendServoCmd(ServoCmd::JogPlus, ToMilli(spd));
            return;
        }
        case VID_JOG_MINUS:
        {
            const double spd = (m_vJogSpeedEdit ? m_vJogSpeedEdit->GetValue() : 0.0);
            SendServoCmd(ServoCmd::JogMinus, ToMilli(spd));
            return;
        }

        case VID_MOVE_START:
        {
            const double a = (m_vAPosEdit ? m_vAPosEdit->GetValue() : 0.0);
            const double b = (m_vBPosEdit ? m_vBPosEdit->GetValue() : 0.0);
            SendServoCmd(ServoCmd::MoveStart, ToMilli(a), ToMilli(b));
            return;
        }
        case VID_MOVE_STOP:  SendServoCmd(ServoCmd::MoveStop); return;
        default:
            return;
        }
    }

    if (ev.type == ViewEventType::ValueCommitted)
    {
        if (ev.viewId == VID_JOG_SPEED)
        {
            SendServoCmd(ServoCmd::SetJogSpeed, ToMilli(ev.value));
            return;
        }
        return;
    }
}