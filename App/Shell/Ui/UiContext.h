#pragma once

#include <map>
#include <afxwin.h> // CFont
#include <afxstr.h>

#include "App/View/ViewTheme.h"

// =========================================================
// UiContext
// - Shell이 Theme + (해석된 텍스트) 결과를 소유한다.
// - Screen/Popup/View는 Theme 생성/텍스트 해석을 수행하지 않는다.
// =========================================================
struct UiContext
{
    ViewTheme theme;

    // TopBar/StatusBar에 필요한 "해석된 텍스트"만 Push한다.
    std::map<CString, CString> topBarText;
    std::map<CString, CString> statusBarText;

    // ---------------------------------------------------------
    // Theme GDI 캐시(최소)
    // - GDI 생성/파괴는 Shell 소유자가 책임진다.
    // - ViewTheme에는 포인터만 바인딩한다.
    // ---------------------------------------------------------
    CFont fontTitle;
    CFont fontBody;
    CFont fontSmall;
    CFont fontStatus;

    CBrush brAppBg;
    CBrush brPanelBg;
    CBrush brPanelBg2;

    CPen penBorderThin;

    // [강제] Shell에서 한 번만 호출한다.
    void InitGdi()
    {
        // 이미 생성되어 있으면 재생성 금지
        if (fontStatus.GetSafeHandle() != nullptr)
            return;

        // 폰트 생성(포인트→LOGFONT 변환은 MFC API 사용)
        fontTitle.CreatePointFont(theme.specTitle.pt * 10, theme.specTitle.name, nullptr);
        fontBody.CreatePointFont(theme.specBody.pt * 10, theme.specBody.name, nullptr);
        fontSmall.CreatePointFont(theme.specSmall.pt * 10, theme.specSmall.name, nullptr);
        fontStatus.CreatePointFont(theme.specStatus.pt * 10, theme.specStatus.name, nullptr);

        // ViewTheme 포인터 바인딩(참조만 사용)
        theme.fontTitle = &fontTitle;
        theme.fontBody = &fontBody;
        theme.fontSmall = &fontSmall;
        theme.fontStatus = &fontStatus;

        // 호환용
        theme.fontNormal = theme.fontBody;

        // 브러시/펜 생성(Theme 색상 토큰 기반)
        brAppBg.CreateSolidBrush(theme.appBg);
        brPanelBg.CreateSolidBrush(theme.panelBg);
        brPanelBg2.CreateSolidBrush(theme.panelBg2);
        penBorderThin.CreatePen(PS_SOLID, theme.borderWThin, theme.border);

        // ViewTheme 포인터 바인딩
        theme.brAppBg = &brAppBg;
        theme.brPanelBg = &brPanelBg;
        theme.brPanelBg2 = &brPanelBg2;
        theme.penBorderThin = &penBorderThin;
    }

    void FreeGdi()
    {
        // 안전한 순서로 제거
        if (fontTitle.GetSafeHandle() != nullptr)  fontTitle.DeleteObject();
        if (fontBody.GetSafeHandle() != nullptr)   fontBody.DeleteObject();
        if (fontSmall.GetSafeHandle() != nullptr)  fontSmall.DeleteObject();
        if (fontStatus.GetSafeHandle() != nullptr) fontStatus.DeleteObject();

        if (brAppBg.GetSafeHandle() != nullptr) brAppBg.DeleteObject();
        if (brPanelBg.GetSafeHandle() != nullptr) brPanelBg.DeleteObject();
        if (brPanelBg2.GetSafeHandle() != nullptr) brPanelBg2.DeleteObject();

        if (penBorderThin.GetSafeHandle() != nullptr) penBorderThin.DeleteObject();

        theme.fontTitle = nullptr;
        theme.fontBody = nullptr;
        theme.fontSmall = nullptr;
        theme.fontStatus = nullptr;
        theme.fontNormal = nullptr;

        theme.brAppBg = nullptr;
        theme.brPanelBg = nullptr;
        theme.brPanelBg2 = nullptr;
        theme.penBorderThin = nullptr;
    }
};
