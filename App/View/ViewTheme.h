#pragma once
/*
    ViewTheme.h

    [목적]
    - 색/폰트/간격 등 UI 스타일을 한 곳에 모아서 일관성을 보장한다.
    - View/Screen은 Theme를 "참조만" 한다. (생성/파괴 및 소유는 상위에서)

    [강제 규약]
    - UI 코드에서 RGB/폰트 스펙/간격 상수 직접 작성 금지. 반드시 Theme 항목만 사용한다.
    - 폰트는 Role 기반으로 고정하고, Theme에 "스펙"을 정의한다.
    - GDI 객체(CFont/CPen/CBrush)의 생성/캐시는 Theme 소유자가 책임지고,
      ViewTheme에는 스펙(정의)과 참조 포인터만 둔다.

    [주의]
    - 기존 View 코드 호환을 위해 기존 멤버명(textNormal, btnBgNormal, editBg 등)은 유지한다.
*/

#include <afxwin.h> // COLORREF, CFont

struct ViewTheme
{
    // ============================================================
    // 1) Font Spec (이 파일이 전역 기준)
    // ============================================================
    struct FontSpec
    {
        LPCWSTR name = L"Segoe UI";
        int pt = 12;          // 포인트 크기
        int weight = FW_NORMAL;
        bool italic = false;
        bool underline = false;
    };

    // Role 기반 폰트 스펙(전역 기준)
    FontSpec specTitle{ L"Segoe UI", 14, FW_BOLD,   false, false };
    FontSpec specBody{ L"Segoe UI", 12, FW_NORMAL, false, false };
    FontSpec specSmall{ L"Segoe UI", 10, FW_NORMAL, false, false };
    FontSpec specEmph{ L"Segoe UI", 16, FW_BOLD,   false, false };
    FontSpec specStatus{ L"Segoe UI", 12, FW_NORMAL, false, false };

    // 실제 폰트 객체(소유는 상위에서, Theme는 참조만)
    CFont* fontTitle = nullptr;     // specTitle
    CFont* fontBody = nullptr;      // specBody
    CFont* fontSmall = nullptr;     // specSmall
    CFont* fontEmphasis = nullptr;  // specEmph
    CFont* fontStatus = nullptr;    // specStatus

    // 호환용(기존 코드가 fontNormal을 쓰는 경우 유지)
    // 의미상 Body를 가리키는 것으로 사용 권장.
    CFont* fontNormal = nullptr;

    // ============================================================
    // 1-1) GDI Cache (Brush/Pen)
    // - 생성/파괴 및 수명 관리는 UiContext(Shell) 단일 소유자가 담당한다.
    // - View/Screen/Popup은 여기 포인터를 "참조만" 한다.
    // ============================================================
    CBrush* brAppBg = nullptr;
    CBrush* brPanelBg = nullptr;
    CBrush* brPanelBg2 = nullptr;

    CPen* penBorderThin = nullptr;

    // ============================================================
    // 2) Layout Metrics (간격/높이/두께 전역 기준)
    // ============================================================
    // 패딩/간격
    int padX = 12;
    int padY = 10;
    int gapX = 10;
    int gapY = 8;

    // 행/컨트롤 높이(설정 팝업/폼 계열 기준)
    int rowH = 28;
    int editH = 24;
    int comboH = 24;
    int btnH = 28;

    // 영역 높이
    int topBarH = 100;
    int statusBarH = 36;
    int titleBarH = 34; // 팝업 타이틀 바 높이

    // ============================================================
    // 2-0) TopBar Layout Metrics (TopBarWnd 전용)
    // ============================================================
    // TopBar 버튼 박스(정사각)
    int topBarBtnBox = 72;
    // 로고 높이(TopBar 높이 대비 %)
    int topBarLogoHPercent = 68;
    // 로고 가로/세로 비율(정수)
    int topBarLogoAspect = 3;
    // TopBar 좌/우 패딩(로고/우측 버튼 시작점)
    int topBarSidePad = 12;
    // 로고 Y 위치 계산 분모( (h - logoH) / div )
    int topBarLogoYDiv = 10;
    // 그룹 간 간격
    int topBarGroupGap = 108;      // padX(12) * 9
    // 로고 오른쪽 이후 첫 버튼까지 간격
    int topBarAfterLogoGap = 24;   // padX(12) * 2
    // 버튼 라벨 영역 높이(하단)
    int topBarLabelH = 26;
    // 아이콘 영역 내부 패딩
    int topBarIconPad = 6;

    // 테두리/프레임 두께
    int borderWThin = 1;
    int borderW = 2;
    int frameW = 5;

    // 라운드/아이콘
    int cornerR = 8;
    int iconSize = 20;

    // ============================================================
    // 2-1) Servo Screen Layout Metrics (Servo 화면 전용)
    // ============================================================
    // Servo 레이아웃은 Screen 코드에서 상수를 쓰지 않고 Theme 값만 사용한다.
    int servoOuterMargin = 10;      // 화면 외곽 여백
    int servoColGap = 10;           // 컬럼 간격
    int servoRowGap = 10;           // 블록 간격

    int servoPad = 6;               // 카드/컨트롤 내부 패딩
    int servoGap = 6;               // 컨트롤 간 기본 간격
    int servoCenterCardGap = 8;     // CENTER 카드 간격

