// HomeScreen.cpp
#include "pch.h"
#include "HomeScreen.h"
#include "resource.h"

#pragma comment(lib, "Ole32.lib")

BEGIN_MESSAGE_MAP(CHomeScreen, CBaseScreenWnd)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_LBUTTONDOWN()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

CHomeScreen::CHomeScreen()
{
}

CHomeScreen::~CHomeScreen()
{
    // CImage는 자체적으로 해제되지만, 명시적으로 파괴해도 무방
    if (!m_imgMachineMap.IsNull())
        m_imgMachineMap.Destroy();
}

void CHomeScreen::OnSize(UINT nType, int cx, int cy)
{
    CBaseScreenWnd::OnSize(nType, cx, cy);
    RecalcLayout();

    // 이미지 로드는 1회(Lazy)로 처리한다. (사이즈 0인 상태를 피하기 위함)
    if (cx > 0 && cy > 0)
        EnsureMachineMapImageLoaded();

    Invalidate(FALSE);
}

void CHomeScreen::RecalcLayout()
{
    CRect rc;
    GetClientRect(&rc);

    // 좌/우 바깥 여백(산업 UI 실무에서 흔히 쓰는 방식)
    const int marginX = 16;
    rc.DeflateRect(marginX, 0);

    const int W = rc.Width();
    const int H = rc.Height();

    const int H_top = int(H * 0.42);

    const int W_left = int(W * 0.18);
    const int W_mid = int(W * 0.41);

    const int W_botLeft = int(W * 0.82);

    // 상단: 18% | 41% | 41%
    m_rcLeftTop.SetRect(rc.left,
        rc.top,
        rc.left + W_left,
        rc.top + H_top);

    m_rcLive.SetRect(rc.left + W_left,
        rc.top,
        rc.left + W_left + W_mid,
        rc.top + H_top);

    m_rcGraph.SetRect(rc.left + W_left + W_mid,
        rc.top,
        rc.right,
        rc.top + H_top);

    // 하단: 82% | 18%
    m_rcMachine.SetRect(rc.left,
        rc.top + H_top,
        rc.left + W_botLeft,
        rc.bottom);

    m_rcStateCol.SetRect(rc.left + W_botLeft,
        rc.top + H_top,
        rc.right,
        rc.bottom);
}

BOOL CHomeScreen::OnEraseBkgnd(CDC* pDC)
{
    // 더블버퍼링을 사용하므로 여기서 배경 지우기는 하지 않는다.
    // (WM_ERASEBKGND 처리로 인한 깜빡임 방지)
    (void)pDC;
    return TRUE;
}

void CHomeScreen::OnPaint()
{
    CPaintDC dcPaint(this);

    // -----------------------------
    // Double buffering (flicker 최소화)
    // -----------------------------
    CRect rcClient;
    GetClientRect(&rcClient);

    CDC memDC;
    memDC.CreateCompatibleDC(&dcPaint);

    CBitmap memBmp;
    memBmp.CreateCompatibleBitmap(&dcPaint, rcClient.Width(), rcClient.Height());
    CBitmap* oldBmp = memDC.SelectObject(&memBmp);

    memDC.SetBkMode(TRANSPARENT);

    // 배경
    {
        CBrush brBg(RGB(30, 30, 30));
        memDC.FillRect(&rcClient, &brBg);
    }

    DrawAll(memDC);

    dcPaint.BitBlt(0, 0, rcClient.Width(), rcClient.Height(), &memDC, 0, 0, SRCCOPY);

    memDC.SelectObject(oldBmp);
}

void CHomeScreen::DrawAll(CDC& dc)
{
    // 공통 설정
    dc.SetTextColor(RGB(220, 220, 220));
    dc.SelectStockObject(NULL_BRUSH);

    // 프레임 펜(검정 배경이므로 밝은 톤 사용)
    CPen framePen(PS_SOLID, 5, RGB(60, 60, 60));
    CPen* oldPen = dc.SelectObject(&framePen);

    DrawFrames(dc, framePen);
    DrawTitles(dc);

    DrawLiveView(dc);
    DrawEquipStatus(dc);
    DrawStateSlot(dc);
    DrawStatusPanel(dc);
    DrawMachineMap(dc);

    dc.SelectObject(oldPen);
}

