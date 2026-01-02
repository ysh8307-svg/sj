#include "pch.h"
#include "TopBarWnd.h"
#include "resource.h"

#include "Interfaces/IAppServices.h"
#include "Interfaces/TextKeys.h"

#include <algorithm>
#include <atlimage.h>
#include <atlbase.h>   // CComPtr
#include <objidl.h>    // IStream, CreateStreamOnHGlobal

// Theme가 아직 바인딩되지 않은 초기 구간(생성 직후) 안전용.
// - GDI 객체 포인터는 null 상태일 수 있다.
static ViewTheme g_topBarFallbackTheme;

struct CTopBarWnd::ImageHolder
{
    CImage img;
    bool tried = false; // attempted load?
    bool ok = false;    // loaded successfully?
};

CTopBarWnd::CTopBarWnd() = default;
CTopBarWnd::~CTopBarWnd() = default;

void CTopBarWnd::BindServices(IAppServices* services)
{
    m_services = services;
    Invalidate(FALSE);
}

void CTopBarWnd::BindTheme(const ViewTheme* theme)
{
    // Theme는 소유권이 없다. (MainFrm이 생성/캐시 및 수명 관리)
    m_theme = theme;
    Invalidate(FALSE);
}

void CTopBarWnd::UpdateText(const std::map<CString, CString>& keyToText)
{
    // UI 문자열 해석은 Shell(MainFrm)에서만 수행한다.
    // TopBar는 해석된 결과만 캐시하여 표시한다.
    m_textByKey = keyToText;
    Invalidate(FALSE);
}

