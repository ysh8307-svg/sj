#pragma once
/*
    EftPreviewView.h

    [역할]
    - ServoScreen 왼쪽 상단(EFT PREVIEW) 표시 전용 View
    - 언어 변경 대응: 문자열은 Screen이 외부에서 주입(SetTitle/SetSubtitle)
    - 로직/제어(AppController/SystemState) 접근 금지
    - 자식 View 없음(단일 패널 렌더링)

    [표시 정책]
    - 배경/테두리: ViewTheme 기반
    - Title: 상단 좌측
    - Subtitle(선택): Title 아래 2~3줄 요약 표시 가능
*/

#include <afxstr.h>
#include "BaseView.h"

class EftPreviewView : public BaseView
{
public:
    EftPreviewView();

    // 제목/요약 문자열 주입(언어 변경 시 Screen에서 다시 호출)
    void SetTitle(const CString& title);
    void SetSubtitle(const CString& subtitle);

    const CString& GetTitle() const { return m_title; }
    const CString& GetSubtitle() const { return m_subtitle; }

public:
    void Draw(CDC* dc) override;

private:
    CString m_title;      // 예: "EFT PREVIEW" (TextCatalog에서 주입)
    CString m_subtitle;   // 예: "MODULE: M1\r\nAXIS: AXIS-01" (선택)
};