    int servoTextRowH = 28;         // 텍스트 라인 높이
    int servoModuleBtnH = 32;       // 모듈 버튼 높이
    int servoNavBtnH = 24;          // 네비 버튼 높이
    int servoNavBtnW = 34;          // 네비 버튼 폭
    int servoLoadSaveBtnW = 90;     // LOAD/SAVE 버튼 폭

    int servoRightLabelW = 70;      // RIGHT 폼 라벨 폭
    int servoCellInsetPct = 10;     // 셀 내부 인셋(%) - 10이면 80% 크기로 중앙 배치

    // ============================================================
    // 3) Base Colors (토큰: 여기만 바꾸면 전체 톤이 같이 움직여야 한다)
    // ============================================================
    // 기본 텍스트
    COLORREF textNormal = RGB(230, 230, 230);
    COLORREF textDisabled = RGB(200, 200, 200);
    COLORREF textDim = RGB(180, 180, 180);
    COLORREF textEmphasis = RGB(255, 220, 120);

    // 기본 배경/패널
    COLORREF appBg = RGB(30, 30, 30);  // 전체 배경(화면 공통)
    COLORREF panelBg = RGB(45, 45, 45);  // 카드/패널 배경
    COLORREF panelBg2 = RGB(55, 55, 55);  // 한 단계 더 밝은 패널(팝업 우측 폼 등)

    // 기본 보더/구분선
    COLORREF border = RGB(70, 70, 70);
    COLORREF borderDim = RGB(60, 60, 60);
    COLORREF separator = RGB(80, 80, 80);

    // 포커스/강조(프로젝트 StatusBar 톤과 통일)
    COLORREF accent = RGB(180, 220, 255);
    COLORREF focusBorder = RGB(180, 220, 255);

    // 상태 색
    COLORREF okColor = RGB(0, 200, 0);
    COLORREF ngColor = RGB(200, 40, 40);
    COLORREF warnColor = RGB(255, 220, 120);
    COLORREF alarmColor = RGB(255, 80, 80);

    // ============================================================
    // 4) Shell Colors (TopBar/StatusBar 전역 기준)
    // ============================================================
    COLORREF topBarBg = RGB(24, 24, 24);
    COLORREF topBarBorder = RGB(60, 60, 60);
    COLORREF topBarText = RGB(230, 230, 230);
    COLORREF topBarTextDisabled = RGB(200, 200, 200);

    COLORREF statusBarBg = RGB(30, 30, 30);
    COLORREF statusBarText = RGB(180, 220, 255);
    COLORREF statusBarTextDim = RGB(140, 180, 220);

    // ============================================================
    // 5) Screen / Card (Home 등 화면 공통)
    // ============================================================
    // 기존 호환: screenBg는 appBg와 동일 의미로 유지
    COLORREF screenBg = RGB(30, 30, 30);

    COLORREF cardBg = RGB(45, 45, 45);
    COLORREF cardBorder = RGB(80, 80, 80);
    COLORREF framePen = RGB(60, 60, 60);

    // ============================================================
    // 6) Button (기존 멤버 유지 + 필요 항목 추가)
    // ============================================================
    COLORREF btnBgNormal = RGB(55, 55, 55);
    COLORREF btnBgHover = RGB(68, 68, 68);
    COLORREF btnBgPressed = RGB(38, 38, 38);
    COLORREF btnBgDisabled = RGB(30, 30, 30);

    COLORREF btnBorderNormal = RGB(85, 85, 85);
    COLORREF btnBorderHover = RGB(110, 110, 110);
    COLORREF btnBorderPressed = RGB(75, 75, 75);
    COLORREF btnBorderDisabled = RGB(180, 180, 180);

    COLORREF btnTextNormal = RGB(230, 230, 230);
    COLORREF btnTextDisabled = RGB(200, 200, 200);

    // 주요 액션 버튼(예: 적용/저장 등)
    COLORREF btnPrimaryBg = RGB(60, 80, 110);
    COLORREF btnPrimaryBorder = RGB(90, 120, 160);
    COLORREF btnPrimaryText = RGB(235, 235, 235);

    // ============================================================
    // 7) Edit / Combo (기존 멤버 유지 + 필요 항목 추가)
    // ============================================================
    COLORREF editBg = RGB(35, 35, 35);
    COLORREF editBorder = RGB(70, 70, 70);
    COLORREF editText = RGB(235, 235, 235);
    COLORREF editUnitText = RGB(180, 180, 180);

    COLORREF editBgDisabled = RGB(28, 28, 28);
    COLORREF editTextDisabled = RGB(190, 190, 190);
    COLORREF caretColor = RGB(235, 235, 235);
    COLORREF selectionBg = RGB(60, 90, 130);

    // ============================================================
    // 8) Popup / Dialog (설정/키패드/IO 모니터 등)
    // ============================================================
    COLORREF popupBg = RGB(45, 45, 45);
    COLORREF popupPanelBg = RGB(55, 55, 55);
    COLORREF popupBorder = RGB(255, 255, 255);
    COLORREF popupTitleBarBg = RGB(24, 24, 24);
    COLORREF popupTitleText = RGB(230, 230, 230);

    // ============================================================
    // 9) Misc (리스트/테이블/그리드 등 확장 대비)
    // ============================================================
    COLORREF gridHeaderBg = RGB(40, 40, 40);
    COLORREF gridRowBg1 = RGB(35, 35, 35);
    COLORREF gridRowBg2 = RGB(32, 32, 32);
    COLORREF gridLine = RGB(70, 70, 70);
};