#pragma once

#include <afxwin.h>

#include "Interfaces/IAppServices.h"
#include "Interfaces/TextKeys.h"
#include "App/View/ViewTheme.h"

// =========================================================
// CIoPopupWnd
// - IO 모니터 팝업(베이스)
// - 표시 전용: HW/IO 직접 호출/파일 I/O 금지
// - Theme/GDI는 UiContext(ViewTheme)에서 제공받아 사용만 한다.
// =========================================================
class CIoPopupWnd : public CWnd
{
public:
    CIoPopupWnd();

    BOOL CreatePopup(CWnd* pParent, IAppServices* services);
    void BindTheme(const ViewTheme* theme);

    void ShowPopup();
    void HidePopup();
    bool IsShown() const;

protected:
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnClose();

    afx_msg void OnBnClickedClose();
    DECLARE_MESSAGE_MAP()

private:
    void EnsureControls();
    void LayoutControls();
    CString T(TextKey k) const;

private:
    IAppServices* m_services = nullptr;
    const ViewTheme* m_theme = nullptr;
    bool m_created = false;

    // controls
    CStatic m_lbTitle;
    CStatic m_lbBody;
    CButton m_btClose;
};
