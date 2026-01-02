#pragma once
#include <map>
#include "Interfaces/IScreen.h"
#include "Interfaces/StateSnapshot.h"

class ScreenManager
{
public:
    void SetHost(CWnd* host) { m_host = host; }
    void Register(ScreenType type, IScreen* screen);
    void SwitchTo(ScreenType type);
    void ResizeAll(const CRect& rcHost);

    IScreen* Current() const { return m_current; }
    ScreenType CurrentType() const { return m_currentType; }

private:
    CWnd* m_host = nullptr;
    std::map<ScreenType, IScreen*> m_screens{};
    IScreen* m_current = nullptr;
    ScreenType m_currentType = ScreenType::Home;
};
