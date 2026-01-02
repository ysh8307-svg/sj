#include "pch.h"
#include "EftPreviewView.h"

/*
    EftPreviewView.cpp

    [주의]
    - 현재 ViewTheme에 FontRole(Title/Body/Small/Emphasis) 폰트가 아직 확정/구현되어 있지 않다면,
      우선 theme->fontNormal 하나로 출력한다.
    - 추후 ViewTheme에 fontTitle/fontBody/fontSmall/fontEmphasis가 추가되면,
      여기서 Title/Subtitle에 각각 맞는 폰트를 선택하도록 교체하면 된다.
*/

EftPreviewView::EftPreviewView()
{
    // 기본값은 비워둔다.
    // (언어 문자열은 Screen에서 SetTitle로 주입하는 것이 원칙)
}

void EftPreviewView::SetTitle(const CString& title)
{
    if (m_title == title)
        return;

    m_title = title;
    Invalidate();
}

void EftPreviewView::SetSubtitle(const CString& subtitle)
{
    if (m_subtitle == subtitle)
        return;

    m_subtitle = subtitle;
    Invalidate();
}

void EftPreviewView::Draw(CDC* dc)
{
    if (!dc) return;
    if (!IsVisible()) return;

    const CRect rc = GetRect();

    // ---- Theme fallback(테마가 없을 때도 최소 표시) ----
    COLORREF bg = RGB(45, 45, 45);
    COLORREF border = RGB(70, 70, 70);
    COLORREF titleC = RGB(230, 230, 230);
    COLORREF subC = RGB(180, 180, 180);

    CFont* useFont = nullptr;

    if (m_theme)
    {
        // Card/Panel 톤과 맞추기 위해 Button 계열 색을 재사용(현재 테마 구조 기준)
        bg = m_theme->panelBg;
        border = m_theme->border;
        titleC = m_theme->textNormal;
        subC = m_theme->textDisabled;  // 보조 톤(없으면 textDisabled를 사용)

        useFont = m_theme->fontNormal;
    }

    // Enabled가 꺼졌다면 텍스트만 톤 다운
    if (!IsEnabled())
    {
        titleC = m_theme ? m_theme->textDisabled : RGB(200, 200, 200);
        subC = m_theme ? m_theme->textDisabled : RGB(200, 200, 200);
    }

    // ---- 배경 ----
    CBrush br(bg);
    dc->FillRect(&rc, &br);

    // ---- 테두리 ----
    CPen pen(PS_SOLID, 1, border);
    CPen* oldPen = dc->SelectObject(&pen);
    dc->MoveTo(rc.left, rc.top);
    dc->LineTo(rc.right - 1, rc.top);
    dc->LineTo(rc.right - 1, rc.bottom - 1);
    dc->LineTo(rc.left, rc.bottom - 1);
    dc->LineTo(rc.left, rc.top);
    dc->SelectObject(oldPen);

    // ---- 폰트 ----
    CFont* oldFont = nullptr;
    if (useFont)
        oldFont = dc->SelectObject(useFont);

    dc->SetBkMode(TRANSPARENT);

    // 내부 여백(산업 UI: 과도한 패딩 금지, 최소만)
    CRect inner = rc;
    inner.DeflateRect(10, 8);

    // ---- Title ----
    dc->SetTextColor(titleC);

    CString titleText = m_title;
    if (titleText.IsEmpty())
        titleText = L""; // 기본 표시 없음(하드코딩 금지)

    // Title은 상단 1줄
    CRect rcTitle = inner;
    rcTitle.bottom = rcTitle.top + 24;

    dc->DrawText(titleText, &rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // ---- Subtitle(선택) ----
    if (!m_subtitle.IsEmpty())
    {
        dc->SetTextColor(subC);

        CRect rcSub = inner;
        rcSub.top = rcTitle.bottom + 4;

        // 여러 줄 허용(요약 정보용)
        dc->DrawText(m_subtitle, &rcSub, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
    }
    else
    {
        // 1차 최소 단계에서는 가운데에 빈 상태를 유지한다.
        // (필요하면 "No Data" 같은 문구를 넣고 싶겠지만, 그 문자열도 언어 주입으로만 처리해야 한다.)
    }

    if (oldFont)
        dc->SelectObject(oldFont);
}
