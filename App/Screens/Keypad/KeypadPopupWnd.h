#pragma once
#include <afxwin.h>

// App-level message (MainFrm will handle)
constexpr UINT WM_APP_SHOW_KEYPAD = WM_APP + 220;
constexpr UINT WM_APP_KEYPAD_RESULT = WM_APP + 221;

// Payload for WM_APP_SHOW_KEYPAD (allocated by sender, freed by receiver)
struct KeypadResult
{
    HWND hTarget = nullptr;
    bool accepted = false;
    CString text;
};

struct KeypadOpenParams
{
    HWND  hTarget = nullptr;   // target edit control
    RECT  rcAnchor{};          // anchor rect in screen coordinates
    bool  allowSign = true;    // +/- button enabled
    bool  allowDecimal = true; // '.' button enabled
};

// Numeric keypad popup (software-only). UI/입력 전용.
class CKeypadPopupWnd : public CWnd
{
public:
    BOOL CreatePopup(CWnd* pParent);
    void ShowFor(const KeypadOpenParams& p, const CString& initialText);
    void HidePopup();
    bool IsShown() const { return IsWindow(m_hWnd) && IsWindowVisible(); }
    CString GetText() const;

private:
    enum : UINT
    {
        IDC_DISP = 3000,
        IDC_BTN_BASE = 3100, // 0..9
        IDC_BTN_DOT = 3110,
        IDC_BTN_SIGN = 3111,
        IDC_BTN_BS = 3112,
        IDC_BTN_CLR = 3113,
        IDC_BTN_OK = 3114,
        IDC_BTN_CANCEL = 3115,
    };

    class CKeyBtn : public CButton
    {
    public:
        void SetTheme(COLORREF bg, COLORREF border, COLORREF text, COLORREF bgHot);
        void SetIsPrimary(bool v) { m_primary = v; }

    protected:
        void DrawItem(LPDRAWITEMSTRUCT dis) override;
        afx_msg void OnMouseMove(UINT nFlags, CPoint point);
        afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM);

        DECLARE_MESSAGE_MAP()

    private:
        COLORREF m_bg = RGB(55, 55, 55);
        COLORREF m_border = RGB(70, 70, 70);
        COLORREF m_text = RGB(235, 235, 235);
        COLORREF m_bgHot = RGB(75, 75, 75);
        bool m_hover = false;
        bool m_primary = false;
        void TrackLeave();
    };

    void CreateControls();
    void LayoutControls();

    void SetBuffer(const CString& s);
    void AppendDigit(int d);
    void AppendDot();
    void ToggleSign();
    void Backspace();
    void ClearAll();
    bool CanAcceptOk() const;

    CFont   m_fontDisp;
    CFont   m_fontBtn;
    CEdit   m_disp;
    CKeyBtn m_btnDigit[10]{};
    CKeyBtn m_btnDot;
    CKeyBtn m_btnSign;
    CKeyBtn m_btnBs;
    CKeyBtn m_btnClr;
    CKeyBtn m_btnOk;
    CKeyBtn m_btnCancel;

    CString m_buf;
    KeypadOpenParams m_last{};

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnCommandOk();
    afx_msg void OnCommandCancel();
    afx_msg BOOL PreTranslateMessage(MSG* pMsg) override;
    afx_msg void OnBtnClicked(UINT id);
    DECLARE_MESSAGE_MAP()

private:
    COLORREF m_bg = RGB(45, 45, 45);
    COLORREF m_panel = RGB(55, 55, 55);
    COLORREF m_border = RGB(70, 70, 70);
    COLORREF m_text = RGB(210, 210, 210);
    COLORREF m_editBg = RGB(35, 35, 35);
    COLORREF m_editText = RGB(235, 235, 235);

    CBrush  m_brBg;
    CBrush  m_brEdit;
};
