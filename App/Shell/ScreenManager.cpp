#include "pch.h"
#include "ScreenManager.h"

void ScreenManager::Register(ScreenType type, IScreen* screen)
{
    m_screens[type] = screen;
}

void ScreenManager::SwitchTo(ScreenType type)
{
    if (!m_host) return;

    auto it = m_screens.find(type);
    if (it == m_screens.end()) return;

    if (m_currentType == type && m_current == it->second)
        return;

    // Host 영역 확보
    CRect rcHost;
    m_host->GetClientRect(&rcHost);

    // 이전 화면 정리
    if (m_current)
    {
        m_current->OnLeave();
        if (auto w = m_current->AsWnd())
            w->ShowWindow(SW_HIDE);
    }

    // 새 화면 설정
    m_current = it->second;
    m_currentType = type;

    // 크기 맞춘 뒤 표시
    m_current->OnResize(rcHost);

    if (auto w = m_current->AsWnd())
    {
        w->ShowWindow(SW_SHOW);
        // 입력(마우스/키) 안정성을 위해 활성/포커스를 보장한다.
        // 일부 환경에서 SWP_NOACTIVATE 사용 시 자식 Screen이 마우스 메시지를 받지 못하는 사례가 있어 제거한다.
        w->EnableWindow(TRUE);
        w->SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        w->SetFocus();
        w->Invalidate(FALSE);
    }

    m_current->OnEnter();

    // Host도 한번 갱신(겹침 잔상 방지)
    m_host->Invalidate(FALSE);
    m_host->UpdateWindow();
}

void ScreenManager::ResizeAll(const CRect& rcHost)
{
    for (auto& kv : m_screens)
        if (kv.second) kv.second->OnResize(rcHost);
}
