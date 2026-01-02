#pragma once
#include <cstdint>
#include <afxwin.h>
#include <map>

#include "Interfaces/IAppServices.h"

#include "App/Shell/TopBarWnd.h"
#include "App/Shell/StatusBarWnd.h"
#include "App/Shell/ContentHostWnd.h"
#include "App/Shell/ScreenManager.h"

#include "App/Shell/Popups/PopupHost.h"
#include "App/Shell/Ui/UiContext.h"
#include "App/Shell/Ui/UiApply.h"

#include "App/Services/SystemState.h"
#include "App/Services/InterlockManager.h"
#include "App/Services/SequenceManager.h"
#include "App/Services/AppController.h"
#include "App/Services/Setting/SettingsManager.h"
#include "App/Services/servo/ServoAxesStore.h"

#include "App/Infra/Logger.h"
#include "App/View/ViewTheme.h"

#include "App/Screens/Home/HomeScreen.h"
#include "App/Screens/InitSeq/InitSeqScreen.h"
#include "App/Screens/Servo/ServoScreen.h"
#include "App/Screens/Recipe/RecipeScreen.h"
#include "App/Screens/Camera/CameraScreen.h"

class CMainFrame : public CFrameWnd, public IAppServices
{
    DECLARE_DYNCREATE(CMainFrame)

public:
    CMainFrame() noexcept;
    virtual ~CMainFrame();

    // 서비스 인터페이스
    void Navigate(ScreenType target) override;
    void Request(ActionType action) override;
    void Request(const AppCommand& cmd) override; // 명령 기반 요청(확장 가능)
    StateSnapshot GetSnapshot() const override;
    std::wstring GetText(TextKey key) const override;
    std::wstring GetText(const std::wstring& key) const override;

    const ServoAxesConfig* GetServoAxesConfig() const override;


    BOOL OnCreateClient(LPCREATESTRUCT, CCreateContext* pContext) override;

protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;

protected:
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnTimer(UINT_PTR id);
    afx_msg void OnClose();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);

    // 표준 명령
    afx_msg void OnAppAbout();

    // 상단바 명령
    afx_msg void OnCmdHome();
    afx_msg void OnCmdInit();
    afx_msg void OnCmdStart();
    afx_msg void OnCmdStop();
    afx_msg void OnCmdMotor();
    afx_msg void OnCmdRecipe();
    afx_msg void OnCmdVision();
    afx_msg void OnCmdUser();
    afx_msg void OnCmdLog();
    afx_msg void OnCmdSetting();
    afx_msg void OnCmdIoMonitor();
    afx_msg void OnCmdMon1();
    afx_msg void OnCmdMon2();
    afx_msg void OnCmdExit();
    afx_msg LRESULT OnAppShowKeypad(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppKeypadResult(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppMsgBoxResult(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    // UI 요청 추적용 reqId 시퀀스(요청/결과 묶음 강제)
    std::uint32_t m_uiReqSeq = 0;
    std::uint32_t NextUiReqId();
    std::map<CString, CString> BuildTopBarTextMap() const;
    std::map<CString, CString> BuildStatusBarTextMap() const;
    // 로그 헬퍼(중복 제거)
    void LogUiClick(const wchar_t* btnName);
    void LogUiNav(ScreenType target, bool denied, const CString* denyReason, std::uint32_t reqId);
    void LogUiAction(const wchar_t* actionName, std::uint32_t reqId);
    void LayoutShell(int cx, int cy);
    void PushUiUpdate();

    // 가드 체크는 메인 프레임에서 일원화한다.
    bool CheckGateForNavigate(ScreenType target, CString& denyReason) const;
    bool CheckGateForRequest(ActionType action, CString& denyReason) const;

    void MoveToMonitor(int monitorIndex); // 0=좌측/주 모니터, 1=우측/보조 모니터

    // 앱 메시지박스/팝업은 PopupHost 단일로 관리한다.
    void ShowAppMessage(const AppMessage& m);

private:
    CTopBarWnd     m_topBar;
    CStatusBarWnd  m_statusBar;
    CContentHostWnd m_host;
    ScreenManager  m_screenMgr;

    CHomeScreen    m_home;
    CInitSeqScreen m_initSeq;
    CServoScreen   m_servo;
    CRecipeScreen  m_recipe;
    CCameraScreen  m_camera; // 비전



    SystemState      m_systemState;
    ServoManager     m_servoMgr;
    InterlockManager m_interlock;
    SequenceManager  m_seq;
    AppController    m_controller;



    // Shell UI Context(Theme + 해석 텍스트)
    UiContext       m_uiCtx;

    // 설정/언어(Service)
    SettingsManager  m_settingsMgr;

    // 서보 설정
    ServoAxesStore   m_servoAxes;

    // 팝업 단일 인스턴스 호스트
    PopupHost        m_popups;

    UINT_PTR m_uiTimer = 0;
    DWORD m_lastTickMs = 0;

};