BEGIN_MESSAGE_MAP(CTopBarWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CTopBarWnd::CreateBar(CWnd* pParent, UINT id)
{
    const CString cls = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)GetStockObject(NULL_BRUSH), // flicker/flash 방지
        nullptr);

    BOOL ok = CreateEx(0, cls, _T("TopBar"), WS_CHILD | WS_VISIBLE,
        CRect(0, 0, 0, 0), pParent, id);
    if (!ok) return FALSE;

    // ---------------------------------------------------------
    // TOPBAR (final per request)
    // - Black background
    // - Icon + label only (NO button box, NO border)
    // - ADMIN/role text removed
    // - Menu indicator bar removed
    // - Groups (spaced):
    //   G0: HOME
    //   G2: INIT
    //   G2-2: START / STOP
    //   G3: MOTOR / RECIPE / VISION
    //   G4: USER / LOG
    //   G5 (right aligned): MON1 / MON2 / EXIT
    // ---------------------------------------------------------

    m_btn[(int)TopBarBtn::Home] = { {}, IDB_MAIN_HOME, CString(TextKeyName(TextKey::BTN_MAIN)), Btn::Kind::Navigate, ScreenType::Home, ActionType::Init, UiCmd::None, true, false };

    m_btn[(int)TopBarBtn::Init] = { {}, IDB_MAIN_INIT, CString(TextKeyName(TextKey::BTN_INIT)), Btn::Kind::Action, ScreenType::Home, ActionType::Init, UiCmd::None, true, false };
    m_btn[(int)TopBarBtn::Start] = { {}, IDB_MAIN_START, CString(TextKeyName(TextKey::BTN_START)), Btn::Kind::Action, ScreenType::Home, ActionType::StartCycle, UiCmd::None, true, false };
    m_btn[(int)TopBarBtn::Stop] = { {}, IDB_MAIN_STOP, CString(TextKeyName(TextKey::BTN_STOP)), Btn::Kind::Action, ScreenType::Home, ActionType::StopCycle, UiCmd::None, true, false };

    m_btn[(int)TopBarBtn::Motor] = { {}, IDB_MAIN_MOTOR, CString(TextKeyName(TextKey::BTN_MOTOR)), Btn::Kind::Navigate, ScreenType::Servo, ActionType::Init, UiCmd::None, true, false };
    m_btn[(int)TopBarBtn::Recipe] = { {}, IDB_MAIN_RECIPE, CString(TextKeyName(TextKey::BTN_RECIPE)), Btn::Kind::Navigate, ScreenType::Recipe, ActionType::Init, UiCmd::None, true, false };
    m_btn[(int)TopBarBtn::Vision] = { {}, IDB_MAIN_VISION, CString(TextKeyName(TextKey::BTN_VISION)), Btn::Kind::Navigate, ScreenType::Camera, ActionType::Init, UiCmd::None, true, false };

    m_btn[(int)TopBarBtn::User] = { {}, IDB_MAIN_USER, CString(TextKeyName(TextKey::BTN_USER)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::User, true, false };
    m_btn[(int)TopBarBtn::Log] = { {}, IDB_MAIN_LOG, CString(TextKeyName(TextKey::BTN_LOG)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::Log, true, false };
    m_btn[(int)TopBarBtn::Setting] = { {}, IDB_MAIN_SETTING, CString(TextKeyName(TextKey::BTN_SETTINGS)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::Setting, true, false };
    m_btn[(int)TopBarBtn::Io] = { {}, IDB_MAIN_IO, CString(TextKeyName(TextKey::BTN_IO_MONITOR)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::IoMonitor, true, false };

    m_btn[(int)TopBarBtn::Mon1] = { {}, IDB_MAIN_MONITOR1, CString(TextKeyName(TextKey::BTN_MON1)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::Monitor1, true, false };
    m_btn[(int)TopBarBtn::Mon2] = { {}, IDB_MAIN_MONITOR2, CString(TextKeyName(TextKey::BTN_MON2)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::Monitor2, true, false };
    m_btn[(int)TopBarBtn::Exit] = { {}, IDB_MAIN_EXIT, CString(TextKeyName(TextKey::BTN_EXIT)), Btn::Kind::UiCommand, ScreenType::Home, ActionType::Init, UiCmd::Exit, true, false };

    CRect rc; GetClientRect(&rc);
    Layout(rc);
    return TRUE;
}

void CTopBarWnd::UpdateUi(const StateSnapshot& ss)
{
    // enabled/checked는 기존 구조(스냅샷) 그대로 사용
    for (int i = 0; i < kBtnCount; ++i)
    {
        m_btn[i].enabled = ss.topBar.btn[i].enabled;
        m_btn[i].checked = ss.topBar.btn[i].checked;
    }

    Invalidate(FALSE);
}

BOOL CTopBarWnd::OnEraseBkgnd(CDC*) { return TRUE; }

void CTopBarWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (cx <= 0 || cy <= 0) return;

    CRect rc; GetClientRect(&rc);
    Layout(rc);
    Invalidate(FALSE);
}

void CTopBarWnd::Layout(const CRect& rcClient)
{
    const ViewTheme* t = (m_theme != nullptr) ? m_theme : &g_topBarFallbackTheme;

    const int pad = t->padX;
    const int box = t->topBarBtnBox;
    const int h = rcClient.Height();

    if (rcClient.Width() <= 0 || h <= 0)
        return;

    // Logo area (left) - display only
    const int logoH = (h * t->topBarLogoHPercent) / 100;
    const int logoW = (logoH * t->topBarLogoAspect);
    const int logoX = t->topBarSidePad;
    const int logoY = (t->topBarLogoYDiv > 0) ? ((h - logoH) / t->topBarLogoYDiv) : 0;
    CRect rcLogo(logoX, logoY, logoX + logoW, logoY + logoH);

    // Right-aligned G5 (IO/MON1/MON2/EXIT)
    const int rightStart = rcClient.right - t->topBarSidePad;
    int rx = rightStart;

    auto placeRight = [&](TopBarBtn b)
    {
        const int idx = (int)b;
        m_btn[idx].rc = CRect(rx - box, (h - box) / 2, rx, (h - box) / 2 + box);
        rx -= (box + pad);
    };

    placeRight(TopBarBtn::Exit);
    placeRight(TopBarBtn::Mon2);
    placeRight(TopBarBtn::Mon1);
    placeRight(TopBarBtn::Io);

    const int groupGap = t->topBarGroupGap;

    // Left-to-right groups (G0~G4)
    int x = rcLogo.right + t->topBarAfterLogoGap;
    const int y = (h - box) / 2;

    auto place = [&](TopBarBtn b)
    {
        const int idx = (int)b;
        m_btn[idx].rc = CRect(x, y, x + box, y + box);
        x += (box + pad);
    };

    // G0
    place(TopBarBtn::Home);
    x += groupGap;

    // G2
    place(TopBarBtn::Init);
    x += groupGap;

    // G2-2
    place(TopBarBtn::Start);
    place(TopBarBtn::Stop);
    x += groupGap;

    // G3
    place(TopBarBtn::Motor);
    place(TopBarBtn::Recipe);
    place(TopBarBtn::Vision);
    x += groupGap;

    // G4
    place(TopBarBtn::User);
    place(TopBarBtn::Log);
    place(TopBarBtn::Setting);
    // If overlap with right group, fallback to compact uniform layout
    const int midRightLimit = m_btn[(int)TopBarBtn::Io].rc.left - t->gapX;
    if (x > midRightLimit)
    {
        int cx = pad;
        for (int i = 0; i < kBtnCount; ++i)
        {
            m_btn[i].rc = CRect(cx, y, cx + box, y + box);
            cx += (box + pad);
        }
    }
}

int CTopBarWnd::HitTest(const CPoint& pt) const
{
    for (int i = 0; i < (int)m_btn.size(); ++i)
        if (m_btn[i].rc.PtInRect(pt)) return i;
    return -1;
}

void CTopBarWnd::OnLButtonDown(UINT, CPoint pt)
{
    int idx = HitTest(pt);
    if (idx < 0) return;
    if (!m_btn[idx].enabled) return;

    if (!m_services)
        return;

    const Btn& b = m_btn[idx];
    switch (b.kind)
    {
    case Btn::Kind::Navigate:
        m_services->Navigate(b.navTarget);
        break;
    case Btn::Kind::Action:
        m_services->Request(b.action);
        break;
    case Btn::Kind::UiCommand:
    {
        AppCommand cmd;
        cmd.category = CommandCategory::Ui;
        cmd.cmd = (std::uint16_t)b.uiCmd;
        m_services->Request(cmd);
        break;
    }
    default:
        break;
    }
}

static void DrawCenteredImage(CDC& dc, const CRect& rc, CImage& img)
{
    if (img.IsNull()) return;

    const int iw = img.GetWidth();
    const int ih = img.GetHeight();
    if (iw <= 0 || ih <= 0) return;

    const double scale = (std::min)((double)rc.Width() / (double)iw, (double)rc.Height() / (double)ih);
    const int dw = (int)(iw * scale);
    const int dh = (int)(ih * scale);

    const int dx = rc.left + (rc.Width() - dw) / 2;
    const int dy = rc.top + (rc.Height() - dh) / 2;

    img.Draw(dc, dx, dy, dw, dh);
}

// CORE FIX (industrial practice):
// - Do NOT rely on CImage::LoadFromResource for PNG custom resources
// - Load raw resource bytes (type "PNG") -> IStream -> CImage::Load(IStream*)
void CTopBarWnd::EnsureResourcePngLoaded(UINT resId, ImageHolder& holder)
{
    if (holder.tried) return;

    holder.tried = true;
    holder.ok = false;
    holder.img.Destroy();

    // IMPORTANT: .rc must register PNG resources as type "PNG"
    // Example: IDB_MAIN_HOME PNG "res\\home.png"
    HMODULE hMod = AfxGetInstanceHandle();
    HRSRC hRes = ::FindResource(hMod, MAKEINTRESOURCE(resId), _T("PNG"));
    if (!hRes) return;

    const DWORD size = ::SizeofResource(hMod, hRes);
    if (size == 0) return;

    HGLOBAL hGlob = ::LoadResource(hMod, hRes);
    if (!hGlob) return;

    void* pData = ::LockResource(hGlob);
    if (!pData) return;

    // Copy into movable global memory so stream can own it
    HGLOBAL hCopy = ::GlobalAlloc(GMEM_MOVEABLE, size);
    if (!hCopy) return;

    void* pCopy = ::GlobalLock(hCopy);
    if (!pCopy)
    {
        ::GlobalFree(hCopy);
        return;
    }

    memcpy(pCopy, pData, size);
    ::GlobalUnlock(hCopy);

    CComPtr<IStream> spStream;
    if (FAILED(::CreateStreamOnHGlobal(hCopy, TRUE, &spStream)))
    {
        ::GlobalFree(hCopy);
        return;
    }

    holder.img.Load(spStream);
    holder.ok = !holder.img.IsNull();
}

void CTopBarWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);

    if (rc.Width() <= 0 || rc.Height() <= 0)
        return;

    const ViewTheme* t = (m_theme != nullptr) ? m_theme : &g_topBarFallbackTheme;

    // Prefer double-buffering, but NEVER fail to paint.
    CDC mem;
    CBitmap back;
    CBitmap* oldBmp = nullptr;

    CDC* pDC = &dc; // fallback to direct paint

    const BOOL dcOk = mem.CreateCompatibleDC(&dc);
    const BOOL bmpOk = dcOk && back.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    if (bmpOk)
    {
        oldBmp = mem.SelectObject(&back);
        if (oldBmp)
            pDC = &mem;
    }

    pDC->FillSolidRect(&rc, t->topBarBg);
    pDC->SetBkMode(TRANSPARENT);

    // Logo (display only)
    {
        const int h = rc.Height();
        const int logoH = (h * t->topBarLogoHPercent) / 100;
        const int logoW = (logoH * t->topBarLogoAspect);
        const int logoX = t->topBarSidePad;
        const int logoY = (t->topBarLogoYDiv > 0) ? ((h - logoH) / t->topBarLogoYDiv) : 0;
        CRect rcLogo(logoX, logoY, logoX + logoW, logoY + logoH);

        auto& holderPtr = m_images[IDB_MAIN_LOGO];
        if (!holderPtr) holderPtr = std::make_unique<ImageHolder>();

        EnsureResourcePngLoaded(IDB_MAIN_LOGO, *holderPtr);
        if (holderPtr->ok) // never draw if failed
            DrawCenteredImage(*pDC, rcLogo, holderPtr->img);
    }

    // Font (Theme role 기반)
    CFont* oldFont = nullptr;
    if (t->fontBody)
        oldFont = pDC->SelectObject(t->fontBody);
    else if (t->fontNormal)
        oldFont = pDC->SelectObject(t->fontNormal);

    // Buttons (icon + label only)  **NO box / NO border**
    for (const auto& b : m_btn)
    {
        // label (bottom)
        CRect rcLabel = b.rc;
        rcLabel.top = rcLabel.bottom - t->topBarLabelH;

        // icon (top)
        CRect rcIcon = b.rc;
        rcIcon.bottom = rcLabel.top;
        rcIcon.DeflateRect(t->topBarIconPad, t->topBarIconPad);

        if (b.bmpId != 0)
        {
            auto& holderPtr = m_images[b.bmpId];
            if (!holderPtr) holderPtr = std::make_unique<ImageHolder>();

            EnsureResourcePngLoaded(b.bmpId, *holderPtr);
            if (holderPtr->ok) // never draw if failed
                DrawCenteredImage(*pDC, rcIcon, holderPtr->img);
        }

        pDC->SetTextColor(b.enabled ? t->topBarText : t->topBarTextDisabled);

        CString label = b.textKey;
        auto it = m_textByKey.find(b.textKey);
        if (it != m_textByKey.end() && !it->second.IsEmpty())
            label = it->second;

        pDC->DrawText(label, &rcLabel, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (oldFont)
        pDC->SelectObject(oldFont);

    // Present (only if double-buffer succeeded)
    if (pDC == &mem)
        dc.BitBlt(0, 0, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);

    if (oldBmp)
        mem.SelectObject(oldBmp);
}
