#pragma once
#include <afxwin.h>

class CContentHostWnd : public CWnd
{
public:
    BOOL CreateHost(CWnd* pParent, UINT id);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);

    void ForwardMouse(UINT msg, UINT nFlags, CPoint point);

    DECLARE_MESSAGE_MAP()
};
