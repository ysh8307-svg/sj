#pragma once
#include <afxwin.h>
#include <map>

#include "Interfaces/StateSnapshot.h"
#include "App/View/ViewTheme.h"

// StatusBarWnd
// - 전역 상태 표시(현장 디버깅 강제)
// - MainFrm(UI Loop)에서 StateSnapshot을 Push한다.
// - 문자열/Theme 생성은 금지. Shell에서 바인딩/Push 받은 것만 사용한다.
class CStatusBarWnd : public CWnd
{
public:
    CStatusBarWnd() = default;
    virtual ~CStatusBarWnd() = default;

    BOOL CreateBar(CWnd* pParent, UINT id);

    // Snapshot Push
    void UpdateUi(const StateSnapshot& ss, const CString& lastCmdText);

    // Theme 바인딩(참조만 사용)
    void BindTheme(const ViewTheme* theme) { m_theme = theme; }

    // 해석된 텍스트 Push(참조만 저장)
    void UpdateText(const std::map<CString, CString>& textMap) { m_text = textMap; }

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()

private:
    CString ScreenCaption(ScreenType t) const;

private:
    const ViewTheme* m_theme = nullptr;
    std::map<CString, CString> m_text;
    StateSnapshot m_last{};
    CString m_lastCmdText;
};
