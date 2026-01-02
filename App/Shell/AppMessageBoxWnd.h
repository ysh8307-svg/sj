#pragma once
#include <afxwin.h>

#include "Interfaces/Result/AppMessage.h"
#include "App/View/ViewTheme.h"

// 메시지박스 결과 통지(메인 프레임에서 수신)
// - 결과 코드
// - 메시지 번호
constexpr UINT WM_APP_MSGBOX_RESULT = WM_APP + 223;

// 모델리스 메시지박스 창
// - 모달 호출 금지
// - 표시 중에는 메인 프레임에서 상단바/컨텐츠영역을 비활성화하여 유사 모달로 동작
// - 화면/입력 전용(상태 변경/정책 판단 금지)
class CAppMessageBoxWnd : public CWnd
{
public:
    CAppMessageBoxWnd() = default;

    // Theme는 Shell(MainFrm)에서 소유한다. (팝업은 참조만)
    void BindTheme(const ViewTheme* theme) { m_theme = theme; }

    bool CreatePopup(CWnd* pOwner);
    void ShowMessage(CWnd* pOwner, const AppMessage& msg,
        const CString& okText, const CString& yesText, const CString& noText);
    void HideMessage();
    bool IsShown() const { return GetSafeHwnd() != nullptr && IsWindowVisible(); }

private:
    enum : UINT
    {
        IDC_BTN_OK = 4000,
        IDC_BTN_YES = 4001,
        IDC_BTN_NO = 4002,
    };

    class CMsgBtn : public CButton
    {
    public:
        // 버튼 색상은 Theme 기반으로 Shell에서 결정되어 주입된다.
        void SetTheme(COLORREF bg, COLORREF border, COLORREF text, COLORREF bgHot);
        void SetIsPrimary(bool v) { m_primary = v; }

    protected:
        void DrawItem(LPDRAWITEMSTRUCT dis) override;
        afx_msg void OnMouseMove(UINT nFlags, CPoint point);
        afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM);
        DECLARE_MESSAGE_MAP()

    private:
        COLORREF m_bg = 0;
        COLORREF m_border = 0;
        COLORREF m_text = 0;
        COLORREF m_bgHot = 0;
        bool m_hover = false;
        bool m_primary = false;
        void TrackLeave();
    };

    void EnsureControls();
    void ApplyMessageToControls();
    void LayoutControls();
    void PostResult(MsgResult r);
    void ApplyThemeToButtons();
    void ApplyThemeToFonts();

    void CenterToOwnerWorkArea(CWnd* pOwner);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg BOOL PreTranslateMessage(MSG* pMsg) override;
    afx_msg void OnBtnOk();
    afx_msg void OnBtnYes();
    afx_msg void OnBtnNo();
    afx_msg void OnClose();
    DECLARE_MESSAGE_MAP()

private:
    AppMessage m_msg;
    HWND m_hOwner = nullptr;

    // 버튼 라벨(문자열 해석은 Shell에서 수행)
    CString m_okText;
    CString m_yesText;
    CString m_noText;

    // Theme (참조만)
    const ViewTheme* m_theme = nullptr;

    CStatic m_lblTitle;
    CStatic m_lblBody;
    CMsgBtn m_btnOk;
    CMsgBtn m_btnYes;
    CMsgBtn m_btnNo;

    bool m_controlsReady = false;
};
