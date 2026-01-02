#pragma once
#include "App/Screens/Common/BaseScreen.h"

class CRecipeScreen : public CBaseScreenWnd
{
protected:
    // Simple in-screen button for input pipeline verification.
    // (No dependency on Servo view system)
    CRect m_btnRc;
    bool  m_btnHover = false;
    bool  m_btnDown = false;
    int   m_clickCount = 0;

    afx_msg void OnPaint();
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    DECLARE_MESSAGE_MAP()
};
