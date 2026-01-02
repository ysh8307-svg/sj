#pragma once
#include <afxwin.h>
#include <array>
#include <map>
#include <memory>

#include "Interfaces/StateSnapshot.h"
#include "Interfaces/IAppServices.h" // ScreenType, ActionType
#include "Interfaces/AppCommand.h"   // AppCommand, UiCmd
#include "App/View/ViewTheme.h"      // ViewTheme

class IAppServices;

// TopBarWnd
// - Dark theme top bar with fixed logo + grouped buttons
// - Icons/Logo are PNG resources inside .rc (type: "PNG")
// - Load policy (industrial practice):
//   * Load PNG from resource via FindResource -> IStream -> CImage::Load
//   * Never draw if load failed (prevents atlimage.h assert)
class CTopBarWnd : public CWnd
{
public:
    CTopBarWnd();
    virtual ~CTopBarWnd(); // defined in .cpp (ImageHolder complete type)

    BOOL CreateBar(CWnd* pParent, UINT id);
    void BindServices(IAppServices* services);
    void BindTheme(const ViewTheme* theme);
    void UpdateUi(const StateSnapshot& ss);
    void UpdateText(const std::map<CString, CString>& keyToText);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint pt);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    DECLARE_MESSAGE_MAP()

private:
    enum class TopBarBtn
    {
        Home = 0,
        Init,
        Start,
        Stop,
        Motor,
        Recipe,
        Vision,
        User,
        Log,
        Setting,
        Io,
        Mon1,
        Mon2,
        Exit,
        Count
    };

    struct Btn
    {
        CRect   rc{};
        UINT    bmpId = 0;   // RC resource id (PNG type: "PNG")
        CString textKey; // UI 표시 문자열 키(해석은 Shell(MainFrm) 단일)

        enum class Kind : std::uint8_t
        {
            None = 0,
            Navigate,
            Action,
            UiCommand,
        };

        Kind kind = Kind::None;
        ScreenType navTarget = ScreenType::Home;
        ActionType action = ActionType::Init;
        UiCmd uiCmd = UiCmd::None;

        bool    enabled = true;
        bool    checked = false;
    };

    void Layout(const CRect& rcClient);
    int  HitTest(const CPoint& pt) const;

    struct ImageHolder;
    static void EnsureResourcePngLoaded(UINT resId, ImageHolder& holder); // core fix

private:
    IAppServices* m_services = nullptr; // non-owning

    // Theme 참조(소유권 없음). 폰트/GDI 소유는 상위(MainFrm)에서 수행한다.
    const ViewTheme* m_theme = nullptr;

    static constexpr int kBtnCount = static_cast<int>(TopBarBtn::Count);
    std::array<Btn, kBtnCount> m_btn{};


    // Cache by resource id
    std::map<UINT, std::unique_ptr<ImageHolder>> m_images;

    // UI 표시 문자열(키->표시 텍스트). 해석은 Shell(MainFrm)에서만 수행한다.
    std::map<CString, CString> m_textByKey;

};