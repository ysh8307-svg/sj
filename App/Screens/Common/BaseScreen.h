#pragma once
#include "Interfaces/IScreen.h"

class CBaseScreenWnd : public CWnd, public IScreen
{
public:
    BOOL CreateScreen(CWnd* pParent) override;
    void OnEnter() override {}
    void OnLeave() override {}
    void OnResize(const CRect& rc) override { MoveWindow(rc, TRUE); }
    void Bind(IAppServices* services) override { m_services = services; }
    void Update(const StateSnapshot& ss) override { m_last = ss; Invalidate(FALSE); }
    CWnd* AsWnd() override { return this; }

protected:
    IAppServices* m_services = nullptr; // 인터페이스만
    StateSnapshot m_last{};
};
