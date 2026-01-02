#pragma once

#include "App/Screens/Common/BaseScreen.h"
#include <atlimage.h> // CImage (PNG 지원)

class CHomeScreen : public CBaseScreenWnd
{
public:
    CHomeScreen();
    virtual ~CHomeScreen();

protected:
    DECLARE_MESSAGE_MAP()
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);

private:
    void RecalcLayout();

    // ---- Render helpers (표시 전용) ----
    void DrawAll(CDC& dc);
    void DrawFrames(CDC& dc, CPen& framePen);
    void DrawTitles(CDC& dc);

    void DrawStatusPanel(CDC& dc);
    void DrawLiveView(CDC& dc);
    void DrawEquipStatus(CDC& dc);
    void DrawMachineMap(CDC& dc);
    void DrawStateSlot(CDC& dc);

    // ---- Image cache ----
    void EnsureMachineMapImageLoaded();
    bool LoadPngResourceToImage(UINT resId, CImage& outImg);

private:
    CRect m_rcLeftTop;
    CRect m_rcLive;
    CRect m_rcGraph;
    CRect m_rcMachine;
    CRect m_rcStateCol;

    // PNG image cache (MACHINE MAP)
    CImage m_imgMachineMap;
    bool   m_imgLoaded = false;
};
