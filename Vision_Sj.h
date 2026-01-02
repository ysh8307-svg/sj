
// Vision_Sj.h: Vision_Sj 애플리케이션의 기본 헤더 파일
//
#pragma once

#ifndef __AFXWIN_H__
#error "PCH에 대해 이 파일을 포함하기 전에 'pch.h'를 포함합니다."
#endif

#include "resource.h"       // 주 기호입니다.


// CVisionSjApp:
// 이 클래스의 구현에 대해서는 Vision_Sj.cpp을(를) 참조하세요.
//

class CVisionSjApp : public CWinAppEx
{
public:
	CVisionSjApp() noexcept;


	// 재정의입니다.
public:
	virtual BOOL InitInstance();

	// 구현입니다.
	UINT  m_nAppLook;
	BOOL  m_bHiColorIcons;

	virtual void PreLoadState();
	virtual void LoadCustomState();
	virtual void SaveCustomState();
	DECLARE_MESSAGE_MAP()
};

extern CVisionSjApp theApp;