void CHomeScreen::DrawFrames(CDC& dc, CPen& framePen)
{
    (void)framePen;

    // 영역 프레임
    dc.Rectangle(m_rcLeftTop);
    dc.Rectangle(m_rcLive);
    dc.Rectangle(m_rcGraph);
    dc.Rectangle(m_rcMachine);
    dc.Rectangle(m_rcStateCol);
}

void CHomeScreen::DrawTitles(CDC& dc)
{
    const int titleH = 32;
    const int pad = 8;

    auto DrawTitle = [&](const CRect& rc, const wchar_t* text)
    {
        CRect rt = rc;
        rt.bottom = min(rt.top + titleH, rc.bottom);
        rt.DeflateRect(pad, 0);

        dc.DrawText(text, rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    };

    DrawTitle(m_rcLeftTop, L"STATUS");
    DrawTitle(m_rcLive, L"LIVE VIEW");
    DrawTitle(m_rcGraph, L"EQUIP STATUS");
    DrawTitle(m_rcMachine, L"MACHINE MAP");
    DrawTitle(m_rcStateCol, L"STATE SLOT");
}

void CHomeScreen::DrawLiveView(CDC& dc)
{
    const int titleH = 32;

    CRect rv = m_rcLive;
    rv.top += titleH;

    if (rv.Width() <= 10 || rv.Height() <= 10)
        return;

    // LIVE VIEW는 현재 실영상 연결 전 단계이므로, 단순 Placeholder만 표시한다.
    CBrush bg(RGB(0, 0, 0));
    dc.FillRect(&rv, &bg);

    CPen penThin(PS_SOLID, 1, RGB(80, 80, 80));
    CPen* oldP = dc.SelectObject(&penThin);
    dc.Rectangle(&rv);

    // Crosshair
    CPen penCross(PS_SOLID, 1, RGB(0, 200, 0));
    dc.SelectObject(&penCross);

    const int cx = (rv.left + rv.right) / 2;
    const int cy = (rv.top + rv.bottom) / 2;

    dc.MoveTo(cx, rv.top + 6);
    dc.LineTo(cx, rv.bottom - 6);

    dc.MoveTo(rv.left + 6, cy);
    dc.LineTo(rv.right - 6, cy);

    // ROI box
    CRect roi = rv;
    roi.DeflateRect(rv.Width() / 6, rv.Height() / 6);
    dc.Rectangle(&roi);

    // Status text
    dc.SetTextColor(RGB(0, 200, 0));
    CRect txt = rv;
    txt.DeflateRect(10, 8);
    txt.bottom = txt.top + 22;

    const wchar_t* liveText = m_last.cameraLive ? L"LIVE  (READY)" : L"NO SIGNAL";
    dc.DrawText(liveText, &txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    dc.SetTextColor(RGB(220, 220, 220));
    dc.SelectObject(oldP);
}

void CHomeScreen::DrawEquipStatus(CDC& dc)
{
    const int titleH = 32;

    CRect rg = m_rcGraph;
    rg.top += titleH;

    if (rg.Width() <= 20 || rg.Height() <= 20)
        return;

    CBrush baseBr(RGB(30, 30, 30));
    dc.FillRect(&rg, &baseBr);

    const int gap = 8;
    CRect in = rg;
    in.DeflateRect(gap, gap);

    const int W = in.Width();
    const int w1 = (W * 2) / 10;
    const int w2 = (W * 4) / 10;
    const int w3 = W - w1 - w2;

    CRect c1 = in; c1.right = c1.left + w1;
    CRect c2 = in; c2.left = c1.right; c2.right = c2.left + w2;
    CRect c3 = in; c3.left = c2.right; c3.right = in.right;

    // separators
    {
        CPen sepPen(PS_SOLID, 1, RGB(70, 70, 70));
        CPen* oldSep = dc.SelectObject(&sepPen);
        dc.MoveTo(c1.right, in.top);
        dc.LineTo(c1.right, in.bottom);
        dc.MoveTo(c2.right, in.top);
        dc.LineTo(c2.right, in.bottom);
        dc.SelectObject(oldSep);
    }

    // -------- Left column: Status cards (스냅샷 기반) --------
    {
        struct SItem { const wchar_t* name; const wchar_t* val; int kind; };

        auto KindByBool = [&](bool ok)->int { return ok ? 1 : 2; }; // 1=OK(green), 2=NG(red)

        const wchar_t* machineState = m_last.hasAlarm ? L"ALARM" : (m_last.isRunning ? L"RUN" : L"STOP");
        const int machineKind = m_last.hasAlarm ? 2 : (m_last.isRunning ? 1 : 0);

        const wchar_t* camVal = m_last.cameraLive ? L"LIVE" : L"NO SIGNAL";
        const int camKind = m_last.cameraLive ? 1 : 2;

        const wchar_t* ioVal = m_last.interlockOk ? L"OK" : L"BLOCK";
        const int ioKind = KindByBool(m_last.interlockOk);

        const wchar_t* servoVal = m_last.servoOn ? L"ON" : L"OFF";
        const int servoKind = m_last.servoOn ? 1 : 0;

        SItem items[4] =
        {
            { L"MACHINE", machineState, machineKind },
            { L"CAMERA",  camVal,       camKind },
            { L"INTERLOCK", ioVal,      ioKind },
            { L"SERVO",   servoVal,     servoKind },
        };

        const int cardCount = 4;
        const int cardGap = 8;
        const int cardH = (c1.Height() - (cardGap * (cardCount - 1))) / cardCount;

        for (int i = 0; i < cardCount; ++i)
        {
            CRect r = c1;
            r.top = c1.top + i * (cardH + cardGap);
            r.bottom = r.top + cardH;
            r.DeflateRect(8, 6);

            CBrush brCard(RGB(45, 45, 45));
            dc.FillRect(&r, &brCard);

            CRect strip = r;
            strip.right = strip.left + 8;

            COLORREF clr = RGB(120, 120, 120);
            if (items[i].kind == 1) clr = RGB(0, 200, 0);
            else if (items[i].kind == 2) clr = RGB(200, 40, 40);

            CBrush brStrip(clr);
            dc.FillRect(&strip, &brStrip);

            CPen cardPen(PS_SOLID, 1, RGB(80, 80, 80));
            CPen* oldP = dc.SelectObject(&cardPen);
            dc.Rectangle(&r);
            dc.SelectObject(oldP);

            CRect left = r; left.left += 14; left.right = r.left + (r.Width() * 55) / 100;
            CRect right = r; right.left = left.right;

            dc.SetTextColor(RGB(200, 200, 200));
            dc.DrawText(items[i].name, &left, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(clr);
            dc.DrawText(items[i].val, &right, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(RGB(220, 220, 220));
        }
    }

    // -------- Mid column: KPI placeholders --------
    {
        // 현재 단계(데이터 분리 전): KPI는 Service에서 스냅샷으로 제공하도록 설계한다.
        // UI는 Placeholder만 표시한다.
        const int cellGap = 8;
        const int cols = 2;
        const int rows = 3;

        const int cellH = (c2.Height() - cellGap * (rows - 1)) / rows;
        const int cellW = (c2.Width() - cellGap * (cols - 1)) / cols;

        const wchar_t* names[6] = { L"RUN TIME", L"CYCLE TIME", L"OK COUNT", L"NG COUNT", L"YIELD", L"UPH" };

        for (int i = 0; i < 6; ++i)
        {
            int rIdx = i / cols;
            int cIdx = i % cols;
            if (rIdx >= rows) break;

            CRect cell = c2;
            cell.left = c2.left + cIdx * (cellW + cellGap);
            cell.right = cell.left + cellW;
            cell.top = c2.top + rIdx * (cellH + cellGap);
            cell.bottom = cell.top + cellH;
            cell.DeflateRect(8, 6);

            CBrush brCell(RGB(45, 45, 45));
            dc.FillRect(&cell, &brCell);

            CPen p(PS_SOLID, 1, RGB(80, 80, 80));
            CPen* oldP = dc.SelectObject(&p);
            dc.Rectangle(&cell);
            dc.SelectObject(oldP);

            dc.SetTextColor(RGB(190, 190, 190));
            CRect rt = cell; rt.bottom = rt.top + 18;
            dc.DrawText(names[i], &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(RGB(120, 120, 120));
            CRect rv = cell; rv.top += 18; rv.bottom -= 2;
            dc.DrawText(L"N/A", &rv, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(RGB(220, 220, 220));
        }
    }

    // -------- Right column: Recent results placeholder --------
    {
        const int headerH = 22;
        CRect header = c3;
        header.bottom = min(c3.top + headerH, c3.bottom);

        CBrush hb(RGB(40, 40, 40));
        dc.FillRect(&header, &hb);

        CPen hp(PS_SOLID, 1, RGB(80, 80, 80));
        CPen* oldP = dc.SelectObject(&hp);
        dc.Rectangle(&header);
        dc.SelectObject(oldP);

        dc.SetTextColor(RGB(200, 200, 200));
        CRect h = header; h.DeflateRect(8, 0);
        dc.DrawText(L"RECENT RESULTS", &h, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        CRect body = c3;
        body.top = header.bottom + 6;
        body.DeflateRect(8, 8);

        dc.SetTextColor(RGB(140, 140, 140));
        dc.DrawText(L"(DATA PROVIDED BY SERVICE)", &body, DT_LEFT | DT_TOP | DT_SINGLELINE);
        dc.SetTextColor(RGB(220, 220, 220));
    }
}

void CHomeScreen::DrawStateSlot(CDC& dc)
{
    const int titleH = 32;

    CRect rs = m_rcStateCol;
    rs.top += titleH;

    if (rs.Width() <= 20 || rs.Height() <= 40)
        return;

    CBrush baseBr(RGB(30, 30, 30));
    dc.FillRect(&rs, &baseBr);

    // 차트 데이터는 Service에서 스냅샷으로 제공한다.
    // 현재 단계에서는 Placeholder만 표시한다.
    CPen p(PS_SOLID, 1, RGB(80, 80, 80));
    CPen* oldP = dc.SelectObject(&p);
    dc.Rectangle(&rs);
    dc.SelectObject(oldP);

    CRect in = rs;
    in.DeflateRect(10, 10);

    dc.SetTextColor(RGB(140, 140, 140));
    dc.DrawText(L"(STATE SLOT DATA: TBD)", &in, DT_LEFT | DT_TOP | DT_SINGLELINE);
    dc.SetTextColor(RGB(220, 220, 220));
}

void CHomeScreen::DrawStatusPanel(CDC& dc)
{
    const int titleH = 32;

    static const wchar_t* kStatusLabels[5] =
    {
        L"INIT",
        L"READY",
        L"START",
        L"STOP",
        L"ALARM"
    };

    const int slotCount = 5;
    int slotH = m_rcLeftTop.Height() / slotCount;

    const int blinkIndex = m_last.homeStatusBlinkIndex;
    const bool blinkOn = m_last.homeStatusBlinkOn;

    CBrush slotBaseBr(RGB(30, 30, 30));

    for (int i = 0; i < slotCount; ++i)
    {
        CRect r = m_rcLeftTop;
        r.top += i * slotH;
        r.bottom = r.top + slotH;

        r.top += titleH;
        if (r.top >= r.bottom)
            continue;

        dc.FillRect(&r, &slotBaseBr);

        if (i == blinkIndex && blinkOn)
        {
            CBrush br(RGB(0, 200, 0));
            dc.FillRect(&r, &br);
        }

        dc.Rectangle(&r);

        dc.DrawText(kStatusLabels[i], &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void CHomeScreen::DrawMachineMap(CDC& dc)
{
    const int titleH = 32;

    CRect rm = m_rcMachine;
    rm.top += titleH;

    if (rm.Width() <= 40 || rm.Height() <= 40)
        return;

    CBrush baseBr(RGB(30, 30, 30));
    dc.FillRect(&rm, &baseBr);

    const int gap = 8;
    CRect in = rm;
    in.DeflateRect(gap, gap);

    // 8:2 분할
    int wL = (in.Width() * 8) / 10;
    int wR = in.Width() - wL;

    CRect rcImg = in;
    rcImg.right = rcImg.left + wL - 4;

    CRect rcSide = in;
    rcSide.left = rcImg.right + 8;

    // 경계선
    {
        CPen sepPen(PS_SOLID, 1, RGB(70, 70, 70));
        CPen* oldSep = dc.SelectObject(&sepPen);
        dc.MoveTo(rcSide.left - 4, in.top);
        dc.LineTo(rcSide.left - 4, in.bottom);
        dc.SelectObject(oldSep);
    }

    // ---------- Left : Cached Image ----------
    {
        CPen p(PS_SOLID, 1, RGB(80, 80, 80));
        CPen* oldP = dc.SelectObject(&p);
        dc.Rectangle(&rcImg);
        dc.SelectObject(oldP);

        CRect draw = rcImg;
        draw.DeflateRect(6, 6);

        EnsureMachineMapImageLoaded();

        if (!m_imgMachineMap.IsNull())
        {
            const int srcW = m_imgMachineMap.GetWidth();
            const int srcH = m_imgMachineMap.GetHeight();

            if (srcW > 0 && srcH > 0 && draw.Width() > 0 && draw.Height() > 0)
            {
                const double sx = (double)draw.Width() / (double)srcW;
                const double sy = (double)draw.Height() / (double)srcH;
                const double s = (sx < sy) ? sx : sy;

                int dstW = (int)(srcW * s);
                int dstH = (int)(srcH * s);

                CRect dst = draw;
                dst.left = draw.left + (draw.Width() - dstW) / 2;
                dst.top = draw.top + (draw.Height() - dstH) / 2;
                dst.right = dst.left + dstW;
                dst.bottom = dst.top + dstH;

                m_imgMachineMap.Draw(dc.m_hDC, dst);
            }
        }
        else
        {
            CBrush ph(RGB(20, 20, 20));
            dc.FillRect(&draw, &ph);

            dc.SetTextColor(RGB(140, 140, 140));
            dc.DrawText(L"MACHINE MAP IMAGE (NOT AVAILABLE)", &draw,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            dc.SetTextColor(RGB(220, 220, 220));
        }
    }

    // ---------- Right : Sensor list + Confirm UI (표시 전용 Placeholder) ----------
    {
        CBrush brSide(RGB(40, 40, 40));
        dc.FillRect(&rcSide, &brSide);

        CPen p(PS_SOLID, 1, RGB(80, 80, 80));
        CPen* oldP = dc.SelectObject(&p);
        dc.Rectangle(&rcSide);
        dc.SelectObject(oldP);

        CRect panel = rcSide;
        panel.DeflateRect(8, 8);

        // 타이틀
        dc.SetTextColor(RGB(200, 200, 200));
        CRect rt = panel;
        rt.bottom = rt.top + 18;
        dc.DrawText(L"SENSORS", &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        panel.top += 22;

        // 아직 파일/IO 연동 전: 고정 Placeholder (데이터는 Service에서 스냅샷으로 제공 예정)
        const int rowH = 22;
        const int rowGap = 6;

        for (int i = 0; i < 6; ++i)
        {
            CRect row = panel;
            row.top = panel.top + i * (rowH + rowGap);
            row.bottom = row.top + rowH;

            if (row.bottom > rcSide.bottom - 90)
                break;

            CBrush rb(RGB(45, 45, 45));
            dc.FillRect(&row, &rb);

            CPen rp(PS_SOLID, 1, RGB(70, 70, 70));
            CPen* oldRP = dc.SelectObject(&rp);
            dc.Rectangle(&row);
            dc.SelectObject(oldRP);

            CRect rName = row; rName.DeflateRect(8, 0);
            rName.right -= 64;

            CRect rPill = row; rPill.left = rName.right + 8; rPill.DeflateRect(0, 4);

            CBrush pb(RGB(120, 120, 120));
            dc.FillRect(&rPill, &pb);

            dc.SetTextColor(RGB(160, 160, 160));
            dc.DrawText(L"(TBD)", &rName, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(RGB(30, 30, 30));
            dc.DrawText(L"--", &rPill, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            dc.SetTextColor(RGB(220, 220, 220));
        }

        // 하단 버튼(표시 전용)
        CRect rcBtnArea = rcSide;
        rcBtnArea.DeflateRect(8, 10);
        rcBtnArea.top = rcBtnArea.bottom - 70;

        dc.SetTextColor(RGB(200, 200, 200));
        CRect rCap = rcBtnArea;
        rCap.bottom = rCap.top + 18;
        dc.DrawText(L"ACTION", &rCap, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        CRect btn = rcBtnArea;
        btn.top = rCap.bottom + 8;
        btn.bottom = btn.top + 34;

        CBrush bb(RGB(0, 120, 200));
        dc.FillRect(&btn, &bb);

        CPen bp(PS_SOLID, 1, RGB(180, 180, 180));
        oldP = dc.SelectObject(&bp);
        dc.Rectangle(&btn);
        dc.SelectObject(oldP);

        dc.SetTextColor(RGB(20, 20, 20));
        dc.DrawText(L"CONFIRM", &btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        dc.SetTextColor(RGB(220, 220, 220));
    }
}

void CHomeScreen::EnsureMachineMapImageLoaded()
{
    if (m_imgLoaded)
        return;

    m_imgLoaded = true; // 성공/실패와 무관하게 1회만 시도 (운전 중 반복 로드 방지)

    // 리소스 기반 PNG 로드 시도
    LoadPngResourceToImage(IDB_HOME_IMG, m_imgMachineMap);
}

bool CHomeScreen::LoadPngResourceToImage(UINT resId, CImage& outImg)
{
    // 리소스 등록이 누락된 경우가 있으므로, 여러 타입을 순차적으로 시도한다.
    struct RType { LPCWSTR type; } types[] =
    {
        { L"PNG" },
        { L"IMAGE" },
        { RT_RCDATA },
    };

    HINSTANCE hInst = AfxGetResourceHandle();

    for (const auto& t : types)
    {
        HRSRC hRes = ::FindResource(hInst, MAKEINTRESOURCE(resId), t.type);
        if (!hRes)
            continue;

        const DWORD sz = ::SizeofResource(hInst, hRes);
        if (sz == 0)
            continue;

        HGLOBAL hGlob = ::LoadResource(hInst, hRes);
        if (!hGlob)
            continue;

        const void* pData = ::LockResource(hGlob);
        if (!pData)
            continue;

        HGLOBAL hCopy = ::GlobalAlloc(GMEM_MOVEABLE, sz);
        if (!hCopy)
            continue;

        void* pCopy = ::GlobalLock(hCopy);
        if (!pCopy)
        {
            ::GlobalFree(hCopy);
            continue;
        }

        memcpy(pCopy, pData, sz);
        ::GlobalUnlock(hCopy);

        IStream* pStream = nullptr;
        if (SUCCEEDED(::CreateStreamOnHGlobal(hCopy, TRUE, &pStream)) && pStream)
        {
            if (!outImg.IsNull())
                outImg.Destroy();

            HRESULT hr = outImg.Load(pStream);
            pStream->Release();

            if (SUCCEEDED(hr) && !outImg.IsNull())
                return true;
        }
    }

    return false;
}

void CHomeScreen::OnLButtonDown(UINT nFlags, CPoint point)
{
    UINT cmd = 0;

    if (m_rcLeftTop.PtInRect(point))
        cmd = IDC_A_MAIN_INIT;
    else if (m_rcLive.PtInRect(point))
        cmd = IDC_A_MAIN_VISION;
    else if (m_rcGraph.PtInRect(point))
        cmd = IDC_A_MAIN_RECIPE;
    else if (m_rcMachine.PtInRect(point))
        cmd = IDC_A_MAIN_MOTOR;
    else if (m_rcStateCol.PtInRect(point))
        cmd = IDC_A_MAIN_INIT;

    if (cmd != 0)
        GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(cmd, 0), 0);

    CBaseScreenWnd::OnLButtonDown(nFlags, point);
}
